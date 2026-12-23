# cmake -B build ; cmake --build build        (PICO_SDK_PATH has to point to the Pico SDK 2.x)
cmake_minimum_required(VERSION 3.20)

# Without a board the SDK builds for the old RP2040. "pico2" fits every board with an RP2350A.
if(NOT DEFINED PICO_BOARD AND NOT DEFINED ENV{PICO_BOARD})
    set(PICO_BOARD pico2)
endif()
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)   # has to come before project()
project(rmui_demo C CXX ASM)
set(CMAKE_CXX_STANDARD 20)   # the example uses designated initialisers; the library itself needs C++17

pico_sdk_init()

add_subdirectory(../../../rmui rmui)
add_executable(rmui_demo main.cpp)
target_link_libraries(rmui_demo rmui pico_stdlib pico_multicore hardware_spi hardware_i2c hardware_dma hardware_clocks)
pico_enable_stdio_usb(rmui_demo 1)    # serial port over the USB socket
pico_enable_stdio_uart(rmui_demo 0)   # GPIO 0 and 1 stay free
pico_add_extra_outputs(rmui_demo)     # writes rmui_demo.uf2
