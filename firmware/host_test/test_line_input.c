#include "check.h"
#include "line_input.h"

static line_input_t s_line;

static line_input_event_t type(const char *text)
{
    line_input_event_t event = LINE_INPUT_NOTHING;
    while (*text != '\0') {
        event = line_input_feed(&s_line, *text++);
    }
    return event;
}

int main(void)
{
    CHECK(type("live\n") == LINE_INPUT_COMPLETE);
    CHECK(strcmp(s_line.text, "live") == 0);

    s_line.length = 0;
    CHECK(type("\n") == LINE_INPUT_COMPLETE && s_line.text[0] == '\0');

    /* backspace removes a whole umlaut */
    s_line.length = 0;
    CHECK(type("hö") == LINE_INPUT_ADDED);
    CHECK(type("\b") == LINE_INPUT_REMOVED && s_line.length == 1);
    CHECK(type("\x7f") == LINE_INPUT_REMOVED && s_line.length == 0);
    CHECK(type("\b") == LINE_INPUT_NOTHING);

    /* far too long input and control characters do no harm */
    for (int i = 0; i < 1000; i++) {
        type("x\x01\x1b");
    }
    CHECK(s_line.length == LINE_INPUT_MAX - 1);
    CHECK(type("\n") == LINE_INPUT_COMPLETE && strlen(s_line.text) == LINE_INPUT_MAX - 1);
    return finish();
}
