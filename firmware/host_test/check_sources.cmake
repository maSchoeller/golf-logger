# Read-only rule, checked in the source text: in everything that is built into
# the logger only can_gate.c may touch the CAN driver, and it sends in one place.

file(GLOB_RECURSE files
    ${FIRMWARE}/logger/*.c ${FIRMWARE}/logger/*.h ${FIRMWARE}/logger/*.cpp ${FIRMWARE}/logger/*.S
    ${FIRMWARE}/logger/*CMakeLists.txt ${FIRMWARE}/logger/*.cmake ${FIRMWARE}/logger/*.yml
    ${FIRMWARE}/components/*.c ${FIRMWARE}/components/*.h ${FIRMWARE}/components/*.cpp ${FIRMWARE}/components/*.S
    ${FIRMWARE}/components/*CMakeLists.txt ${FIRMWARE}/components/*.cmake ${FIRMWARE}/components/*.yml)
list(FILTER files EXCLUDE REGEX "/(build|managed_components)/")

set(errors 0)
set(checked 0)
set(transmit_calls 0)

macro(complain text)
    message("FEHLER: ${text}")
    math(EXPR errors "${errors} + 1")
endmacro()

foreach(file IN LISTS files)
    math(EXPR checked "${checked} + 1")
    file(READ ${file} text)
    file(RELATIVE_PATH name ${FIRMWARE} ${file})

    if(name STREQUAL "logger/components/can_gate/can_gate.c")
        string(REGEX MATCHALL "twai_node_transmit" calls "${text}")
        list(LENGTH calls transmit_calls)
        if(text MATCHES "simulator|sim_can|ecu_sim")
            complain("${name} verwendet Teile des Simulators")
        endif()
    elseif(name STREQUAL "logger/components/can_gate/CMakeLists.txt")
        # may require the driver
    elseif(text MATCHES "twai|TWAI")
        complain("${name} greift auf den CAN-Treiber zu, erlaubt ist das nur in can_gate.c")
    elseif(text MATCHES "simulator|sim_can|ecu_sim")
        complain("${name} verwendet Teile des Simulators")
    endif()
endforeach()

if(NOT transmit_calls EQUAL 1)
    complain("can_gate.c ruft twai_node_transmit ${transmit_calls}-mal auf, erwartet ist genau 1")
endif()
if(checked LESS 15)
    complain("nur ${checked} Dateien gefunden, der Suchpfad stimmt nicht")
endif()
if(errors GREATER 0)
    message(FATAL_ERROR "${errors} Verstoß/Verstöße gegen die Nur-Lesen-Regel")
endif()
message("${checked} Dateien geprüft, gesendet wird nur in can_gate.c")
