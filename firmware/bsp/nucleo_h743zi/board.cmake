# NUCLEO-H743ZI / NUCLEO-H743ZI2: STM32H743ZIT6, Cortex-M7 with double-precision FPU

set(BOARD_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(BOARD_VENDOR_DIR "${CMAKE_SOURCE_DIR}/third_party")
set(BOARD_HAL_DIR "${BOARD_VENDOR_DIR}/stm32h7xx_hal_driver/Src")
set(BOARD_DEVICE_DIR "${BOARD_VENDOR_DIR}/cmsis_device_h7/Source/Templates")

set(BOARD_CPU_FLAGS -mcpu=cortex-m7 -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb)

set(BOARD_DEFINITIONS
    STM32H743xx
    USE_HAL_DRIVER
    # The vendor startup code selects the regulator from this before any clock is touched
    USE_PWR_LDO_SUPPLY
    # Makes SystemInit write the vector table address instead of relying on the reset value
    USER_VECT_TAB_ADDRESS
)

set(BOARD_LINKER_SCRIPT "${BOARD_DIR}/stm32h743zi_flash.ld")

set(BOARD_SOURCES
    "${BOARD_DIR}/system.c"
    "${BOARD_DIR}/timebase.c"
    "${BOARD_DIR}/faults.c"
    "${BOARD_DIR}/syscalls.c"
    "${BOARD_DIR}/led.c"
    "${BOARD_DIR}/uart.c"
)

set(BOARD_VENDOR_SOURCES
    "${BOARD_DEVICE_DIR}/gcc/startup_stm32h743xx.s"
    "${BOARD_DEVICE_DIR}/system_stm32h7xx.c"
    "${BOARD_HAL_DIR}/stm32h7xx_hal.c"
    "${BOARD_HAL_DIR}/stm32h7xx_hal_cortex.c"
    "${BOARD_HAL_DIR}/stm32h7xx_hal_gpio.c"
    "${BOARD_HAL_DIR}/stm32h7xx_hal_pwr.c"
    "${BOARD_HAL_DIR}/stm32h7xx_hal_pwr_ex.c"
    "${BOARD_HAL_DIR}/stm32h7xx_hal_rcc.c"
    "${BOARD_HAL_DIR}/stm32h7xx_hal_rcc_ex.c"
)
