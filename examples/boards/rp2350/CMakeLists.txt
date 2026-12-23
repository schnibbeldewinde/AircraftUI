# cmake -B build -DPICO_BOARD=pico2 -DPICO_SDK_PATH=... ; cmake --build build
cmake_minimum_required(VERSION 3.20)
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)
project(rmui_demo C CXX ASM)
set(CMAKE_CXX_STANDARD 20)   # the example uses designated initialisers; the library itself needs C++17
pico_sdk_init()
add_subdirectory(../../../rmui rmui)
add_executable(rmui_demo main.cpp)
target_link_libraries(rmui_demo rmui pico_stdlib pico_multicore hardware_spi hardware_i2c hardware_dma)
pico_enable_stdio_usb(rmui_demo 1)
pico_add_extra_outputs(rmui_demo)
