#pragma once

#include "logger_port.h"
#include "obd_client.h"

#define LOGGER_BITMAP_COUNT 6  /* PIDs 00, 20, 40, 60, 80 and A0 */

/**
 * The console of the logger.
 *
 * It always starts in listen-only mode and never sends on its own. Requests are
 * possible only after the owner typed "freigabe", and that permission ends by
 * itself after 10 minutes, after 3 unanswered requests, on a bus problem or when
 * "live" sees that the engine has stopped.
 */
typedef struct {
    const logger_port_t *port;
    can_mode_t mode;
    uint32_t session_start_ms;
    uint8_t unanswered;      /**< requests without an answer in a row */
    uint32_t sequence;       /**< number of the last raw line */
    const char *next_line;   /**< typed while "live" was running, NULL: nothing */
    bool bitmaps_loaded;
    uint8_t bitmaps[LOGGER_BITMAP_COUNT][4];
    obd_client_t client;
    obd_answer_t answer;
} logger_t;

/** Starts in listen-only mode and prints the greeting. */
void logger_init(logger_t *logger, const logger_port_t *port);

/** Runs one typed command. */
void logger_handle_line(logger_t *logger, const char *line);

/** Call regularly while no command runs. Ends the permission when it is over. */
void logger_tick(logger_t *logger);
