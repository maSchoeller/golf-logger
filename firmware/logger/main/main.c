/* Golf-Logger, step M1: read values over the serial console.
 *
 * This file only connects the parts:
 *   logger_core  what the commands do (tested on the PC)
 *   can_gate     the only way to the CAN bus, read-only
 *   console_io   text in and out over USB
 */

#include <stdio.h>

#include "driver/temperature_sensor.h"
#include "esp_err.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "can_gate.h"
#include "console_io.h"
#include "logger.h"

#define LOOP_PAUSE_MS  10
#define MAX_WAIT_MS    1000  /* well below the watchdog limit of 5 s */

static logger_t s_logger;
static temperature_sensor_handle_t s_temperature_sensor;

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

/* Long waits are cut into pieces so that the watchdog hears from us in between. */
static bool receive(can_frame_t *frame, uint32_t timeout_ms)
{
    for (;;) {
        const uint32_t part_ms = timeout_ms < MAX_WAIT_MS ? timeout_ms : MAX_WAIT_MS;
        esp_task_wdt_reset();
        if (can_gate_receive(frame, part_ms)) {
            return true;
        }
        timeout_ms -= part_ms;
        if (timeout_ms == 0) {
            return false;
        }
    }
}

static const char *reset_reason_text(void)
{
    switch (esp_reset_reason()) {
    case ESP_RST_POWERON:    return "Strom eingeschaltet oder RST-Taste";
    case ESP_RST_SW:         return "Neustart durch die Firmware";
    case ESP_RST_USB:        return "Reset über USB";
    case ESP_RST_PANIC:      return "Absturz der Firmware";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:        return "Watchdog, die Firmware hing fest";
    case ESP_RST_BROWNOUT:   return "Versorgungsspannung zu niedrig";
    default:                 return "sonstiger Grund";
    }
}

static void print_board_status(void)
{
    float celsius;

    printf("Letzter Start:  %s\n", reset_reason_text());
    if (s_temperature_sensor != NULL &&
        temperature_sensor_get_celsius(s_temperature_sensor, &celsius) == ESP_OK) {
        printf("Chiptemperatur: %.0f °C\n", (double)celsius);
    }
}

static void start_temperature_sensor(void)
{
    const temperature_sensor_config_t config = TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);

    if (temperature_sensor_install(&config, &s_temperature_sensor) != ESP_OK) {
        s_temperature_sensor = NULL; /* only informative, so go on without it */
    } else if (temperature_sensor_enable(s_temperature_sensor) != ESP_OK) {
        temperature_sensor_uninstall(s_temperature_sensor);
        s_temperature_sensor = NULL;
    }
}

static const logger_port_t s_port = {
    .set_mode = can_gate_set_mode,
    .send = can_gate_send,
    .receive = receive,
    .is_bus_off = can_gate_is_bus_off,
    .counters = can_gate_counters,
    .now_ms = now_ms,
    .poll_line = console_io_poll_line,
    .print = console_io_print,
    .print_board_status = print_board_status,
};

void app_main(void)
{
    console_io_init();
    start_temperature_sensor();
    ESP_ERROR_CHECK(can_gate_init() ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));

    logger_init(&s_logger, &s_port);
    for (;;) {
        const char *line = console_io_poll_line();
        if (line != NULL) {
            logger_handle_line(&s_logger, line);
        }
        logger_tick(&s_logger);
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(LOOP_PAUSE_MS));
    }
}
