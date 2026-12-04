# Vendor code from the git submodules, built without the project warnings and exposed as system headers

set(THIRD_PARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party")
set(FREERTOS_DIR "${THIRD_PARTY_DIR}/FreeRTOS-Kernel")
set(FREERTOS_PORT_DIR "${FREERTOS_DIR}/portable/GCC/ARM_CM7/r0p1")

if(NOT EXISTS "${FREERTOS_DIR}/tasks.c")
    message(FATAL_ERROR "third_party is empty; run: git submodule update --init")
endif()

add_library(freertos_kernel OBJECT
    "${FREERTOS_DIR}/tasks.c"
    "${FREERTOS_DIR}/queue.c"
    "${FREERTOS_DIR}/list.c"
    "${FREERTOS_PORT_DIR}/port.c"
)
target_include_directories(freertos_kernel SYSTEM PUBLIC
    "${FREERTOS_DIR}/include"
    "${FREERTOS_PORT_DIR}"
)
# FreeRTOSConfig.h
target_include_directories(freertos_kernel PUBLIC firmware/config)
target_compile_options(freertos_kernel PRIVATE -w)

add_library(stm32_vendor OBJECT ${BOARD_VENDOR_SOURCES})
target_include_directories(stm32_vendor SYSTEM PUBLIC
    "${THIRD_PARTY_DIR}/stm32h7xx_hal_driver/Inc"
    "${THIRD_PARTY_DIR}/cmsis_device_h7/Include"
    "${THIRD_PARTY_DIR}/cmsis_core/Include"
)
# stm32h7xx_hal_conf.h
target_include_directories(stm32_vendor PUBLIC "firmware/bsp/${TORUS_BOARD}")
target_compile_definitions(stm32_vendor PUBLIC ${BOARD_DEFINITIONS})
target_compile_options(stm32_vendor PRIVATE -w)
