#pragma once

#include "can_types.h"

/**
 * Plays the engine control unit on the desk. All values are invented.
 * It only answers questions and never sends on its own.
 */
typedef struct {
    bool (*send)(const can_frame_t *frame);
    bool engine_running;
    bool muted;               /**< receives, but does not answer */
    uint32_t engine_start_ms;

    uint8_t answer[32];       /**< answer that is being sent or waits */
    uint8_t answer_length;
    bool answer_delayed;      /**< "comes later" was sent, the answer follows */
    bool waiting_for_flow_control;
    uint32_t wait_start_ms;
} ecu_sim_t;

/** Starts with a running engine. */
void ecu_sim_init(ecu_sim_t *sim, bool (*send)(const can_frame_t *frame), uint32_t now_ms);

void ecu_sim_set_engine(ecu_sim_t *sim, bool running, uint32_t now_ms);

void ecu_sim_handle_frame(ecu_sim_t *sim, const can_frame_t *frame, uint32_t now_ms);

/** Call every few milliseconds, sends delayed answers. */
void ecu_sim_tick(ecu_sim_t *sim, uint32_t now_ms);
