#pragma once

#include <stdbool.h>
#include <stddef.h>

#define LINE_INPUT_MAX 64

/** Collects typed characters until Enter. Pure C, tested on the PC. */
typedef struct {
    char text[LINE_INPUT_MAX];
    size_t length;
} line_input_t;

typedef enum {
    LINE_INPUT_NOTHING,   /**< character ignored */
    LINE_INPUT_ADDED,     /**< character stored, show it */
    LINE_INPUT_REMOVED,   /**< last character deleted, remove it on screen */
    LINE_INPUT_COMPLETE,  /**< Enter pressed, text is ready */
} line_input_event_t;

/** After LINE_INPUT_COMPLETE set length to 0 to start the next line. */
line_input_event_t line_input_feed(line_input_t *line, char c);
