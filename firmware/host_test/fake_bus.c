#include "fake_bus.h"

#include <stdio.h>
#include <string.h>

#include "tx_allow_list.h"

#define QUEUE_LENGTH 128 /* as in can_gate.c */

fake_bus_t g_bus;

static can_frame_t s_queue[QUEUE_LENGTH];
static int s_queue_first;
static int s_queue_count;

static void queue_add(const can_frame_t *frame)
{
    if (g_bus.mode == CAN_MODE_OFF) {
        return;
    }
    g_bus.counters.received++;
    if (s_queue_count == QUEUE_LENGTH) {
        g_bus.counters.dropped++;
        return;
    }
    s_queue[(s_queue_first + s_queue_count++) % QUEUE_LENGTH] = *frame;
}

void fake_bus_inject(uint32_t id, bool extended, const uint8_t data[8])
{
    can_frame_t frame = {.id = id, .extended = extended, .dlc = 8};
    memcpy(frame.data, data, 8);
    queue_add(&frame);
}

static bool ecu_send(const can_frame_t *frame)
{
    if (g_bus.lose_part == 0 || frame->data[0] != (0x20 | g_bus.lose_part)) {
        queue_add(frame);
    }
    return true;
}

/* First part of a 32 byte answer to "did 7E0 202F". */
static void send_first_frame(void)
{
    static const uint8_t first_frame[8] = {0x10, 0x20, 0x62, 0x20, 0x2F, 0x01, 0x02, 0x03};
    fake_bus_inject(0x7E8, false, first_frame);
}

static void one_millisecond(void)
{
    static const uint8_t noise[8] = {0};

    g_bus.now_ms++;
    g_bus.normal_mode_ms += g_bus.mode == CAN_MODE_NORMAL;
    g_bus.counters.bus_errors += g_bus.errors_per_ms;
    const uint32_t noise_period_ms =
        g_bus.noise_needs_ack && g_bus.mode == CAN_MODE_NORMAL ? 500 : g_bus.noise_period_ms;
    if (noise_period_ms != 0 && g_bus.now_ms % noise_period_ms == 0) {
        /* Without an acknowledge the sender adds 8 to its error counter each time and
         * sends visible error flags until the counter reaches 128, after that it is quiet. */
        if (g_bus.was_acknowledged && g_bus.mode == CAN_MODE_LISTEN) {
            g_bus.counters.bus_errors += 16;
        }
        g_bus.was_acknowledged = g_bus.mode == CAN_MODE_NORMAL;
        for (uint32_t i = 0; i < g_bus.noise_per_period; i++) {
            fake_bus_inject(0x17F00010, true, noise);
        }
    }
    if (g_bus.engine_off_at_ms != 0 && g_bus.now_ms == g_bus.engine_off_at_ms) {
        ecu_sim_set_engine(&g_bus.ecu, false, g_bus.now_ms);
    }
    if (g_bus.ecu_connected) {
        ecu_sim_tick(&g_bus.ecu, g_bus.now_ms);
    }
}

static bool set_mode(can_mode_t mode)
{
    s_queue_count = 0;
    g_bus.bus_off = false;
    if (g_bus.start_fails) {
        g_bus.mode = CAN_MODE_OFF;
        return false;
    }
    g_bus.mode = mode;
    return true;
}

/* Same order of checks as can_gate_send(). */
static can_send_result_t send(const can_frame_t *frame)
{
    if (tx_allow_list_check(frame) != TX_ALLOWED ||
        (g_bus.mode != CAN_MODE_NORMAL && g_bus.mode != CAN_MODE_SELF_TEST)) {
        g_bus.counters.refused++;
        return CAN_SEND_REFUSED;
    }
    if (g_bus.bus_off) {
        return CAN_SEND_BUS_OFF;
    }
    if (g_bus.sent_count < FAKE_BUS_LOG) {
        g_bus.sent[g_bus.sent_count++] = (sent_frame_t) {g_bus.now_ms, g_bus.mode, *frame};
    }
    one_millisecond();
    if (g_bus.mode == CAN_MODE_SELF_TEST) {
        if (g_bus.module_broken) {
            return CAN_SEND_NO_ACK;
        }
        queue_add(frame);
    } else if (!g_bus.ecu_connected) {
        return CAN_SEND_NO_ACK;
    } else if (g_bus.only_first_frames) {
        send_first_frame();
    } else {
        ecu_sim_handle_frame(&g_bus.ecu, frame, g_bus.now_ms);
    }
    g_bus.counters.sent++;
    return CAN_SEND_OK;
}

static bool receive(can_frame_t *frame, uint32_t timeout_ms)
{
    while (s_queue_count == 0) {
        if (timeout_ms == 0) {
            return false;
        }
        timeout_ms--;
        one_millisecond();
    }
    *frame = s_queue[s_queue_first];
    s_queue_first = (s_queue_first + 1) % QUEUE_LENGTH;
    s_queue_count--;
    return true;
}

static bool is_bus_off(void)
{
    return g_bus.bus_off;
}

static can_counters_t counters(void)
{
    return g_bus.counters;
}

static uint32_t now_ms(void)
{
    return g_bus.now_ms;
}

static const char *poll_line(void)
{
    if (g_bus.line_at_ms != 0 && g_bus.now_ms >= g_bus.line_at_ms) {
        g_bus.line_at_ms = 0;
        return g_bus.typed_line;
    }
    return NULL;
}

static void print(const char *line)
{
    const size_t length = strlen(line);

    if (g_bus.output_length + length + 2 <= sizeof(g_bus.output)) {
        memcpy(&g_bus.output[g_bus.output_length], line, length);
        g_bus.output_length += length;
        g_bus.output[g_bus.output_length++] = '\n';
        g_bus.output[g_bus.output_length] = '\0';
    }
    if (g_bus.echo_output) {
        puts(line);
    }
}

static void print_board_status(void)
{
}

const logger_port_t g_fake_port = {
    .set_mode = set_mode,
    .send = send,
    .receive = receive,
    .is_bus_off = is_bus_off,
    .counters = counters,
    .now_ms = now_ms,
    .poll_line = poll_line,
    .print = print,
    .print_board_status = print_board_status,
};

void fake_bus_reset(void)
{
    memset(&g_bus, 0, sizeof(g_bus));
    s_queue_first = 0;
    s_queue_count = 0;
    g_bus.now_ms = 1000;
    g_bus.ecu_connected = true;
    ecu_sim_init(&g_bus.ecu, ecu_send, g_bus.now_ms);
}

void fake_bus_idle(logger_t *logger, uint32_t duration_ms)
{
    while (duration_ms > 0) {
        const uint32_t step = duration_ms < 10 ? duration_ms : 10;
        for (uint32_t i = 0; i < step; i++) {
            one_millisecond();
        }
        logger_tick(logger);
        duration_ms -= step;
    }
}
