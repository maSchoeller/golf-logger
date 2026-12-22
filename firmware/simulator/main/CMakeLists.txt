idf_component_register(
    SRCS "main.c" "sim_can_transmit.c"
    PRIV_REQUIRES console_io ecu_sim obd_core
                  esp_driver_twai esp_driver_gpio esp_system esp_timer
)
