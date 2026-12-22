#pragma once

#include "can_types.h"

/** Result of the read-only check. Everything except TX_ALLOWED is blocked. */
typedef enum {
    TX_ALLOWED,
    TX_DENIED_FRAME_TYPE,  /**< 29-bit ID or remote frame */
    TX_DENIED_ID,
    TX_DENIED_DLC,
    TX_DENIED_SERVICE,     /**< not a reading service, or not a single frame */
    TX_DENIED_LENGTH,
    TX_DENIED_PADDING,
} tx_verdict_t;

/**
 * The read-only rule of this project, default deny.
 *
 * Allowed are only complete requests of the reading services 01, 02, 03, 07,
 * 09, 19 and 22 and the flow control frame that long answers need.
 */
tx_verdict_t tx_allow_list_check(const can_frame_t *frame);
