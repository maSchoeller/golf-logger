#pragma once

#include "can_types.h"

/**
 * CAN access of the simulator. It sends answers without the read-only check of
 * the logger. That is why it lives here and is never part of the logger.
 */

/** Starts (or restarts) the CAN driver. */
bool sim_can_start(void);

/** Sends one frame and waits until it is out. */
bool sim_can_transmit(const can_frame_t *frame);

/** @return false if nothing arrived within the time */
bool sim_can_receive(can_frame_t *frame, uint32_t timeout_ms);

bool sim_can_is_bus_off(void);
