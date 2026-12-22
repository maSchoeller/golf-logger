# Pure C without ESP-IDF headers, so the same files are tested on the PC.
idf_component_register(
    SRCS "tx_allow_list.c" "isotp_rx.c" "obd_request.c" "obd_decode.c"
    INCLUDE_DIRS "include"
)
