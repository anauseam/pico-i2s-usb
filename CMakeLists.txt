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

set(AUDIO_CODEC pcm1808 CACHE STRING "Codec: a folder in src/codec_drivers, or the full path of one elsewhere")
get_filename_component(CODEC_DIR "${AUDIO_CODEC}" ABSOLUTE BASE_DIR ${CMAKE_CURRENT_LIST_DIR}/src/codec_drivers)
if(NOT EXISTS "${CODEC_DIR}/capabilities.h")
    message(FATAL_ERROR "AUDIO_CODEC: no capabilities.h in ${CODEC_DIR}")
endif()
message(STATUS "Codec (AUDIO_CODEC): ${CODEC_DIR}")
set(CODEC_DRIVER "${CODEC_DIR}/driver.c")
if(NOT EXISTS "${CODEC_DRIVER}")
    set(CODEC_DRIVER src/codec_drivers/pin_controlled.c)
endif()
message(STATUS "Codec driver: ${CODEC_DRIVER}")
# Rerun CMake when a file appears in the folder, so a driver.c added later is used.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CODEC_DIR}")

add_executable(pico-i2s-usb 
    src/main.c
    src/analog_power.c
    ${CODEC_DRIVER}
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
        ${CODEC_DIR}
)

set(AUDIO_CONFIG_DEFINES "" CACHE STRING
    "Overrides of src/audio_config.h defaults (NAME=VALUE;...)")
target_compile_definitions(pico-i2s-usb PRIVATE ${AUDIO_CONFIG_DEFINES})

# Every driver implements the full interface, also the functions the firmware doesn't call yet.
target_link_options(pico-i2s-usb PRIVATE
    "LINKER:--require-defined=codec_hal_set_gain"
    "LINKER:--require-defined=codec_hal_set_mute"
    "LINKER:--require-defined=codec_hal_sleep"
    "LINKER:--require-defined=codec_hal_wake")

pico_add_extra_outputs(pico-i2s-usb)

