/// @file
/// @brief NUCLEO-H743ZI MCU init (400 MHz PLL1, I-Cache, reset reason, reset, fatal halt)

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

// PLL1: 8 MHz HSE / 4 = 2 MHz ref -> x400 = 800 MHz VCO -> /2 = 400 MHz SYSCLK
#define PLL_INPUT_DIVIDER  4U
#define PLL_MULTIPLIER     400U
#define PLL_OUTPUT_P       2U
#define PLL_OUTPUT_Q       4U
#define PLL_OUTPUT_R       2U
#define PLL_FRACTIONAL_OFF 0U

#define VOLTAGE_TIMEOUT_MS 100U // Typical VOSRDY settle time is < 1 ms

// ---- Private variables ----

static const char *g_resetReason = "unknown";

// ---- Private functions ----

// Capture reset cause once at boot and clear RCC reset flags for the next boot
static const char *ReadResetReason(void)
{
    const char *reason = "unknown";

    // Order matters: POR also sets BOR/PIN, and all resets set PINRST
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

// Select VOS1 (required for 400 MHz without overdrive) and wait for VOSRDY with timeout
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

// Configure SYSCLK = 400 MHz, HCLK = 200 MHz, APB1..4 = 100 MHz
static bool ClockInit(void)
{
    RCC_OscInitTypeDef oscillator = {0};
    RCC_ClkInitTypeDef clocks     = {0};

    if (HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY) != HAL_OK) return false;

    if (!VoltageInit()) return false;

    // HSE bypass: 8 MHz MCO supplied by ST-LINK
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

    // 4 wait states cover 200 MHz AXI/HCLK across STM32H7 silicon revisions
    bool isConfigured = (HAL_RCC_ClockConfig(&clocks, FLASH_LATENCY_4) == HAL_OK);
    return isConfigured;
}

// ---- Public functions ----

bool Bsp_Mcu_Init(void)
{
    g_resetReason = ReadResetReason();

    if (HAL_Init() != HAL_OK) return false;

    // D-Cache stays off until MPU regions are configured for DMA buffers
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
