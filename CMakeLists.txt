cmake_minimum_required(VERSION 3.13)

# Pull in SDK (must be before project)
include(pico_sdk_import.cmake)

project(pico_gpio_terminal C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize the Pico SDK
pico_sdk_init()

add_executable(pico_gpio_terminal
    main.c
)

# Pull in common dependencies
target_link_libraries(pico_gpio_terminal
    pico_stdlib
)

# Enable USB output, disable UART output
pico_enable_stdio_usb(pico_gpio_terminal 1)
pico_enable_stdio_uart(pico_gpio_terminal 0)

# Create map/bin/hex/uf2 files
pico_add_extra_outputs(pico_gpio_terminal)
