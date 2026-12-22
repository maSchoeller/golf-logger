#include "line_input.h"

line_input_event_t line_input_feed(line_input_t *line, char c)
{
    const unsigned char byte = (unsigned char)c;

    if (c == '\n') {
        line->text[line->length] = '\0';
        return LINE_INPUT_COMPLETE;
    }
    if (byte == 0x08 || byte == 0x7F) { /* backspace */
        if (line->length == 0) {
            return LINE_INPUT_NOTHING;
        }
        /* An umlaut is two bytes: remove 10xxxxxx bytes together with the first one. */
        do {
            line->length--;
        } while (line->length > 0 && ((unsigned char)line->text[line->length] & 0xC0) == 0x80);
        return LINE_INPUT_REMOVED;
    }
    if (byte < 0x20 || line->length >= LINE_INPUT_MAX - 1) {
        return LINE_INPUT_NOTHING;
    }
    line->text[line->length++] = c;
    return LINE_INPUT_ADDED;
}
