# Tests of the hardware independent parts, run on the PC. See run.ps1.
cmake_minimum_required(VERSION 3.22)
project(golf_logger_host_test C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(MSVC)
    # C4996: the C library functions used here are bounded, no "_s" variants needed.
    add_compile_options(/W4 /WX /utf-8 /wd4996)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

set(FIRMWARE ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(OBD_CORE ${FIRMWARE}/components/obd_core)
set(LOGGER_CORE ${FIRMWARE}/logger/components/logger_core)
set(ECU_SIM ${FIRMWARE}/simulator/components/ecu_sim)

add_library(firmware_logic STATIC
    ${OBD_CORE}/tx_allow_list.c
    ${OBD_CORE}/isotp_rx.c
    ${OBD_CORE}/obd_request.c
    ${OBD_CORE}/obd_decode.c
    ${LOGGER_CORE}/logger.c
    ${LOGGER_CORE}/obd_client.c
    ${ECU_SIM}/ecu_sim.c
    ${FIRMWARE}/components/console_io/line_input.c
)
target_include_directories(firmware_logic PUBLIC
    ${OBD_CORE}/include
    ${LOGGER_CORE}/include
    ${ECU_SIM}/include
    ${FIRMWARE}/components/console_io/include
)

enable_testing()

foreach(name allow_list isotp decode line_input)
    add_executable(test_${name} test_${name}.c)
    target_link_libraries(test_${name} PRIVATE firmware_logic)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()

add_executable(test_logger test_logger.c fake_bus.c)
target_link_libraries(test_logger PRIVATE firmware_logic)
add_test(NAME logger_with_simulator COMMAND test_logger)

# Shows a typical session on the PC, without any hardware.
add_executable(demo demo.c fake_bus.c)
target_link_libraries(demo PRIVATE firmware_logic)

add_test(NAME only_can_gate_transmits
    COMMAND ${CMAKE_COMMAND} -DFIRMWARE=${FIRMWARE} -P ${CMAKE_CURRENT_SOURCE_DIR}/check_sources.cmake)
