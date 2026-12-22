#pragma once

#include "can_types.h"

/* Request IDs. Nothing else may be addressed, see tx_allow_list.c. */
#define OBD_ID_FUNCTIONAL 0x7DFu  /* all emission related control units */
#define OBD_ID_ENGINE     0x7E0u
#define OBD_ID_GATEWAY    0x710u  /* VW gateway J533 */
#define OBD_ID_CLUSTER    0x714u  /* VW instrument cluster */

#define OBD_PADDING     0x55u
#define OBD_MAX_REQUEST 7u  /* what fits into one single frame */

/**
 * Builds a request as one single frame (8 bytes, padded with 0x55).
 * Longer requests are not possible on purpose.
 * @return false if the length is 0 or more than 7
 */
bool obd_build_request(can_frame_t *frame, uint32_t id, const uint8_t *request, uint8_t length);

/** Builds "please continue" for a long answer to a request that went to request_id. */
void obd_build_flow_control(can_frame_t *frame, uint32_t request_id);

/** ID on which the control unit answers, 0 if the request ID is unknown. */
uint32_t obd_response_id(uint32_t request_id);
