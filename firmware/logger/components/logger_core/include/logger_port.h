#pragma once

#include "can_types.h"

/**
 * Everything the logger needs from the board. main.c connects it to the real
 * hardware, the host tests to a simulated bus with its own clock.
 */
typedef struct {
    bool (*set_mode)(can_mode_t mode);
    can_send_result_t (*send)(const can_frame_t *frame);
    bool (*receive)(can_frame_t *frame, uint32_t timeout_ms);
    bool (*is_bus_off)(void);
    can_counters_t (*counters)(void);
    uint32_t (*now_ms)(void);
    const char *(*poll_line)(void);  /**< typed line after Enter, otherwise NULL */
    void (*print)(const char *line);
    void (*print_board_status)(void);  /**< reset reason, chip temperature */
} logger_port_t;
