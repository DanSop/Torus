/// @file
/// @brief Configures the vendor HAL: the modules that are built and the clock values of the board
///
/// The HAL includes this file by name. When a module is enabled here, its source file must also be added to
/// Bsp_Board.mk. The flash module is the exception. It is enabled only for its header, which the clock setup of
/// the HAL needs to set the flash wait states

#ifndef STM32H7XX_HAL_CONF_H_
#define STM32H7XX_HAL_CONF_H_

#define HAL_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED

#define HSE_VALUE            8000000UL ///< The 8 MHz clock from the ST-LINK, which is fed into the HSE input
#define HSE_STARTUP_TIMEOUT  100UL     ///< The value is in milliseconds
#define CSI_VALUE            4000000UL
#define HSI_VALUE            64000000UL
#define LSE_VALUE            32768UL
#define LSE_STARTUP_TIMEOUT  5000UL ///< The value is in milliseconds
#define LSI_VALUE            32000UL
#define EXTERNAL_CLOCK_VALUE 12288000UL ///< The I2S_CKIN clock, which is not connected on this board

#define VDD_VALUE            3300UL ///< The value is in millivolts
#define TICK_INT_PRIORITY    15UL   ///< The least urgent priority, because the HAL tick only counts milliseconds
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
