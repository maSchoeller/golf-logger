#include "can_gate.h"

#include <string.h>

#include "esp_log.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#include "tx_allow_list.h"

#define PIN_CAN_TX       GPIO_NUM_4 /* to "CAN TX" / "CTX" of the module, not crossed */
#define PIN_CAN_RX       GPIO_NUM_5 /* to "CAN RX" / "CRX" of the module */
#define CAN_BITRATE      500000
#define RX_QUEUE_LENGTH  128
#define SEND_TIMEOUT_MS  100

static const char *TAG = "can_gate";

static twai_node_handle_t s_node;
static can_mode_t s_mode = CAN_MODE_OFF;
static QueueHandle_t s_rx_queue;
static SemaphoreHandle_t s_send_done;

/* The driver keeps pointers to these until the frame is really out. */
static uint8_t s_tx_data[8];
static twai_frame_t s_tx_frame;
static bool s_tx_pending;

/* Written in the interrupt. */
static volatile bool s_send_success;
static volatile bool s_bus_off;
static volatile uint32_t s_received;
static volatile uint32_t s_dropped;
static volatile uint32_t s_bus_errors;

static uint32_t s_sent;
static uint32_t s_refused;

static bool on_rx_done(twai_node_handle_t node, const twai_rx_done_event_data_t *event, void *context)
{
    uint8_t data[8] = {0};
    twai_frame_t rx = {.buffer = data, .buffer_len = sizeof(data)};
    BaseType_t task_woken = pdFALSE;

    if (twai_node_receive_from_isr(node, &rx) != ESP_OK) {
        return false;
    }
    can_frame_t frame = {
        .id = rx.header.id,
        .extended = rx.header.ide,
        .remote = rx.header.rtr,
        .dlc = rx.header.dlc > 8 ? 8 : (uint8_t)rx.header.dlc,
    };
    memcpy(frame.data, data, sizeof(frame.data));
    s_received = s_received + 1;
    if (xQueueSendFromISR(s_rx_queue, &frame, &task_woken) != pdTRUE) {
        s_dropped = s_dropped + 1;
    }
    return task_woken == pdTRUE;
}

static bool on_tx_done(twai_node_handle_t node, const twai_tx_done_event_data_t *event, void *context)
{
    BaseType_t task_woken = pdFALSE;

    s_send_success = event->is_tx_success;
    xSemaphoreGiveFromISR(s_send_done, &task_woken);
    return task_woken == pdTRUE;
}

static bool on_state_change(twai_node_handle_t node, const twai_state_change_event_data_t *event, void *context)
{
    if (event->new_sta == TWAI_ERROR_BUS_OFF) {
        s_bus_off = true;
    }
    return false;
}

static bool on_error(twai_node_handle_t node, const twai_error_event_data_t *event, void *context)
{
    s_bus_errors = s_bus_errors + 1;
    return false;
}

bool can_gate_init(void)
{
    s_rx_queue = xQueueCreate(RX_QUEUE_LENGTH, sizeof(can_frame_t));
    s_send_done = xSemaphoreCreateBinary();
    return s_rx_queue != NULL && s_send_done != NULL;
}

static bool stop_node(void)
{
    s_mode = CAN_MODE_OFF;
    if (s_node == NULL) {
        return true;
    }
    /* After bus-off the driver already counts as disabled and reports INVALID_STATE. */
    esp_err_t err = twai_node_disable(s_node);
    if (err == ESP_OK || err == ESP_ERR_INVALID_STATE) {
        err = twai_node_delete(s_node);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "stop failed: %s", esp_err_to_name(err));
        return false;
    }
    s_node = NULL;
    return true;
}

bool can_gate_set_mode(can_mode_t mode)
{
    if (!stop_node()) {
        return false;
    }
    xQueueReset(s_rx_queue);
    s_bus_off = false;
    s_tx_pending = false;
    if (mode == CAN_MODE_OFF) {
        return true;
    }

    /* The mode is fixed when the node is created, so every change makes a new one.
     * The TX pin stays assigned in listen-only mode: the controller then holds it
     * at the idle level instead of leaving the module input open. */
    const twai_onchip_node_config_t config = {
        .io_cfg = {
            .tx = PIN_CAN_TX,
            .rx = PIN_CAN_RX,
            .quanta_clk_out = GPIO_NUM_NC,
            .bus_off_indicator = GPIO_NUM_NC,
        },
        .bit_timing.bitrate = CAN_BITRATE,
        .fail_retry_cnt = 0, /* one attempt only, the software repeats with a limit */
        .tx_queue_depth = 1,
        .flags = {
            .enable_listen_only = (mode == CAN_MODE_LISTEN),
            .enable_self_test = (mode == CAN_MODE_SELF_TEST),
            .enable_loopback = (mode == CAN_MODE_SELF_TEST),
        },
    };
    const twai_event_callbacks_t callbacks = {
        .on_rx_done = on_rx_done,
        .on_tx_done = on_tx_done,
        .on_state_change = on_state_change,
        .on_error = on_error,
    };

    esp_err_t err = twai_new_node_onchip(&config, &s_node);
    if (err != ESP_OK) {
        s_node = NULL;
    } else {
        err = twai_node_register_event_callbacks(s_node, &callbacks, NULL);
        if (err == ESP_OK) {
            err = twai_node_enable(s_node);
        }
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "start failed: %s", esp_err_to_name(err));
        stop_node();
        return false;
    }
    s_mode = mode;
    return true;
}

can_send_result_t can_gate_send(const can_frame_t *frame)
{
    /* Check exactly the copy that is sent. */
    const can_frame_t checked = *frame;

    if (tx_allow_list_check(&checked) != TX_ALLOWED ||
        (s_mode != CAN_MODE_NORMAL && s_mode != CAN_MODE_SELF_TEST)) {
        s_refused++;
        return CAN_SEND_REFUSED;
    }
    if (s_bus_off) {
        return CAN_SEND_BUS_OFF;
    }
    if (s_tx_pending) { /* never finished: only a new start of the driver helps */
        return CAN_SEND_ERROR;
    }

    memcpy(s_tx_data, checked.data, sizeof(s_tx_data));
    s_tx_frame = (twai_frame_t) {
        .header = {.id = checked.id, .dlc = checked.dlc},
        .buffer = s_tx_data,
        .buffer_len = sizeof(s_tx_data),
    };
    xSemaphoreTake(s_send_done, 0); /* clear a leftover signal */
    s_tx_pending = true;
    if (twai_node_transmit(s_node, &s_tx_frame, 0) != ESP_OK) {
        s_tx_pending = false;
        return s_bus_off ? CAN_SEND_BUS_OFF : CAN_SEND_ERROR;
    }
    if (xSemaphoreTake(s_send_done, pdMS_TO_TICKS(SEND_TIMEOUT_MS)) != pdTRUE) {
        return s_bus_off ? CAN_SEND_BUS_OFF : CAN_SEND_ERROR;
    }
    s_tx_pending = false;
    if (s_send_success) {
        s_sent++;
        return CAN_SEND_OK;
    }
    return s_bus_off ? CAN_SEND_BUS_OFF : CAN_SEND_NO_ACK;
}

bool can_gate_receive(can_frame_t *frame, uint32_t timeout_ms)
{
    return xQueueReceive(s_rx_queue, frame, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

bool can_gate_is_bus_off(void)
{
    return s_bus_off;
}

can_counters_t can_gate_counters(void)
{
    return (can_counters_t) {
        .received = s_received,
        .dropped = s_dropped,
        .bus_errors = s_bus_errors,
        .sent = s_sent,
        .refused = s_refused,
    };
}
