#include "isotp_rx.h"

#include <string.h>

void isotp_rx_reset(isotp_rx_t *rx)
{
    memset(rx, 0, sizeof(*rx));
}

static isotp_rx_event_t fail(isotp_rx_t *rx, isotp_rx_event_t error)
{
    isotp_rx_reset(rx);
    return error;
}

static isotp_rx_event_t feed_single_frame(isotp_rx_t *rx, const can_frame_t *frame)
{
    const uint8_t length = frame->data[0] & 0x0F;

    if (length == 0 || length > 7 || frame->dlc < length + 1) {
        return fail(rx, ISOTP_RX_ERROR_FORMAT);
    }
    isotp_rx_reset(rx);
    memcpy(rx->payload, &frame->data[1], length);
    rx->length = length;
    rx->received = length;
    return ISOTP_RX_COMPLETE;
}

static isotp_rx_event_t feed_first_frame(isotp_rx_t *rx, const can_frame_t *frame)
{
    if (frame->dlc != 8) {
        return fail(rx, ISOTP_RX_ERROR_FORMAT);
    }
    const uint16_t length = (uint16_t)(((frame->data[0] & 0x0F) << 8) | frame->data[1]);
    /* 0 announces a 32-bit length, which is far more than fits here. */
    if (length == 0 || length > ISOTP_RX_MAX) {
        return fail(rx, ISOTP_RX_ERROR_TOO_LONG);
    }
    if (length < 8) { /* would have been a single frame */
        return fail(rx, ISOTP_RX_ERROR_FORMAT);
    }
    isotp_rx_reset(rx);
    memcpy(rx->payload, &frame->data[2], 6);
    rx->length = length;
    rx->received = 6;
    rx->next_sequence = 1;
    rx->active = true;
    return ISOTP_RX_SEND_FLOW_CONTROL;
}

static isotp_rx_event_t feed_consecutive_frame(isotp_rx_t *rx, const can_frame_t *frame)
{
    if (!rx->active) {
        return ISOTP_RX_IGNORED;
    }
    if ((frame->data[0] & 0x0F) != rx->next_sequence) {
        return fail(rx, ISOTP_RX_ERROR_SEQUENCE);
    }
    const uint16_t missing = (uint16_t)(rx->length - rx->received);
    const uint8_t count = missing < 7 ? (uint8_t)missing : 7;
    if (frame->dlc < count + 1) {
        return fail(rx, ISOTP_RX_ERROR_FORMAT);
    }
    memcpy(&rx->payload[rx->received], &frame->data[1], count);
    rx->received = (uint16_t)(rx->received + count);
    rx->next_sequence = (rx->next_sequence + 1) & 0x0F;
    if (rx->received < rx->length) {
        return ISOTP_RX_IN_PROGRESS;
    }
    rx->active = false;
    return ISOTP_RX_COMPLETE;
}

isotp_rx_event_t isotp_rx_feed(isotp_rx_t *rx, const can_frame_t *frame)
{
    if (frame->remote || frame->dlc == 0 || frame->dlc > 8) {
        return ISOTP_RX_IGNORED;
    }
    switch (frame->data[0] >> 4) {
    case 0x0:
        return feed_single_frame(rx, frame);
    case 0x1:
        return feed_first_frame(rx, frame);
    case 0x2:
        return feed_consecutive_frame(rx, frame);
    default: /* flow control is meant for the other side */
        return ISOTP_RX_IGNORED;
    }
}
