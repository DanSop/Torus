/// @file
/// @brief Implements the clock setup, the reset and the fault stop for the NUCLEO-H743ZI

// Own header
#include "Bsp_Mcu.h"

// Board wiring
#include "Bsp_Board.h"

// Board support
#include "Bsp_Interrupts.h"
#include "Bsp_Led.h"

// Vendor HAL
#include "stm32h7xx_hal.h"

// Standard library
#include <stdbool.h>
#include <stdint.h>

// PLL1 runs from the 8 MHz HSE. The reference is 8 / 4 = 2 MHz, the VCO is 2 x 400 = 800 MHz and the CPU clock is
// 800 / 2 = 400 MHz
#define PLL_INPUT_DIVIDER  4U
#define PLL_MULTIPLIER     400U
#define PLL_OUTPUT_P       2U
#define PLL_OUTPUT_Q       4U
#define PLL_OUTPUT_R       2U
#define PLL_FRACTIONAL_OFF 0U

#define VOLTAGE_TIMEOUT_MS 100U // The core voltage normally settles in well under a millisecond

// ---- Private variables ----

// The cause of the last reset. It is read once, in the Init function
static const char *g_resetReason = "unknown";

// ---- Private functions ----

// Reads the cause of the last reset and clears the reset flags, so that the next reset shows only its own cause
static const char *ReadResetReason(void)
{
    const char *reason = "unknown";

    // A power-on reset also sets the brown-out and pin flags, and every reset sets the pin flag
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST) != 0U)
    {
        reason = "power-on";
    }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_BORRST) != 0U)
    {
        reason = "brown-out";
    }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDG1RST) != 0U)
    {
        reason = "watchdog";
    }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_WWDG1RST) != 0U)
    {
        reason = "window watchdog";
    }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST) != 0U)
    {
        reason = "software";
    }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_LPWR1RST) != 0U)
    {
        reason = "low power";
    }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST) != 0U)
    {
        reason = "reset pin";
    }

    __HAL_RCC_CLEAR_RESET_FLAGS();

    return reason;
}

// Selects the highest core voltage that is available without overdrive, which 400 MHz needs, and waits for it
static bool VoltageInit(void)
{
    uint32_t startMs = 0U;

    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    startMs = HAL_GetTick();

    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY))
    {
        if ((HAL_GetTick() - startMs) > VOLTAGE_TIMEOUT_MS) return false;
    }

    return true;
}

// Sets the CPU clock to 400 MHz, the bus clock to 200 MHz and every peripheral bus to 100 MHz
static bool ClockInit(void)
{
    RCC_OscInitTypeDef oscillator = {0};
    RCC_ClkInitTypeDef clocks     = {0};

    if (HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY) != HAL_OK) return false;

    if (!VoltageInit()) return false;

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

// ---- Public functions ----

bool Bsp_Mcu_Init(void)
{
    g_resetReason = ReadResetReason();

    if (HAL_Init() != HAL_OK) return false;

    SCB_EnableICache();

    if (!ClockInit()) return false;

    Bsp_Interrupts_Init();

    return true;
}

uint32_t Bsp_Mcu_ClockHz(void)
{
    return SystemCoreClock;
}

const char *Bsp_Mcu_ResetReason(void)
{
    return g_resetReason;
}

void Bsp_Mcu_Reset(void)
{
    NVIC_SystemReset();
}

void Bsp_Mcu_Halt(void)
{
    __disable_irq();

    Bsp_Led_Init();
    Bsp_Led_Set(BSP_LED_FAULT, true);

    for (;;)
    {
    }
}
