// Own header
#include "system.h"

// Board wiring and project configuration
#include "board.h"
#include "config.h"

// Board support
#include "led.h"
#include "uart.h"

// Vendor HAL
#include "stm32h7xx_hal.h"

// Standard library
#include <stdbool.h>
#include <stdint.h>

// PLL1 from the 8 MHz HSE: 8 / 4 = 2 MHz reference, x 400 = 800 MHz VCO, / 2 = 400 MHz CPU clock
#define PLL_INPUT_DIVIDER  4U
#define PLL_MULTIPLIER     400U
#define PLL_OUTPUT_P       2U
#define PLL_OUTPUT_Q       4U
#define PLL_OUTPUT_R       2U
#define PLL_FRACTIONAL_OFF 0U

// 400 MHz CPU, 200 MHz bus clock, 100 MHz on every peripheral bus
static bool clock_init(void)
{
    RCC_OscInitTypeDef oscillator = {0};
    RCC_ClkInitTypeDef clocks     = {0};

    if (HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY) != HAL_OK) return false;

    // 400 MHz needs the highest core voltage that is available without overdrive
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY))
    {
    }

    // The ST-LINK supplies a ready-made clock, so the HSE oscillator is bypassed
    oscillator.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    oscillator.HSEState       = RCC_HSE_BYPASS;
    oscillator.PLL.PLLState   = RCC_PLL_ON;
    oscillator.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    oscillator.PLL.PLLM       = PLL_INPUT_DIVIDER;
    oscillator.PLL.PLLN       = PLL_MULTIPLIER;
    oscillator.PLL.PLLP       = PLL_OUTPUT_P;
    oscillator.PLL.PLLQ       = PLL_OUTPUT_Q;
    oscillator.PLL.PLLR       = PLL_OUTPUT_R;
    oscillator.PLL.PLLRGE     = RCC_PLL1VCIRANGE_1;
    oscillator.PLL.PLLVCOSEL  = RCC_PLL1VCOWIDE;
    oscillator.PLL.PLLFRACN   = PLL_FRACTIONAL_OFF;

    if (HAL_RCC_OscConfig(&oscillator) != HAL_OK) return false;

    clocks.ClockType      = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_D1PCLK1 | RCC_CLOCKTYPE_PCLK1 |
                            RCC_CLOCKTYPE_PCLK2 | RCC_CLOCKTYPE_D3PCLK1;
    clocks.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clocks.SYSCLKDivider  = RCC_SYSCLK_DIV1;
    clocks.AHBCLKDivider  = RCC_HCLK_DIV2;
    clocks.APB3CLKDivider = RCC_APB3_DIV2;
    clocks.APB1CLKDivider = RCC_APB1_DIV2;
    clocks.APB2CLKDivider = RCC_APB2_DIV2;
    clocks.APB4CLKDivider = RCC_APB4_DIV2;

    // Four wait states are enough for a 200 MHz bus clock on every silicon revision
    return HAL_RCC_ClockConfig(&clocks, FLASH_LATENCY_4) == HAL_OK;
}

bool system_init(void)
{
    if (HAL_Init() != HAL_OK) return false;

    SCB_EnableICache();

    return clock_init();
}

uint32_t system_clock_hz(void)
{
    return SystemCoreClock;
}

void system_reset(void)
{
    NVIC_SystemReset();
}

void system_fault(const char *reason)
{
    __disable_irq();

    led_init();
    led_set(LED_FAULT, true);

    uart_write_blocking("\r\nFAULT: ");
    uart_write_blocking(reason);
    uart_write_blocking("\r\n");

#if FAULT_RESET_ENABLE
    NVIC_SystemReset();
#else
    for (;;)
    {
    }
#endif
}
