cmake_minimum_required(VERSION 3.22)

# Add Library sources and include directories
add_library(TinyUtils STATIC)

target_sources(TinyUtils PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/ota_update.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/cmd_parser.cpp
)

target_include_directories(TinyUtils PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

# Link STM32CubeMX generated library to TinyUtils
target_link_libraries(TinyUtils PRIVATE
    stm32cubemx
)
