#include "console_io.h"

#include <stdbool.h>
#include <stdio.h>

#include "driver/uart.h"
#include "driver/uart_vfs.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_err.h"

#include "line_input.h"

/* printf() already goes to both sockets (console and secondary console in
 * sdkconfig.defaults). ESP-IDF reads from the first one only, so the input of
 * both is collected here. */

#define CONSOLE_UART UART_NUM_0
#define BUFFER_SIZE  256

static line_input_t s_line;
static bool s_previous_was_cr;

void console_io_init(void)
{
    usb_serial_jtag_driver_config_t usb_config = {
        .tx_buffer_size = 1024,
        .rx_buffer_size = BUFFER_SIZE,
    };

    ESP_ERROR_CHECK(uart_driver_install(CONSOLE_UART, BUFFER_SIZE, 0, 0, NULL, 0));
    uart_vfs_dev_use_driver(CONSOLE_UART);
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb_config));
    usb_serial_jtag_vfs_use_driver();
}

/* Reads one character from either socket. Enter always arrives as '\n', no
 * matter whether the terminal sends CR, LF or both. */
static bool read_char(char *c)
{
    while (uart_read_bytes(CONSOLE_UART, c, 1, 0) == 1 || usb_serial_jtag_read_bytes(c, 1, 0) == 1) {
        const bool second_half_of_crlf = (*c == '\n' && s_previous_was_cr);
        s_previous_was_cr = (*c == '\r');
        if (second_half_of_crlf) {
            continue;
        }
        if (*c == '\r') {
            *c = '\n';
        }
        return true;
    }
    return false;
}

const char *console_io_poll_line(void)
{
    char c;

    while (read_char(&c)) {
        switch (line_input_feed(&s_line, c)) {
        case LINE_INPUT_ADDED:
            putchar(c);
            break;
        case LINE_INPUT_REMOVED:
            fputs("\b \b", stdout);
            break;
        case LINE_INPUT_COMPLETE:
            putchar('\n');
            fflush(stdout);
            s_line.length = 0;
            return s_line.text;
        case LINE_INPUT_NOTHING:
            break;
        }
        fflush(stdout);
    }
    return NULL;
}

void console_io_print(const char *line)
{
    puts(line);
    fflush(stdout);
}
