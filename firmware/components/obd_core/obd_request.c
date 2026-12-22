#include "obd_request.h"

#include <string.h>

static void init_frame(can_frame_t *frame, uint32_t id)
{
    memset(frame, 0, sizeof(*frame));
    frame->id = id;
    frame->dlc = 8;
    memset(frame->data, OBD_PADDING, sizeof(frame->data));
}

bool obd_build_request(can_frame_t *frame, uint32_t id, const uint8_t *request, uint8_t length)
{
    if (length == 0 || length > OBD_MAX_REQUEST) {
        return false;
    }
    init_frame(frame, id);
    frame->data[0] = length;
    memcpy(&frame->data[1], request, length);
    return true;
}

void obd_build_flow_control(can_frame_t *frame, uint32_t request_id)
{
    /* Flow control always goes to one control unit, never to all of them. */
    init_frame(frame, request_id == OBD_ID_FUNCTIONAL ? OBD_ID_ENGINE : request_id);
    frame->data[0] = 0x30; /* continue to send */
    frame->data[1] = 0;    /* block size: everything in one go */
    frame->data[2] = 0;    /* no minimum pause between frames */
}

uint32_t obd_response_id(uint32_t request_id)
{
    switch (request_id) {
    case OBD_ID_FUNCTIONAL: /* only the answer of the engine is used */
    case OBD_ID_ENGINE:
        return 0x7E8;
    case OBD_ID_GATEWAY: /* VW: request ID + 0x6A */
        return 0x77A;
    case OBD_ID_CLUSTER:
        return 0x77E;
    default:
        return 0;
    }
}
