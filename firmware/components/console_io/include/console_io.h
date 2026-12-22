#pragma once

/**
 * Text console on both USB sockets of the board at the same time:
 * "UART" (via the USB serial chip, 115200 baud) and "USB" (built into the ESP32-S3).
 */
void console_io_init(void);

/**
 * Collects typed characters without waiting.
 * @return the finished line after Enter, otherwise NULL. Valid until the next call.
 */
const char *console_io_poll_line(void);

/** Prints one line and adds the line break. */
void console_io_print(const char *line);
