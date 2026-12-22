# The only component of the logger that may use the CAN driver.
idf_component_register(
    SRCS "can_gate.c"
    INCLUDE_DIRS "include"
    REQUIRES obd_core
    PRIV_REQUIRES esp_driver_twai esp_driver_gpio
)
