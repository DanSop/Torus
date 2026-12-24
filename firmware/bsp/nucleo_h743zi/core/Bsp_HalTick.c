/// @file
/// @brief Provides the HAL millisecond tick from a timer, because the RTOS uses SysTick

// Own header
#include "Bsp_HalTick.h"

// Board wiring
#include "Bsp_Board.h"

// Vendor HAL and LL drivers
#include "stm32h7xx_hal.h"
#include "stm32h7xx_ll_rcc.h"
#include "stm32h7xx_ll_tim.h"

// Standard library
#include <stdint.h>

#define TICK_COUNTER_HZ 1000000U
#define TICK_RATE_HZ    1000U

// A timer runs at a multiple of its bus clock, but never faster than HCLK. The TIMPRE bit selects the multiple
#define TIMER_CLOCK_FACTOR_TIMPRE_OFF 2U
#define TIMER_CLOCK_FACTOR_TIMPRE_ON  4U

// ---- Private functions ----

static uint32_t TimerClockHz(void)
{
    uint32_t hclkHz  = HAL_RCC_GetHCLKFreq();
    uint32_t clockHz = HAL_RCC_GetPCLK1Freq() * TIMER_CLOCK_FACTOR_TIMPRE_OFF;

    if (LL_RCC_GetTIMPrescaler() == LL_RCC_TIM_PRESCALER_FOUR_TIMES)
    {
        clockHz = HAL_RCC_GetPCLK1Freq() * TIMER_CLOCK_FACTOR_TIMPRE_ON;
    }

    if (clockHz > hclkHz)
    {
        clockHz = hclkHz;
    }

    return clockHz;
}

// ---- Public functions ----

HAL_StatusTypeDef HAL_InitTick(uint32_t tickPriority)
{
    // This replaces the weak SysTick version in the HAL, which calls it from HAL_Init() and after each clock change
    uint32_t timerClockHz = TimerClockHz();

    if (tickPriority >= (1UL << __NVIC_PRIO_BITS)) return HAL_ERROR;

    BSP_BOARD_TICK_TIMER_CLOCK_ENABLE();

    LL_TIM_DisableCounter(BSP_BOARD_TICK_TIMER);
    LL_TIM_SetPrescaler(BSP_BOARD_TICK_TIMER, (timerClockHz / TICK_COUNTER_HZ) - 1U);
    LL_TIM_SetAutoReload(BSP_BOARD_TICK_TIMER, (TICK_COUNTER_HZ / TICK_RATE_HZ) - 1U);
    // The timer only loads the new prescaler on an update event
    LL_TIM_GenerateEvent_UPDATE(BSP_BOARD_TICK_TIMER);
    LL_TIM_ClearFlag_UPDATE(BSP_BOARD_TICK_TIMER);
    LL_TIM_EnableIT_UPDATE(BSP_BOARD_TICK_TIMER);
    LL_TIM_EnableCounter(BSP_BOARD_TICK_TIMER);

    HAL_NVIC_SetPriority(BSP_BOARD_TICK_IRQ, tickPriority, 0U);
    HAL_NVIC_EnableIRQ(BSP_BOARD_TICK_IRQ);
    uwTickPrio = tickPriority;

    return HAL_OK;
}

void HAL_SuspendTick(void)
{
    // This replaces the weak version in the HAL, which would stop SysTick and with it the RTOS
    LL_TIM_DisableIT_UPDATE(BSP_BOARD_TICK_TIMER);
}

void HAL_ResumeTick(void)
{
    LL_TIM_EnableIT_UPDATE(BSP_BOARD_TICK_TIMER);
}

void Bsp_HalTick_IrqHandler(void)
{
    if (LL_TIM_IsActiveFlag_UPDATE(BSP_BOARD_TICK_TIMER) != 0U)
    {
        LL_TIM_ClearFlag_UPDATE(BSP_BOARD_TICK_TIMER);
        HAL_IncTick();
    }
}
