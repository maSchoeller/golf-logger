# Pure C without ESP-IDF headers. Also used by the tests on the PC.
idf_component_register(
    SRCS "ecu_sim.c"
    INCLUDE_DIRS "include"
    REQUIRES obd_core
)
