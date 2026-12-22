/* Runs a typical session without hardware and shows what the console prints. */

#include <stdio.h>

#include "fake_bus.h"

int main(void)
{
    static const char *const commands[] = {
        "hoeren", "freigabe", "pids", "werte", "fehler", "did 7E0 F187", "live", "status", "stopp",
    };
    static logger_t logger;

    fake_bus_reset();
    g_bus.echo_output = true;
    logger_init(&logger, &g_fake_port);
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        printf("\n> %s\n", commands[i]);
        g_bus.engine_off_at_ms = g_bus.now_ms + 2000; /* only matters for "live" */
        ecu_sim_set_engine(&g_bus.ecu, true, g_bus.now_ms);
        logger_handle_line(&logger, commands[i]);
    }
    return 0;
}
