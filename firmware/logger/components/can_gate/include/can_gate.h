#pragma once

#include "can_types.h"

/**
 * The only way from this firmware to the CAN bus.
 *
 * Every frame passes tx_allow_list_check() right before it is sent. The driver
 * handle never leaves can_gate.c. Call all functions from one task only.
 */

/** Creates the receive queue. The bus stays off until can_gate_set_mode(). */
bool can_gate_init(void);

/** Stops the driver and starts it again in the new mode. On failure the mode is OFF. */
bool can_gate_set_mode(can_mode_t mode);

/** Sends one frame once, without repeating it. Waits until it is done. */
can_send_result_t can_gate_send(const can_frame_t *frame);

/** @return false if nothing arrived within the time */
bool can_gate_receive(can_frame_t *frame, uint32_t timeout_ms);

bool can_gate_is_bus_off(void);

can_counters_t can_gate_counters(void);
