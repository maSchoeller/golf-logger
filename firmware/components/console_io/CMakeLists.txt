# vfs must be named: with MINIMAL_BUILD nothing else brings it in, and without it
# ESP-IDF leaves out uart_vfs.c and usb_serial_jtag_vfs.c.
idf_component_register(
    SRCS "console_io.c" "line_input.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp_driver_uart esp_driver_usb_serial_jtag vfs
)
