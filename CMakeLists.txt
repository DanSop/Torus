cmake_minimum_required(VERSION 3.22)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" TORUS_VERSION LIMIT_COUNT 1)
project(torus VERSION "${TORUS_VERSION}" LANGUAGES C ASM)

if(NOT CMAKE_BUILD_TYPE MATCHES "^(Debug|Release)$")
    message(FATAL_ERROR "CMAKE_BUILD_TYPE must be Debug or Release; use the presets or the build scripts")
endif()

set(TORUS_BOARD "nucleo_h743zi" CACHE STRING "Board folder under bsp/")
string(TOLOWER "${CMAKE_BUILD_TYPE}" TORUS_BUILD_TYPE)
set(TORUS_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(TORUS_OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/out/${TORUS_BUILD_TYPE}")

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Sets BOARD_CPU_FLAGS, BOARD_DEFINITIONS, BOARD_SOURCES, BOARD_VENDOR_SOURCES and BOARD_LINKER_SCRIPT
include(firmware/bsp/${TORUS_BOARD}/board.cmake)

add_compile_options(
    ${BOARD_CPU_FLAGS}
    -ffunction-sections
    -fdata-sections
    -fno-common
    # Keeps absolute build paths out of __FILE__, so assert messages are short and builds are comparable
    -fmacro-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}/=
)
add_link_options(${BOARD_CPU_FLAGS})

add_compile_definitions(
    TORUS_BOARD_NAME="${TORUS_BOARD}"
    TORUS_BUILD_TYPE="${TORUS_BUILD_TYPE}"
    $<$<CONFIG:Release>:FAULT_RESET_ENABLE=1>
)

include(cmake/third_party.cmake)

# Project code is built with these; vendor code is not
add_library(torus_warnings INTERFACE)
target_compile_options(torus_warnings INTERFACE
    -Wall
    -Wextra
    -Wno-unused-parameter
    -Werror
    -Wundef
    -Wshadow
    -Wconversion
    -Wcast-qual
    -Wswitch-default
    -Wformat=2
    -Wdouble-promotion
    -Wstrict-prototypes
    -Wmissing-prototypes
)

# Each layer is its own target, so a layer can only include the headers it is allowed to depend on

add_library(torus_util OBJECT
    firmware/util/ringbuf.c
)
target_include_directories(torus_util PUBLIC firmware/util)
target_link_libraries(torus_util PRIVATE torus_warnings)

add_library(torus_bsp OBJECT ${BOARD_SOURCES})
target_include_directories(torus_bsp PUBLIC firmware/bsp/include)
target_include_directories(torus_bsp PRIVATE firmware/bsp/${TORUS_BOARD} firmware/config)
target_link_libraries(torus_bsp PRIVATE torus_warnings torus_util stm32_vendor)

add_library(torus_osal OBJECT
    firmware/osal/freertos/os.c
)
target_include_directories(torus_osal PUBLIC firmware/osal firmware/osal/freertos)
target_link_libraries(torus_osal PUBLIC freertos_kernel)
target_link_libraries(torus_osal PRIVATE torus_warnings)

add_library(torus_services OBJECT
    firmware/services/cli/cli.c
    firmware/services/cli/line_editor.c
    firmware/services/log/log.c
    firmware/services/version/version.c
)
target_include_directories(torus_services PUBLIC firmware/services/cli firmware/services/log firmware/services/version)
target_include_directories(torus_services PRIVATE firmware/config "${TORUS_GENERATED_DIR}")
target_link_libraries(torus_services PRIVATE torus_warnings torus_osal)

add_executable(torus
    firmware/app/main.c
    firmware/app/startup.c
    firmware/app/task_table.c
    firmware/app/console.c
    firmware/app/commands.c
    firmware/app/heartbeat.c
)
set_target_properties(torus PROPERTIES SUFFIX ".elf")
target_include_directories(torus PRIVATE firmware/app firmware/config)
target_link_libraries(torus PRIVATE
    torus_warnings
    torus_services
    torus_osal
    torus_bsp
    torus_util
)
# Vendor objects are linked in without their include paths, so application code cannot reach vendor headers
target_sources(torus PRIVATE $<TARGET_OBJECTS:stm32_vendor> $<TARGET_OBJECTS:freertos_kernel>)
target_link_options(torus PRIVATE
    -T${BOARD_LINKER_SCRIPT}
    --specs=nano.specs
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/torus.map,--cref
    -Wl,--print-memory-usage
)
set_property(TARGET torus APPEND PROPERTY LINK_DEPENDS "${BOARD_LINKER_SCRIPT}")

# Runs on every build so the version follows the git state; the header is rewritten only when it changes
add_custom_target(torus_version
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
        -DOUTPUT_DIR=${TORUS_GENERATED_DIR}
        -DBOARD=${TORUS_BOARD}
        -DBUILD_TYPE=${TORUS_BUILD_TYPE}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.cmake
    BYPRODUCTS "${TORUS_GENERATED_DIR}/version_info.h"
    COMMENT "Reading the version from VERSION and git"
    VERBATIM
)
add_dependencies(torus_services torus_version)

add_custom_command(TARGET torus POST_BUILD
    COMMAND ${CMAKE_COMMAND}
        -DELF=$<TARGET_FILE:torus>
        -DMAP=${CMAKE_CURRENT_BINARY_DIR}/torus.map
        -DOBJCOPY=${CMAKE_OBJCOPY}
        -DGENERATED_DIR=${TORUS_GENERATED_DIR}
        -DOUT_DIR=${TORUS_OUT_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/package.cmake
    VERBATIM
)

add_custom_target(flash
    COMMAND ${CMAKE_COMMAND}
        -DGENERATED_DIR=${TORUS_GENERATED_DIR}
        -DOUT_DIR=${TORUS_OUT_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/flash.cmake
    DEPENDS torus
    USES_TERMINAL
    VERBATIM
)
