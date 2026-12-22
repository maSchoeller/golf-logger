#include "check.h"
#include "obd_decode.h"

static bool decodes_to(uint8_t pid, uint8_t a, uint8_t b, size_t length, const char *expected)
{
    const uint8_t data[2] = {a, b};
    const obd_pid_info_t *info = obd_pid_info(pid);
    int32_t milli;
    char text[24];

    if (info == NULL || !obd_decode_pid(pid, data, length, &milli)) {
        return false;
    }
    obd_format_milli(milli, info->decimals, text, sizeof(text));
    if (strcmp(text, expected) != 0) {
        printf("PID %02X: \"%s\" statt \"%s\"\n", pid, text, expected);
        return false;
    }
    return true;
}

static bool formats_to(int32_t milli, uint8_t decimals, const char *expected)
{
    char text[24];
    obd_format_milli(milli, decimals, text, sizeof(text));
    return strcmp(text, expected) == 0;
}

static bool dtc_is(uint8_t a, uint8_t b, const char *expected)
{
    const uint8_t raw[2] = {a, b};
    char text[6];
    obd_format_dtc(raw, text);
    return strcmp(text, expected) == 0;
}

int main(void)
{
    /* values, including both ends of the range */
    CHECK(decodes_to(0x0C, 0x1A, 0xF8, 2, "1726"));
    CHECK(decodes_to(0x0C, 0x00, 0x00, 2, "0"));
    CHECK(decodes_to(0x0C, 0xFF, 0xFF, 2, "16384")); /* 16383.75 */
    CHECK(decodes_to(0x0D, 0x32, 0, 1, "50"));
    CHECK(decodes_to(0x05, 0x00, 0, 1, "-40"));
    CHECK(decodes_to(0x05, 0x82, 0, 1, "90"));
    CHECK(decodes_to(0x05, 0xFF, 0, 1, "215"));
    CHECK(decodes_to(0x0F, 0x3A, 0, 1, "18"));
    CHECK(decodes_to(0x04, 0x00, 0, 1, "0,0"));
    CHECK(decodes_to(0x04, 0xFF, 0, 1, "100,0"));
    CHECK(decodes_to(0x2F, 0x80, 0, 1, "50,2"));
    CHECK(decodes_to(0x42, 0x37, 0x14, 2, "14,10"));
    CHECK(!decodes_to(0x0C, 0x1A, 0, 1, "")); /* a byte is missing */
    CHECK(!decodes_to(0x0D, 0x1A, 0, 2, ""));
    CHECK(obd_pid_info(0x99) == NULL);

    CHECK(formats_to(-500, 1, "-0,5"));
    CHECK(formats_to(-4, 2, "0,00"));
    CHECK(formats_to(5, 3, "0,005"));
    CHECK(formats_to(12345, 9, "12,345"));
    CHECK(formats_to(INT32_MIN + 1, 0, "-2147484"));

    /* support list: the example from the OBD standard, BE 1F A8 13 */
    {
        const uint8_t bitmap[4] = {0xBE, 0x1F, 0xA8, 0x13};
        static const uint8_t supported[] = {0x01, 0x03, 0x04, 0x05, 0x06, 0x07, 0x0C, 0x0D,
                                            0x0E, 0x0F, 0x10, 0x11, 0x13, 0x15, 0x1C, 0x1F, 0x20};
        size_t found = 0;
        for (int pid = 1; pid <= 0x20; pid++) {
            const bool is_supported = memchr(supported, pid, sizeof(supported)) != NULL;
            CHECK(obd_bitmap_has(0x00, bitmap, (uint8_t)pid) == is_supported);
            CHECK(obd_bitmap_has(0xA0, bitmap, (uint8_t)(0xA0 + pid)) == is_supported);
            found += is_supported;
        }
        CHECK(found == sizeof(supported));
        CHECK(!obd_bitmap_has(0x00, bitmap, 0x00));
        CHECK(!obd_bitmap_has(0x00, bitmap, 0x21));
        CHECK(!obd_bitmap_has(0x20, bitmap, 0x04));
    }

    /* fault codes */
    CHECK(dtc_is(0x04, 0x20, "P0420"));
    CHECK(dtc_is(0x12, 0x34, "P1234"));
    CHECK(dtc_is(0x41, 0x23, "C0123"));
    CHECK(dtc_is(0x9A, 0xBC, "B1ABC"));
    CHECK(dtc_is(0xC1, 0x00, "U0100"));
    CHECK(dtc_is(0xFF, 0xFF, "U3FFF"));

    CHECK(strlen(obd_nrc_text(0x78)) > 0 && strlen(obd_nrc_text(0xEE)) > 0);
    return finish();
}
