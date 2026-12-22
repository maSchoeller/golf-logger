#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** How to turn the raw bytes of one mode 01 PID into a value. */
typedef struct {
    uint8_t pid;
    uint8_t length;        /**< number of data bytes */
    uint8_t decimals;      /**< decimals worth showing, 0 to 3 */
    const char *name;      /**< German, shown to the owner */
    const char *unit;
} obd_pid_info_t;

/** All PIDs this firmware can convert. */
extern const obd_pid_info_t OBD_PIDS[];
extern const size_t OBD_PID_COUNT;

/** @return NULL if the PID has no conversion here */
const obd_pid_info_t *obd_pid_info(uint8_t pid);

/**
 * Converts the data bytes (without 41 and PID) into thousandths of the unit,
 * for example 13.8 V becomes 13800. Whole numbers avoid rounding surprises.
 */
bool obd_decode_pid(uint8_t pid, const uint8_t *data, size_t length, int32_t *milli);

/** Writes a value from obd_decode_pid() with a German decimal comma. */
void obd_format_milli(int32_t milli, uint8_t decimals, char *text, size_t size);

/**
 * Checks one bit of a support bitmap.
 * @param base  PID that was asked for: 00, 20, 40, ...
 * @param pid   base + 1 to base + 32
 */
bool obd_bitmap_has(uint8_t base, const uint8_t bitmap[4], uint8_t pid);

/** Turns two raw bytes into a fault code such as "P0420". Needs 6 bytes. */
void obd_format_dtc(const uint8_t raw[2], char text[6]);

/** German explanation of a negative response code. */
const char *obd_nrc_text(uint8_t nrc);
