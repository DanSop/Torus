/// @file
/// @brief STM32H7 HAL module selection and board oscillator frequencies
///
/// Enabled modules require matching sources in Bsp_Board.mk (except FLASH, included header-only for wait-state macros).

#ifndef STM32H7XX_HAL_CONF_H_
#define STM32H7XX_HAL_CONF_H_

#define HAL_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED

#define HSE_VALUE            8000000UL ///< ST-LINK MCO bypass clock
#define HSE_STARTUP_TIMEOUT  100UL     ///< ms
#define CSI_VALUE            4000000UL
#define HSI_VALUE            64000000UL
#define LSE_VALUE            32768UL
#define LSE_STARTUP_TIMEOUT  5000UL ///< ms
#define LSI_VALUE            32000UL
#define EXTERNAL_CLOCK_VALUE 12288000UL ///< Unconnected I2S_CKIN default

#define VDD_VALUE            3300UL ///< mV
#define TICK_INT_PRIORITY    15UL   ///< Lowest NVIC priority for TIM6 HAL tick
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

/// HAL parameter assertions disabled
#define assert_param(expr)

#endif // STM32H7XX_HAL_CONF_H_
