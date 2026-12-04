# Board file for the NUCLEO-H743ZI and the NUCLEO-H743ZI2. The microcontroller is an STM32H743ZIT6 with a
# Cortex-M7 core and a double-precision FPU

BOARD_DIR  := firmware/bsp/nucleo_h743zi
HAL_DIR    := firmware/third_party/stm32h7xx_hal_driver
DEVICE_DIR := firmware/third_party/cmsis_device_h7

CPU_FLAGS := -mcpu=cortex-m7 -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb

KERNEL_PORT_DIR := $(KERNEL_DIR)/portable/GCC/ARM_CM7/r0p1

BOARD_INCLUDES := -I$(BOARD_DIR)/core -I$(BOARD_DIR)/drivers -I$(BOARD_DIR)/config

LINKER_SCRIPT := $(BOARD_DIR)/config/stm32h743zi_flash.ld

# USE_PWR_LDO_SUPPLY tells the vendor startup code which regulator to select before any clock is changed.
# USER_VECT_TAB_ADDRESS makes SystemInit write the vector table address so that it does not rely on the reset
# value
BOARD_DEFINES := \
    -DSTM32H743xx \
    -DUSE_HAL_DRIVER \
    -DUSE_PWR_LDO_SUPPLY \
    -DUSER_VECT_TAB_ADDRESS

BOARD_SOURCES := \
    $(BOARD_DIR)/core/Bsp_Mcu.c \
    $(BOARD_DIR)/core/Bsp_Interrupts.c \
    $(BOARD_DIR)/core/Bsp_HalTick.c \
    $(BOARD_DIR)/core/Bsp_Syscalls.c \
    $(BOARD_DIR)/drivers/Bsp_Led.c \
    $(BOARD_DIR)/drivers/Bsp_Uart.c

VENDOR_INCLUDES := \
    -isystem $(HAL_DIR)/Inc \
    -isystem $(DEVICE_DIR)/Include \
    -isystem firmware/third_party/cmsis_core/Include

VENDOR_SOURCES := \
    $(DEVICE_DIR)/Source/Templates/gcc/startup_stm32h743xx.s \
    $(DEVICE_DIR)/Source/Templates/system_stm32h7xx.c \
    $(HAL_DIR)/Src/stm32h7xx_hal.c \
    $(HAL_DIR)/Src/stm32h7xx_hal_cortex.c \
    $(HAL_DIR)/Src/stm32h7xx_hal_gpio.c \
    $(HAL_DIR)/Src/stm32h7xx_hal_pwr.c \
    $(HAL_DIR)/Src/stm32h7xx_hal_pwr_ex.c \
    $(HAL_DIR)/Src/stm32h7xx_hal_rcc.c \
    $(HAL_DIR)/Src/stm32h7xx_hal_rcc_ex.c
