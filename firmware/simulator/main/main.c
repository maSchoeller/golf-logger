/* Desk simulator: a second ESP32-S3 that answers like an engine control unit.
 * Never connect this board to the car. */

#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "console_io.h"
#include "ecu_sim.h"
#include "sim_can_transmit.h"

static ecu_sim_t s_sim;
static uint32_t s_questions;

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void print_status(void)
{
    printf("Motor: %s, Antworten: %s, Nachrichten vom Logger: %lu\n",
           s_sim.engine_running ? "an" : "aus", s_sim.muted ? "aus (stumm)" : "an",
           (unsigned long)s_questions);
}

static void handle_line(const char *line)
{
    if (strcmp(line, "motor an") == 0) {
        ecu_sim_set_engine(&s_sim, true, now_ms());
    } else if (strcmp(line, "motor aus") == 0) {
        ecu_sim_set_engine(&s_sim, false, now_ms());
    } else if (strcmp(line, "stumm an") == 0) {
        s_sim.muted = true;
    } else if (strcmp(line, "stumm aus") == 0) {
        s_sim.muted = false;
    } else if (line[0] != '\0') {
        puts("Befehle: motor an | motor aus | stumm an | stumm aus");
    }
    print_status();
}

static void start_can(void)
{
    if (!sim_can_start()) {
        puts("FEHLER: Der CAN-Treiber startet nicht. Neustart.");
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    }
}

void app_main(void)
{
    console_io_init();
    start_can();
    ecu_sim_init(&s_sim, sim_can_transmit, now_ms());
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));

    puts("Simulator: spielt das Motorsteuergerät mit erfundenen Werten. NICHT ans Auto anschließen.");
    puts("Befehle: motor an | motor aus | stumm an | stumm aus");
    print_status();

    for (;;) {
        can_frame_t frame;
        const char *line = console_io_poll_line();

        if (line != NULL) {
            handle_line(line);
        }
        if (sim_can_receive(&frame, 10)) {
            s_questions++;
            ecu_sim_handle_frame(&s_sim, &frame, now_ms());
        }
        ecu_sim_tick(&s_sim, now_ms());
        if (sim_can_is_bus_off()) {
            puts("CAN-Fehler, der Treiber startet neu. Kabel prüfen.");
            vTaskDelay(pdMS_TO_TICKS(200));
            start_can();
        }
        esp_task_wdt_reset();
    }
}
