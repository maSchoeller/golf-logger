idf_component_register(
    SRCS "main.c"
    PRIV_REQUIRES can_gate console_io logger_core
                  esp_driver_tsens esp_system esp_timer
)
