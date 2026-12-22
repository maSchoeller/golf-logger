#include "sim_can_transmit.h"

#include <string.h>

#include "esp_log.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#define PIN_CAN_TX       GPIO_NUM_4 /* to "CAN TX" / "CTX" of the module, not crossed */
#define PIN_CAN_RX       GPIO_NUM_5 /* to "CAN RX" / "CRX" of the module */
#define CAN_BITRATE      500000
#define RX_QUEUE_LENGTH  32
#define SEND_TIMEOUT_MS  100

static const char *TAG = "sim_can";

static twai_node_handle_t s_node;
static QueueHandle_t s_rx_queue;
static SemaphoreHandle_t s_send_done;
static uint8_t s_tx_data[8]; /* the driver keeps pointers to these two */
static twai_frame_t s_tx_frame;
static bool s_tx_pending;
static volatile bool s_send_success;
static volatile bool s_bus_off;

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
    xQueueSendFromISR(s_rx_queue, &frame, &task_woken);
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

static bool start_node(void)
{
    const twai_onchip_node_config_t config = {
        .io_cfg = {
            .tx = PIN_CAN_TX,
            .rx = PIN_CAN_RX,
            .quanta_clk_out = GPIO_NUM_NC,
            .bus_off_indicator = GPIO_NUM_NC,
        },
        .bit_timing.bitrate = CAN_BITRATE,
        .fail_retry_cnt = 0,
        .tx_queue_depth = 1,
    };
    const twai_event_callbacks_t callbacks = {
        .on_rx_done = on_rx_done,
        .on_tx_done = on_tx_done,
        .on_state_change = on_state_change,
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
        return false;
    }
    return true;
}

bool sim_can_start(void)
{
    if (s_rx_queue == NULL) {
        s_rx_queue = xQueueCreate(RX_QUEUE_LENGTH, sizeof(can_frame_t));
        s_send_done = xSemaphoreCreateBinary();
        if (s_rx_queue == NULL || s_send_done == NULL) {
            return false;
        }
    }
    if (s_node != NULL) {
        twai_node_disable(s_node); /* reports an error after bus-off, which is fine */
        if (twai_node_delete(s_node) != ESP_OK) {
            return false;
        }
        s_node = NULL;
    }
    xQueueReset(s_rx_queue);
    s_bus_off = false;
    s_tx_pending = false;
    return start_node();
}

bool sim_can_transmit(const can_frame_t *frame)
{
    if (s_node == NULL || s_bus_off) {
        return false;
    }
    if (s_tx_pending) { /* the last frame never finished */
        return false;
    }
    memcpy(s_tx_data, frame->data, sizeof(s_tx_data));
    s_tx_frame = (twai_frame_t) {
        .header = {.id = frame->id, .dlc = frame->dlc},
        .buffer = s_tx_data,
        .buffer_len = frame->dlc,
    };
    xSemaphoreTake(s_send_done, 0);
    s_tx_pending = true;
    if (twai_node_transmit(s_node, &s_tx_frame, 0) != ESP_OK) {
        s_tx_pending = false;
        return false;
    }
    if (xSemaphoreTake(s_send_done, pdMS_TO_TICKS(SEND_TIMEOUT_MS)) != pdTRUE) {
        s_bus_off = true; /* makes main.c restart the driver */
        return false;
    }
    s_tx_pending = false;
    return s_send_success;
}

bool sim_can_receive(can_frame_t *frame, uint32_t timeout_ms)
{
    return xQueueReceive(s_rx_queue, frame, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

bool sim_can_is_bus_off(void)
{
    return s_bus_off;
}
