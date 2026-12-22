#include "tx_allow_list.h"

#include <stddef.h>

#include "obd_request.h"

#define ANY_SUBFUNCTION (-1)

typedef struct {
    uint8_t service;
    int16_t subfunction;      /* second byte, or ANY_SUBFUNCTION */
    uint8_t length;           /* exact number of request bytes */
    bool functional_allowed;  /* may go to 0x7DF (all control units) */
} read_rule_t;

/* Never add 04 (clear codes), 08, 10, 11, 14, 27, 28, 2E, 2F, 31, 34 or 3E. */
static const read_rule_t s_rules[] = {
    {0x01, ANY_SUBFUNCTION, 2, true},   /* current value: PID */
    {0x02, ANY_SUBFUNCTION, 3, true},   /* freeze frame: PID, frame number */
    {0x03, ANY_SUBFUNCTION, 1, true},   /* stored fault codes */
    {0x07, ANY_SUBFUNCTION, 1, true},   /* pending fault codes */
    {0x09, ANY_SUBFUNCTION, 2, true},   /* vehicle information: type */
    {0x22, ANY_SUBFUNCTION, 3, false},  /* read one data identifier */
    {0x19, 0x01, 3, false},             /* number of fault codes: mask */
    {0x19, 0x02, 3, false},             /* fault codes: mask */
    {0x19, 0x04, 6, false},             /* snapshot: code (3), record */
    {0x19, 0x06, 6, false},             /* extended data: code (3), record */
    {0x19, 0x0A, 2, false},             /* supported fault codes */
};

static bool padding_is_clean(const can_frame_t *frame, uint8_t first)
{
    for (uint8_t i = first; i < 8; i++) {
        if (frame->data[i] != OBD_PADDING) {
            return false;
        }
    }
    return true;
}

static tx_verdict_t check_flow_control(const can_frame_t *frame)
{
    if (frame->id == OBD_ID_FUNCTIONAL) {
        return TX_DENIED_ID;
    }
    /* Only "continue, no pauses, no block limit" is ever sent. */
    if (frame->data[0] != 0x30 || frame->data[1] != 0 || frame->data[2] != 0) {
        return TX_DENIED_SERVICE;
    }
    return padding_is_clean(frame, 3) ? TX_ALLOWED : TX_DENIED_PADDING;
}

static tx_verdict_t check_request(const can_frame_t *frame)
{
    const uint8_t length = frame->data[0]; /* 0x0N = single frame, N bytes */
    const uint8_t service = frame->data[1];
    tx_verdict_t verdict = TX_DENIED_SERVICE;

    if (length == 0 || length > OBD_MAX_REQUEST) {
        return TX_DENIED_LENGTH;
    }
    for (size_t i = 0; i < sizeof(s_rules) / sizeof(s_rules[0]); i++) {
        const read_rule_t *rule = &s_rules[i];
        if (rule->service != service) {
            continue;
        }
        if (frame->id == OBD_ID_FUNCTIONAL && !rule->functional_allowed) {
            continue;
        }
        if (rule->length != length) {
            verdict = TX_DENIED_LENGTH;
            continue;
        }
        if (rule->subfunction != ANY_SUBFUNCTION && rule->subfunction != frame->data[2]) {
            continue;
        }
        return padding_is_clean(frame, (uint8_t)(1 + length)) ? TX_ALLOWED : TX_DENIED_PADDING;
    }
    return verdict;
}

tx_verdict_t tx_allow_list_check(const can_frame_t *frame)
{
    if (frame->extended || frame->remote) {
        return TX_DENIED_FRAME_TYPE;
    }
    if (frame->id != OBD_ID_FUNCTIONAL && frame->id != OBD_ID_ENGINE &&
        frame->id != OBD_ID_GATEWAY && frame->id != OBD_ID_CLUSTER) {
        return TX_DENIED_ID;
    }
    if (frame->dlc != 8) {
        return TX_DENIED_DLC;
    }
    switch (frame->data[0] >> 4) {
    case 0x0:
        return check_request(frame);
    case 0x3:
        return check_flow_control(frame);
    default: /* first frame, consecutive frame or unknown: long requests do not exist here */
        return TX_DENIED_SERVICE;
    }
}
