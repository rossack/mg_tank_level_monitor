# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
cmake_minimum_required(VERSION 3.13)

# -------------------------------------------------
# Pico SDK setup
# -------------------------------------------------
set(PICO_BOARD pico_w)          # You are using Pico W
include(pico_sdk_import.cmake)

project(level_monitor C CXX ASM)
set(PROGRAM_NAME level_monitor)
set(PROGRAM_VERSION 1.0.1)
set(TARGET_NAME level_monitor)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

# -------------------------------------------------
# Generate packed_fs.c from web_root
# -------------------------------------------------

set(PACKED_FS ${CMAKE_CURRENT_SOURCE_DIR}/packed_fs.c)
set(WEBAPP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../Webapp)
set(WEB_ROOT  ${WEBAPP_DIR}/web_root)

add_custom_command(
    OUTPUT ${PACKED_FS}
    WORKING_DIRECTORY ${WEBAPP_DIR}
    COMMAND npm run build
    COMMAND node ${CMAKE_CURRENT_SOURCE_DIR}/pack.js web_root/*::gzip > ${PACKED_FS}
    DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/pack.js
        ${WEBAPP_DIR}/package.json

    COMMENT "Generating packed_fs.c"
)

add_custom_target(packed_fs DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/packed_fs.c)

# -------------------------------------------------
# Application target
# -------------------------------------------------
add_executable(${TARGET_NAME}
    main.c
    mongoose.c
    net.c
    flash_memory.c
    packed_fs.c
    settings.c
    datalogger.c
    button.c
    utils.c
)

add_dependencies(${TARGET_NAME} packed_fs)

# -------------------------------------------------
# Include paths
# -------------------------------------------------
target_include_directories(${TARGET_NAME} PRIVATE
    .
)


# -------------------------------------------------
# Build options
# -------------------------------------------------
target_compile_definitions(${TARGET_NAME} PRIVATE
    PROGRAM_VERSION=\"${PROGRAM_VERSION}\"
    MG_ENABLE_PACKED_FS=1
    MG_ARCH=MG_ARCH_CUSTOM
)

# -------------------------------------------------
# Pico libraries
#
# -------------------------------------------------
target_link_libraries(${TARGET_NAME} PRIVATE
    pico_stdlib
    pico_rand
    pico_cyw43_driver
    pico_cyw43_arch_none
    hardware_flash
    hardware_watchdog
    hardware_adc
)

# Prevent extreme optimization from breaking OTA
target_compile_options(${TARGET_NAME} PRIVATE -fno-tree-loop-distribute-patterns)


# -------------------------------------------------
# Enable USB for release build. Use UART for debugging (not both)
# -------------------------------------------------
pico_enable_stdio_usb(${TARGET_NAME} 0)
pico_enable_stdio_uart(${TARGET_NAME} 1)

# -------------------------------------------------
# Create UF2, ELF, MAP, etc.
# Use: arm-none-eabi-size build/level_monitor.elf
# -------------------------------------------------
pico_add_extra_outputs(${TARGET_NAME})

# Embed metadata
pico_set_program_name(${TARGET_NAME} "${PROGRAM_NAME}")
pico_set_program_version(${TARGET_NAME} "${PROGRAM_VERSION}")
pico_set_program_description(${TARGET_NAME}  "Publish ADC readings over MQTT")
#pico_set_program_url(${TARGET_NAME}  "https://github.com/rossack/tank_level_monitor")
