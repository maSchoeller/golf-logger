# Pure C without ESP-IDF headers, so the whole console is tested on the PC.
idf_component_register(
    SRCS "logger.c" "obd_client.c"
    INCLUDE_DIRS "include"
    REQUIRES obd_core
)
