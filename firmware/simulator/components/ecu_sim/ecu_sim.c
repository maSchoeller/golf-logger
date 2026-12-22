#include "ecu_sim.h"

#include <string.h>

#include "obd_request.h"

#define RESPONSE_ID          0x7E8
#define DELAYED_ANSWER_MS    300
#define FLOW_CONTROL_WAIT_MS 1000

#define NRC_SERVICE_NOT_SUPPORTED     0x11
#define NRC_SUBFUNCTION_NOT_SUPPORTED 0x12
#define NRC_WRONG_LENGTH              0x13
#define NRC_NOT_AVAILABLE             0x31
#define NRC_PENDING                   0x78

/* 17 characters like a real one, but obviously invented. */
static const char FAKE_VIN[] = "TESTVIN0000000000";
static const char FAKE_PART_NUMBER[] = "SIMULATOR-TEILENUMMER";

static const uint8_t s_pids[] = {0x04, 0x05, 0x0C, 0x0D, 0x0F, 0x2F, 0x42};

/* Rises from low to high and falls again, over and over. */
static uint32_t wave(uint32_t time_ms, uint32_t period_ms, uint32_t low, uint32_t high)
{
    const uint32_t half = period_ms / 2;
    const uint32_t position = time_ms % period_ms;
    const uint32_t distance = position < half ? position : period_ms - position;
    return low + (high - low) * distance / half;
}

/* ---- Sending answers ---- */

static bool send_frame(ecu_sim_t *sim, const uint8_t *data, uint8_t length)
{
    can_frame_t frame = {.id = RESPONSE_ID, .dlc = 8};

    memset(frame.data, 0xAA, sizeof(frame.data));
    memcpy(frame.data, data, length);
    return sim->send(&frame);
}

static void send_negative(ecu_sim_t *sim, uint8_t service, uint8_t reason)
{
    const uint8_t data[4] = {3, 0x7F, service, reason};
    send_frame(sim, data, sizeof(data));
}

static void send_answer(ecu_sim_t *sim, uint32_t now_ms)
{
    uint8_t data[8];

    if (sim->answer_length <= 7) {
        data[0] = sim->answer_length;
        memcpy(&data[1], sim->answer, sim->answer_length);
        send_frame(sim, data, (uint8_t)(1 + sim->answer_length));
        return;
    }
    data[0] = 0x10; /* first frame, the rest follows after flow control */
    data[1] = sim->answer_length;
    memcpy(&data[2], sim->answer, 6);
    sim->waiting_for_flow_control = send_frame(sim, data, sizeof(data));
    sim->wait_start_ms = now_ms;
}

static void send_remaining_parts(ecu_sim_t *sim)
{
    uint8_t sequence = 1;

    sim->waiting_for_flow_control = false;
    for (uint8_t done = 6; done < sim->answer_length; sequence++) {
        const uint8_t missing = (uint8_t)(sim->answer_length - done);
        const uint8_t count = missing < 7 ? missing : 7;
        uint8_t data[8];

        data[0] = (uint8_t)(0x20 | (sequence & 0x0F));
        memcpy(&data[1], &sim->answer[done], count);
        if (!send_frame(sim, data, (uint8_t)(1 + count))) {
            return;
        }
        done = (uint8_t)(done + count);
    }
}

/* ---- Building answers ---- */

static void add_byte(ecu_sim_t *sim, uint32_t value)
{
    sim->answer[sim->answer_length++] = (uint8_t)value;
}

static void add_word(ecu_sim_t *sim, uint32_t value)
{
    add_byte(sim, value >> 8);
    add_byte(sim, value & 0xFF);
}

static void add_text(ecu_sim_t *sim, const char *text)
{
    while (*text != '\0') {
        add_byte(sim, (uint8_t)*text++);
    }
}

/* Which of our PIDs lie in base + 1 to base + 32, and is there a further range? */
static uint32_t support_bitmap(uint8_t base)
{
    uint32_t bitmap = 0;

    for (size_t i = 0; i < sizeof(s_pids); i++) {
        const int offset = s_pids[i] - base - 1;
        if (offset >= 32) {
            bitmap |= 1; /* the last bit announces the next range */
        } else if (offset >= 0) {
            bitmap |= 0x80000000u >> offset;
        }
    }
    return bitmap;
}

static bool add_current_value(ecu_sim_t *sim, uint8_t pid, uint32_t now_ms)
{
    const bool running = sim->engine_running;
    const uint32_t time = now_ms - sim->engine_start_ms;
    const uint32_t warm_up = time / 2000 < 70 ? time / 2000 : 70;

    if (pid % 0x20 == 0) {
        const uint32_t bitmap = support_bitmap(pid);
        if (bitmap == 0) {
            return false;
        }
        add_word(sim, bitmap >> 16);
        add_word(sim, bitmap & 0xFFFF);
        return true;
    }
    switch (pid) {
    case 0x04: /* load */
        add_byte(sim, running ? wave(time, 20000, 50, 150) : 0);
        return true;
    case 0x05: /* coolant: warms up from 20 to 90 degrees */
        add_byte(sim, 40 + 20 + (running ? warm_up : 0));
        return true;
    case 0x0C: /* engine speed: 850 to 2600 */
        add_word(sim, running ? wave(time, 20000, 850, 2600) * 4 : 0);
        return true;
    case 0x0D: /* speed: 0 to 60 */
        add_byte(sim, running ? wave(time, 20000, 0, 60) : 0);
        return true;
    case 0x0F: /* intake air: 18 degrees */
        add_byte(sim, 40 + 18);
        return true;
    case 0x2F: /* fuel level: about 62 percent */
        add_byte(sim, 158);
        return true;
    case 0x42: /* voltage */
        add_word(sim, running ? 14100 : 12400);
        return true;
    default:
        return false;
    }
}

/* Fills sim->answer. Returns 0, or the reason for a negative response. */
static uint8_t build_answer(ecu_sim_t *sim, const uint8_t *request, uint8_t length, uint32_t now_ms)
{
    sim->answer_length = 0;
    add_byte(sim, request[0] | 0x40);

    switch (request[0]) {
    case 0x01:
        if (length != 2) {
            return NRC_WRONG_LENGTH;
        }
        add_byte(sim, request[1]);
        return add_current_value(sim, request[1], now_ms) ? 0 : NRC_SUBFUNCTION_NOT_SUPPORTED;

    case 0x03: /* one invented stored code: P1234 */
        add_byte(sim, 1);
        add_word(sim, 0x1234);
        return 0;

    case 0x07: /* no pending codes */
        add_byte(sim, 0);
        return 0;

    case 0x09:
        if (length != 2) {
            return NRC_WRONG_LENGTH;
        }
        add_byte(sim, request[1]);
        if (request[1] == 0x00) { /* only type 02 is supported */
            add_word(sim, 0x4000);
            add_word(sim, 0);
            return 0;
        }
        if (request[1] == 0x02) {
            add_byte(sim, 1); /* number of data items */
            add_text(sim, FAKE_VIN);
            return 0;
        }
        return NRC_SUBFUNCTION_NOT_SUPPORTED;

    case 0x22: {
        if (length != 3) {
            return NRC_WRONG_LENGTH;
        }
        const uint32_t did = ((uint32_t)request[1] << 8) | request[2];
        add_word(sim, did);
        if (did == 0x202F) { /* 90.0 degrees, if it is really the oil temperature */
            add_word(sim, 3631);
            return 0;
        }
        if (did == 0xF187) { /* long answer that also comes late */
            add_text(sim, FAKE_PART_NUMBER);
            sim->answer_delayed = true;
            return 0;
        }
        return NRC_NOT_AVAILABLE;
    }

    default:
        return NRC_SERVICE_NOT_SUPPORTED;
    }
}

/* ---- Interface ---- */

void ecu_sim_init(ecu_sim_t *sim, bool (*send)(const can_frame_t *frame), uint32_t now_ms)
{
    memset(sim, 0, sizeof(*sim));
    sim->send = send;
    sim->engine_running = true;
    sim->engine_start_ms = now_ms;
}

void ecu_sim_set_engine(ecu_sim_t *sim, bool running, uint32_t now_ms)
{
    if (running && !sim->engine_running) {
        sim->engine_start_ms = now_ms;
    }
    sim->engine_running = running;
}

void ecu_sim_handle_frame(ecu_sim_t *sim, const can_frame_t *frame, uint32_t now_ms)
{
    const bool functional = frame->id == OBD_ID_FUNCTIONAL;
    const uint8_t length = frame->data[0];

    if (sim->muted || frame->extended || frame->remote || frame->dlc != 8 ||
        (!functional && frame->id != OBD_ID_ENGINE)) {
        return;
    }
    if (frame->data[0] == 0x30 && !functional) {
        if (sim->waiting_for_flow_control) {
            send_remaining_parts(sim);
        }
        return;
    }
    if (length == 0 || length > 7) {
        return; /* not a single frame, the logger never sends anything longer */
    }

    sim->waiting_for_flow_control = false;
    sim->answer_delayed = false;
    const uint8_t reason = build_answer(sim, &frame->data[1], length, now_ms);
    if (reason != 0) {
        /* A question to everybody is not refused, control units just stay silent. */
        if (!functional) {
            send_negative(sim, frame->data[1], reason);
        }
    } else if (sim->answer_delayed) {
        send_negative(sim, frame->data[1], NRC_PENDING);
        sim->wait_start_ms = now_ms;
    } else {
        send_answer(sim, now_ms);
    }
}

void ecu_sim_tick(ecu_sim_t *sim, uint32_t now_ms)
{
    const uint32_t waited = now_ms - sim->wait_start_ms;

    if (sim->answer_delayed && waited >= DELAYED_ANSWER_MS) {
        sim->answer_delayed = false;
        if (!sim->muted) {
            send_answer(sim, now_ms);
        }
    } else if (sim->waiting_for_flow_control && waited >= FLOW_CONTROL_WAIT_MS) {
        sim->waiting_for_flow_control = false;
    }
}
