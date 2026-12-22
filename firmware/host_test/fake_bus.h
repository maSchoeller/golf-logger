#pragma once

#include "ecu_sim.h"
#include "logger.h"

/**
 * A CAN bus in memory with its own clock. On one side runs the real logic of the
 * logger, on the other side the real logic of the simulator.
 */

#define FAKE_BUS_LOG 4096

typedef struct {
    uint32_t time_ms;
    can_mode_t mode;          /**< mode of the logger when it sent the frame */
    can_frame_t frame;
} sent_frame_t;

typedef struct {
    uint32_t now_ms;
    can_mode_t mode;
    can_counters_t counters;
    ecu_sim_t ecu;

    /* switches for the tests */
    bool ecu_connected;       /**< false: nobody acknowledges */
    bool module_broken;       /**< the self test hears nothing */
    bool bus_off;
    bool start_fails;
    uint32_t noise_period_ms; /**< another node sends every n ms, 0: never */
    uint32_t noise_per_period;
    bool noise_needs_ack;     /**< the noise drops to 2 per second once it is acknowledged */
    uint32_t errors_per_ms;
    uint32_t engine_off_at_ms;
    uint32_t line_at_ms;      /**< time at which the owner enters typed_line, 0: never */
    const char *typed_line;
    int lose_part;            /**< drop this part of long answers, 0: none */
    bool only_first_frames;   /**< broken unit: starts the same long answer again and again */
    bool was_acknowledged;    /**< the noise node had a listener that acknowledges */

    sent_frame_t sent[FAKE_BUS_LOG];
    int sent_count;
    uint32_t normal_mode_ms;  /**< time spent as an active node */
    char output[1 << 20];     /**< everything the logger printed */
    size_t output_length;
    bool echo_output;         /**< also print to the real console */
} fake_bus_t;

extern fake_bus_t g_bus;
extern const logger_port_t g_fake_port;

/** Clears everything. The simulator is connected and its engine runs. */
void fake_bus_reset(void);

/** Puts a frame into the receive queue of the logger. */
void fake_bus_inject(uint32_t id, bool extended, const uint8_t data[8]);

/** Lets time pass while the logger is idle and calls logger_tick(). */
void fake_bus_idle(logger_t *logger, uint32_t duration_ms);
