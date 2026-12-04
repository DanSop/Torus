/// @file
/// @brief Configuration the vendor HAL reads: which modules are built and the board's clock values
///
/// The HAL includes this file by name. Enabling a module here also needs its source file in board.cmake

#ifndef STM32H7XX_HAL_CONF_H_
#define STM32H7XX_HAL_CONF_H_

#define HAL_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED

#define HSE_VALUE            8000000UL ///< 8 MHz clock from the ST-LINK, fed into the HSE input
#define HSE_STARTUP_TIMEOUT  100UL     ///< Milliseconds
#define CSI_VALUE            4000000UL
#define HSI_VALUE            64000000UL
#define LSE_VALUE            32768UL
#define LSE_STARTUP_TIMEOUT  5000UL ///< Milliseconds
#define LSI_VALUE            32000UL
#define EXTERNAL_CLOCK_VALUE 12288000UL ///< I2S_CKIN, not connected on this board

#define VDD_VALUE            3300UL ///< Millivolts
#define TICK_INT_PRIORITY    15UL   ///< Least urgent: the HAL tick only counts milliseconds
#define USE_RTOS             0
#define USE_SD_TRANSCEIVER   0U
#define USE_SPI_CRC          0U
#define USE_FLASH_ECC        0U
#define USE_SDIO_TRANSCEIVER 0U

// Headers of the modules enabled above
#include "stm32h7xx_hal_rcc.h"
#include "stm32h7xx_hal_gpio.h"
#include "stm32h7xx_hal_cortex.h"
#include "stm32h7xx_hal_flash.h"
#include "stm32h7xx_hal_pwr.h"

/// The HAL's parameter checks are compiled out
#define assert_param(expr)

#endif // STM32H7XX_HAL_CONF_H_
