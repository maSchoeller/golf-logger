#include "obd_decode.h"

#include <stdio.h>

const obd_pid_info_t OBD_PIDS[] = {
    {0x0C, 2, 0, "Drehzahl", "U/min"},
    {0x0D, 1, 0, "Geschwindigkeit", "km/h"},
    {0x05, 1, 0, "Kühlmitteltemperatur", "°C"},
    {0x0F, 1, 0, "Ansauglufttemperatur", "°C"},
    {0x04, 1, 1, "Motorlast", "%"},
    {0x42, 2, 2, "Spannung am Steuergerät", "V"},
    {0x2F, 1, 1, "Tankfüllstand", "%"},
};
const size_t OBD_PID_COUNT = sizeof(OBD_PIDS) / sizeof(OBD_PIDS[0]);

const obd_pid_info_t *obd_pid_info(uint8_t pid)
{
    for (size_t i = 0; i < OBD_PID_COUNT; i++) {
        if (OBD_PIDS[i].pid == pid) {
            return &OBD_PIDS[i];
        }
    }
    return NULL;
}

bool obd_decode_pid(uint8_t pid, const uint8_t *data, size_t length, int32_t *milli)
{
    const obd_pid_info_t *info = obd_pid_info(pid);

    if (info == NULL || length != info->length) {
        return false;
    }
    switch (pid) {
    case 0x04: /* A * 100 / 255 */
    case 0x2F:
        *milli = ((int32_t)data[0] * 100000 + 127) / 255;
        return true;
    case 0x05: /* A - 40 */
    case 0x0F:
        *milli = ((int32_t)data[0] - 40) * 1000;
        return true;
    case 0x0C: /* (256 A + B) / 4 */
        *milli = ((int32_t)data[0] * 256 + data[1]) * 250;
        return true;
    case 0x0D: /* A */
        *milli = (int32_t)data[0] * 1000;
        return true;
    case 0x42: /* (256 A + B) / 1000 */
        *milli = (int32_t)data[0] * 256 + data[1];
        return true;
    default:
        return false;
    }
}

void obd_format_milli(int32_t milli, uint8_t decimals, char *text, size_t size)
{
    long step = 1000; /* thousandths per last shown digit */
    long scale = 1;
    for (uint8_t i = 0; i < decimals && i < 3; i++) {
        step /= 10;
        scale *= 10;
    }
    const long magnitude = milli < 0 ? -(long)milli : (long)milli;
    const long rounded = magnitude / step + (magnitude % step >= step / 2 && step > 1 ? 1 : 0);
    const char *sign = (milli < 0 && rounded != 0) ? "-" : "";

    if (scale == 1) {
        snprintf(text, size, "%s%ld", sign, rounded);
    } else {
        snprintf(text, size, "%s%ld,%0*ld", sign, rounded / scale,
                 (int)(decimals < 3 ? decimals : 3), rounded % scale);
    }
}

bool obd_bitmap_has(uint8_t base, const uint8_t bitmap[4], uint8_t pid)
{
    const int offset = (int)pid - (int)base - 1; /* PID base + 1 is the highest bit */
    if (offset < 0 || offset > 31) {
        return false;
    }
    return (bitmap[offset / 8] & (0x80 >> (offset % 8))) != 0;
}

void obd_format_dtc(const uint8_t raw[2], char text[6])
{
    static const char system[4] = {'P', 'C', 'B', 'U'};
    static const char hex[] = "0123456789ABCDEF";

    text[0] = system[raw[0] >> 6];
    text[1] = hex[(raw[0] >> 4) & 0x03];
    text[2] = hex[raw[0] & 0x0F];
    text[3] = hex[raw[1] >> 4];
    text[4] = hex[raw[1] & 0x0F];
    text[5] = '\0';
}

const char *obd_nrc_text(uint8_t nrc)
{
    switch (nrc) {
    case 0x10: return "allgemeine Ablehnung";
    case 0x11: return "Dienst nicht unterstützt";
    case 0x12: return "Unterfunktion oder PID nicht unterstützt";
    case 0x13: return "falsche Länge oder falsches Format";
    case 0x21: return "Steuergerät ist beschäftigt";
    case 0x22: return "Bedingungen nicht erfüllt";
    case 0x31: return "Wert nicht vorhanden oder nicht unterstützt";
    case 0x33: return "Zugriff gesperrt";
    case 0x78: return "Antwort kommt später";
    case 0x7E: return "in dieser Sitzung nicht erlaubt (Unterfunktion)";
    case 0x7F: return "in dieser Sitzung nicht erlaubt";
    default:   return "unbekannter Grund";
    }
}
