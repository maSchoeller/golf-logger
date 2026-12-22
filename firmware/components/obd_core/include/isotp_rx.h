#pragma once

#include "can_types.h"

/* More than any answer needed here. Longer answers are rejected. */
#define ISOTP_RX_MAX 256u

/** What the caller has to do after a frame was fed in. */
typedef enum {
    ISOTP_RX_IGNORED,             /**< frame does not belong to an answer */
    ISOTP_RX_SEND_FLOW_CONTROL,   /**< long answer has started, send flow control now */
    ISOTP_RX_IN_PROGRESS,         /**< part of a long answer stored */
    ISOTP_RX_COMPLETE,            /**< payload and length are valid */
    ISOTP_RX_ERROR_SEQUENCE,      /**< a part is missing or came twice */
    ISOTP_RX_ERROR_TOO_LONG,
    ISOTP_RX_ERROR_FORMAT,
} isotp_rx_event_t;

/**
 * Puts answers together that are split over several CAN frames (ISO 15765-2).
 * This is the receiving half only. Split sending does not exist in this project.
 */
typedef struct {
    bool active;            /**< a long answer is being received */
    uint8_t next_sequence;
    uint16_t length;        /**< announced total length */
    uint16_t received;
    uint8_t payload[ISOTP_RX_MAX];
} isotp_rx_t;

void isotp_rx_reset(isotp_rx_t *rx);

/** Feeds one frame of the expected answer ID. */
isotp_rx_event_t isotp_rx_feed(isotp_rx_t *rx, const can_frame_t *frame);
