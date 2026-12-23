# Plain CMake, Pico SDK (add_subdirectory) and ESP-IDF (as a component).
set(RMUI_SOURCES src/airliner.cpp src/canvas.cpp src/core.cpp src/display.cpp src/draw.cpp src/edit.cpp src/flight.cpp src/link.cpp src/norms.cpp src/pictures.cpp src/scales.cpp src/status.cpp)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${RMUI_SOURCES} INCLUDE_DIRS include REQUIRES esp_lcd esp_timer driver)
    target_compile_options(${COMPONENT_LIB} PUBLIC -ffp-contract=off)
    return()
endif()

cmake_minimum_required(VERSION 3.16)
project(rmui CXX)
add_library(rmui STATIC ${RMUI_SOURCES})
target_include_directories(rmui PUBLIC include)
target_compile_features(rmui PUBLIC cxx_std_17)
# Without fused multiply-add every platform computes the same pixels.
target_compile_options(rmui PUBLIC $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti -ffp-contract=off> PRIVATE -O2)
