# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2 CACHE STRING "Board type")
set(PICO_TINYUSB_PATH ${CMAKE_CURRENT_LIST_DIR}/lib/tinyusb)

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(pico-i2s-usb VERSION 0.2.1 LANGUAGES C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

add_executable(pico-i2s-usb 
    src/main.c
    src/analog_power.c
    src/codec_drivers/pin_controlled.c
    src/i2s_audio.c
    src/dma_audio.c
    src/usb_audio.c
    src/usb_descriptors.c
)

pico_set_program_name(pico-i2s-usb "pico-i2s-usb")
pico_set_program_version(pico-i2s-usb "${PROJECT_VERSION}")

# Generate PIO headers.
# Note: i2s_rx_controller.pio is retained on disk as an educational artifact
# and is not built; the firmware uses target mode.
pico_generate_pio_header(pico-i2s-usb ${CMAKE_CURRENT_LIST_DIR}/src/i2s_rx_target.pio)

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(pico-i2s-usb 1)
pico_enable_stdio_usb(pico-i2s-usb 0)

# Add the standard library and hardware libraries to the build
target_link_libraries(pico-i2s-usb
        pico_stdlib
        hardware_pio
        hardware_dma
        hardware_i2c
        hardware_clocks
        tinyusb_device
        tinyusb_board
)

# Add the standard include files to the build
target_include_directories(pico-i2s-usb PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/src
)

set(AUDIO_CONFIG_DEFINES "" CACHE STRING
    "Overrides of src/audio_config.h defaults (NAME=VALUE;...)")
target_compile_definitions(pico-i2s-usb PRIVATE ${AUDIO_CONFIG_DEFINES})

set(CODEC_CUSTOM_SOURCE "" CACHE FILEPATH "With CODEC_CUSTOM: your C file that implements src/codec_hal.h")
if(CODEC_CUSTOM_SOURCE)
    if(NOT IS_ABSOLUTE "${CODEC_CUSTOM_SOURCE}" OR NOT EXISTS "${CODEC_CUSTOM_SOURCE}"
       OR IS_DIRECTORY "${CODEC_CUSTOM_SOURCE}")
        message(FATAL_ERROR "CODEC_CUSTOM_SOURCE: no file at ${CODEC_CUSTOM_SOURCE} (give its full path)")
    endif()
    target_sources(pico-i2s-usb PRIVATE "${CODEC_CUSTOM_SOURCE}")
    target_compile_definitions(pico-i2s-usb PRIVATE CODEC_CUSTOM_SOURCE_SET=1)
    # Require the full interface even when the firmware calls only init and task.
    target_link_options(pico-i2s-usb PRIVATE
        "LINKER:--require-defined=codec_hal_set_gain"
        "LINKER:--require-defined=codec_hal_set_mute"
        "LINKER:--require-defined=codec_hal_sleep"
        "LINKER:--require-defined=codec_hal_wake")
endif()

pico_add_extra_outputs(pico-i2s-usb)

