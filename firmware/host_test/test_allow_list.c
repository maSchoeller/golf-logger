#include "check.h"
#include "obd_request.h"
#include "tx_allow_list.h"

static can_frame_t make(uint32_t id, const uint8_t *request, uint8_t length)
{
    can_frame_t frame;
    CHECK(obd_build_request(&frame, id, request, length));
    return frame;
}

#define REQUEST(id, ...) \
    make(id, (const uint8_t[]) {__VA_ARGS__}, (uint8_t)sizeof((const uint8_t[]) {__VA_ARGS__}))

static tx_verdict_t check(can_frame_t frame)
{
    return tx_allow_list_check(&frame);
}

static void test_allowed(void)
{
    static const uint32_t ids[] = {0x7DF, 0x7E0, 0x710, 0x714};

    for (int i = 0; i < 4; i++) {
        CHECK(check(REQUEST(ids[i], 0x01, 0x0C)) == TX_ALLOWED);
        CHECK(check(REQUEST(ids[i], 0x02, 0x0C, 0x00)) == TX_ALLOWED);
        CHECK(check(REQUEST(ids[i], 0x03)) == TX_ALLOWED);
        CHECK(check(REQUEST(ids[i], 0x07)) == TX_ALLOWED);
        CHECK(check(REQUEST(ids[i], 0x09, 0x02)) == TX_ALLOWED);
    }
    for (int i = 1; i < 4; i++) {
        can_frame_t flow_control;
        CHECK(check(REQUEST(ids[i], 0x22, 0x20, 0x2F)) == TX_ALLOWED);
        CHECK(check(REQUEST(ids[i], 0x19, 0x02, 0xFF)) == TX_ALLOWED);
        obd_build_flow_control(&flow_control, ids[i]);
        CHECK(flow_control.id == ids[i]);
        CHECK(check(flow_control) == TX_ALLOWED);
    }
}

/* Services that change something in the car must never get through. */
static void test_writing_services(void)
{
    CHECK(check(REQUEST(0x7E0, 0x04)) == TX_DENIED_SERVICE);             /* clear codes */
    CHECK(check(REQUEST(0x7DF, 0x04)) == TX_DENIED_SERVICE);
    CHECK(check(REQUEST(0x7E0, 0x08, 0x00)) == TX_DENIED_SERVICE);       /* control a test */
    CHECK(check(REQUEST(0x7E0, 0x10, 0x03)) == TX_DENIED_SERVICE);       /* change session */
    CHECK(check(REQUEST(0x7E0, 0x11, 0x01)) == TX_DENIED_SERVICE);       /* reset */
    CHECK(check(REQUEST(0x7E0, 0x14, 0xFF, 0xFF, 0xFF)) == TX_DENIED_SERVICE); /* clear codes */
    CHECK(check(REQUEST(0x7E0, 0x27, 0x01)) == TX_DENIED_SERVICE);       /* security access */
    CHECK(check(REQUEST(0x7E0, 0x28, 0x00, 0x01)) == TX_DENIED_SERVICE); /* silence others */
    CHECK(check(REQUEST(0x7E0, 0x2E, 0x20, 0x2F, 0x00)) == TX_DENIED_SERVICE); /* write */
    CHECK(check(REQUEST(0x7E0, 0x2F, 0x20, 0x2F, 0x03)) == TX_DENIED_SERVICE); /* actuate */
    CHECK(check(REQUEST(0x7E0, 0x31, 0x01, 0x20, 0x2F)) == TX_DENIED_SERVICE); /* routine */
    CHECK(check(REQUEST(0x7E0, 0x34, 0x00, 0x44)) == TX_DENIED_SERVICE); /* download */
    CHECK(check(REQUEST(0x7E0, 0x3E, 0x00)) == TX_DENIED_SERVICE);       /* tester present */
    CHECK(check(REQUEST(0x7E0, 0x85, 0x02)) == TX_DENIED_SERVICE);       /* code storage off */
}

static void test_wrong_shape(void)
{
    can_frame_t frame;

    /* wrong length for the service */
    CHECK(check(REQUEST(0x7E0, 0x01)) == TX_DENIED_LENGTH);
    CHECK(check(REQUEST(0x7E0, 0x01, 0x0C, 0x0D)) == TX_DENIED_LENGTH);
    CHECK(check(REQUEST(0x7E0, 0x03, 0x00)) == TX_DENIED_LENGTH);
    CHECK(check(REQUEST(0x7E0, 0x22, 0x20)) == TX_DENIED_LENGTH);
    CHECK(check(REQUEST(0x7E0, 0x22, 0x20, 0x2F, 0x20)) == TX_DENIED_LENGTH);
    CHECK(check(REQUEST(0x7E0, 0x19, 0x02)) != TX_ALLOWED);
    CHECK(check(REQUEST(0x7E0, 0x19, 0x82, 0xFF)) != TX_ALLOWED); /* "do not answer" */

    /* VW services never go to everybody */
    CHECK(check(REQUEST(0x7DF, 0x22, 0x20, 0x2F)) == TX_DENIED_SERVICE);
    CHECK(check(REQUEST(0x7DF, 0x19, 0x02, 0xFF)) == TX_DENIED_SERVICE);

    /* other control units, answer IDs */
    CHECK(check(REQUEST(0x7E1, 0x01, 0x0C)) == TX_DENIED_ID);
    CHECK(check(REQUEST(0x7E8, 0x01, 0x0C)) == TX_DENIED_ID);
    CHECK(check(REQUEST(0x713, 0x01, 0x0C)) == TX_DENIED_ID);
    CHECK(check(REQUEST(0x000, 0x01, 0x0C)) == TX_DENIED_ID);

    frame = REQUEST(0x7E0, 0x01, 0x0C);
    frame.extended = true;
    CHECK(check(frame) == TX_DENIED_FRAME_TYPE);
    frame = REQUEST(0x7E0, 0x01, 0x0C);
    frame.remote = true;
    CHECK(check(frame) == TX_DENIED_FRAME_TYPE);

    for (int dlc = 0; dlc <= 255; dlc++) {
        frame = REQUEST(0x7E0, 0x01, 0x0C);
        frame.dlc = (uint8_t)dlc;
        CHECK(check(frame) == (dlc == 8 ? TX_ALLOWED : TX_DENIED_DLC));
    }

    frame = REQUEST(0x7E0, 0x01, 0x0C);
    frame.data[7] = 0x00;
    CHECK(check(frame) == TX_DENIED_PADDING);

    /* first and consecutive frame of a long request */
    frame = REQUEST(0x7E0, 0x01, 0x0C);
    frame.data[0] = 0x10;
    CHECK(check(frame) == TX_DENIED_SERVICE);
    frame.data[0] = 0x21;
    CHECK(check(frame) == TX_DENIED_SERVICE);

    /* flow control: only the one fixed form, only to one control unit */
    obd_build_flow_control(&frame, 0x7E0);
    frame.id = 0x7DF;
    CHECK(check(frame) == TX_DENIED_ID);
    for (int byte = 0; byte < 8; byte++) {
        obd_build_flow_control(&frame, 0x7E0);
        frame.data[byte] ^= 0x01;
        CHECK(check(frame) != TX_ALLOWED);
    }
}

/* The complete rule, written down a second time and compared for every ID and
 * every combination of the first three data bytes that matters. */
static bool expected(uint32_t id, uint8_t first, uint8_t service, uint8_t third)
{
    const bool everybody = id == 0x7DF;
    if (!everybody && id != 0x7E0 && id != 0x710 && id != 0x714) {
        return false;
    }
    switch (service) {
    case 0x01: case 0x09: return first == 2;
    case 0x02: return first == 3;
    case 0x03: case 0x07: return first == 1 && third == 0x55;
    case 0x22: return first == 3 && !everybody;
    case 0x19:
        if (everybody) {
            return false;
        }
        return (first == 3 && (third == 0x01 || third == 0x02)) ||
               (first == 6 && (third == 0x04 || third == 0x06)) || (first == 2 && third == 0x0A);
    default: return false;
    }
}

static void test_every_combination(void)
{
    static const uint8_t thirds[] = {0x00, 0x01, 0x02, 0x04, 0x06, 0x0A, 0x55, 0x82};
    long wrong = 0;
    long allowed = 0;

    for (uint32_t id = 0; id < 0x800; id++) {
        const bool known_id = id == 0x7DF || id == 0x7E0 || id == 0x710 || id == 0x714;
        for (int first = 0; first < 256; first++) {
            if (!known_id && first > 7 && first != 0x30) {
                continue; /* saves time, the ID alone is already refused */
            }
            for (int service = 0; service < 256; service++) {
                for (size_t t = 0; t < sizeof(thirds); t++) {
                    can_frame_t frame = {.id = id, .dlc = 8};
                    memset(frame.data, 0x55, 8);
                    frame.data[0] = (uint8_t)first;
                    frame.data[1] = (uint8_t)service;
                    frame.data[2] = thirds[t];
                    const bool is_allowed = tx_allow_list_check(&frame) == TX_ALLOWED;
                    const bool is_flow_control = first == 0x30 && service == 0 && thirds[t] == 0 &&
                                                 (id == 0x7E0 || id == 0x710 || id == 0x714);
                    allowed += is_allowed;
                    wrong += is_allowed != (is_flow_control ||
                                            expected(id, (uint8_t)first, (uint8_t)service, thirds[t]));
                }
            }
        }
    }
    CHECK(wrong == 0);
    CHECK(allowed > 0);
}

static void test_builder(void)
{
    static const uint8_t eight[8] = {0x22};
    can_frame_t frame = REQUEST(0x7E0, 0x01, 0x0C);
    static const uint8_t bytes[8] = {0x02, 0x01, 0x0C, 0x55, 0x55, 0x55, 0x55, 0x55};

    CHECK(frame.id == 0x7E0 && frame.dlc == 8 && !frame.extended && !frame.remote);
    CHECK(memcmp(frame.data, bytes, 8) == 0);
    CHECK(!obd_build_request(&frame, 0x7E0, eight, 8)); /* long requests do not exist */
    CHECK(!obd_build_request(&frame, 0x7E0, eight, 0));

    obd_build_flow_control(&frame, 0x7DF);
    CHECK(frame.id == 0x7E0);
    CHECK(obd_response_id(0x7DF) == 0x7E8 && obd_response_id(0x7E0) == 0x7E8);
    CHECK(obd_response_id(0x710) == 0x77A && obd_response_id(0x714) == 0x77E);
    CHECK(obd_response_id(0x7E1) == 0);
}

int main(void)
{
    test_allowed();
    test_writing_services();
    test_wrong_shape();
    test_every_combination();
    test_builder();
    return finish();
}
