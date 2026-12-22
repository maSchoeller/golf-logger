#include "check.h"
#include "isotp_rx.h"

static isotp_rx_t s_rx;

static isotp_rx_event_t feed(uint8_t dlc, const uint8_t *data)
{
    can_frame_t frame = {.id = 0x7E8, .dlc = dlc};
    memcpy(frame.data, data, 8);
    return isotp_rx_feed(&s_rx, &frame);
}

#define FEED(...) feed(8, (const uint8_t[8]) {__VA_ARGS__})

static void test_single_frame(void)
{
    isotp_rx_reset(&s_rx);
    CHECK(FEED(0x04, 0x41, 0x0C, 0x1A, 0xF8, 0xAA, 0xAA, 0xAA) == ISOTP_RX_COMPLETE);
    CHECK(s_rx.length == 4);
    CHECK(memcmp(s_rx.payload, "\x41\x0C\x1A\xF8", 4) == 0);

    CHECK(FEED(0x00) == ISOTP_RX_ERROR_FORMAT);
    CHECK(FEED(0x08) == ISOTP_RX_ERROR_FORMAT);
    CHECK(feed(3, (const uint8_t[8]) {0x04, 0x41, 0x0C}) == ISOTP_RX_ERROR_FORMAT); /* cut off */
    CHECK(feed(5, (const uint8_t[8]) {0x04, 0x41, 0x0C, 1, 2}) == ISOTP_RX_COMPLETE); /* no padding */
    CHECK(feed(0, (const uint8_t[8]) {0x04}) == ISOTP_RX_IGNORED);
}

static void test_long_answer(void)
{
    isotp_rx_reset(&s_rx);
    CHECK(FEED(0x10, 0x14, 0x49, 0x02, 0x01, 'T', 'E', 'S') == ISOTP_RX_SEND_FLOW_CONTROL);
    CHECK(FEED(0x21, 'T', 'V', 'I', 'N', '0', '0', '0') == ISOTP_RX_IN_PROGRESS);
    CHECK(FEED(0x22, '0', '0', '0', '0', '0', '0', '0') == ISOTP_RX_COMPLETE);
    CHECK(s_rx.length == 20);
    CHECK(memcmp(&s_rx.payload[3], "TESTVIN0000000000", 17) == 0);
    CHECK(FEED(0x23, 0) == ISOTP_RX_IGNORED); /* nothing is expected any more */
}

static void test_longest_answer(void)
{
    uint16_t received = 6;
    uint8_t sequence = 1;
    isotp_rx_event_t event;

    isotp_rx_reset(&s_rx);
    CHECK(FEED(0x11, 0x00, 1, 1, 1, 1, 1, 1) == ISOTP_RX_SEND_FLOW_CONTROL); /* 256 bytes */
    do { /* the sequence number wraps from 15 to 0 */
        event = FEED((uint8_t)(0x20 | sequence), 2, 2, 2, 2, 2, 2, 2);
        sequence = (sequence + 1) & 0x0F;
        received += 7;
    } while (event == ISOTP_RX_IN_PROGRESS);
    CHECK(event == ISOTP_RX_COMPLETE);
    CHECK(received >= 256 && s_rx.received == 256);

    CHECK(FEED(0x11, 0x01, 1, 1, 1, 1, 1, 1) == ISOTP_RX_ERROR_TOO_LONG); /* 257 bytes */
    CHECK(FEED(0x1F, 0xFF) == ISOTP_RX_ERROR_TOO_LONG);
    CHECK(FEED(0x10, 0x00, 0x00, 0x01, 0x00, 0x00) == ISOTP_RX_ERROR_TOO_LONG); /* 32-bit length */
    CHECK(FEED(0x10, 0x07) == ISOTP_RX_ERROR_FORMAT); /* should have been a single frame */
    CHECK(!s_rx.active);
}

static void test_sequence_errors(void)
{
    /* a part is missing */
    isotp_rx_reset(&s_rx);
    CHECK(FEED(0x10, 0x14) == ISOTP_RX_SEND_FLOW_CONTROL);
    CHECK(FEED(0x22) == ISOTP_RX_ERROR_SEQUENCE);
    CHECK(FEED(0x23) == ISOTP_RX_IGNORED); /* the rest of the broken answer */

    /* a part comes twice */
    CHECK(FEED(0x10, 0x14) == ISOTP_RX_SEND_FLOW_CONTROL);
    CHECK(FEED(0x21) == ISOTP_RX_IN_PROGRESS);
    CHECK(FEED(0x21) == ISOTP_RX_ERROR_SEQUENCE);

    /* a new answer replaces an unfinished one */
    CHECK(FEED(0x10, 0x14) == ISOTP_RX_SEND_FLOW_CONTROL);
    CHECK(FEED(0x02, 0x41, 0x00) == ISOTP_RX_COMPLETE);
    CHECK(s_rx.length == 2 && !s_rx.active);

    /* the last part is cut off */
    CHECK(FEED(0x10, 0x08) == ISOTP_RX_SEND_FLOW_CONTROL);
    CHECK(feed(2, (const uint8_t[8]) {0x21, 1}) == ISOTP_RX_ERROR_FORMAT);

    CHECK(FEED(0x30, 0, 0) == ISOTP_RX_IGNORED);
    CHECK(FEED(0x40) == ISOTP_RX_IGNORED);
}

int main(void)
{
    test_single_frame();
    test_long_answer();
    test_longest_answer();
    test_sequence_errors();
    return finish();
}
