// Board wiring
#include "board.h"

// Vendor HAL and LL drivers
#include "stm32h7xx_hal.h"
#include "stm32h7xx_ll_rcc.h"
#include "stm32h7xx_ll_tim.h"

// Standard library
#include <stdint.h>

#define TICK_COUNTER_HZ 1000000U
#define TICK_RATE_HZ    1000U

HAL_StatusTypeDef HAL_InitTick(uint32_t tickPriority)
{
    // Replaces the HAL's weak SysTick version. The HAL calls this from HAL_Init() and after every clock change
    uint32_t timerClockHz = HAL_RCC_GetPCLK1Freq();

    if (tickPriority >= (1UL << __NVIC_PRIO_BITS)) return HAL_ERROR;

    // A timer on a divided peripheral bus is clocked at twice the bus frequency
    if (LL_RCC_GetAPB1Prescaler() != LL_RCC_APB1_DIV_1)
    {
        timerClockHz *= 2U;
    }

    BOARD_TICK_TIMER_CLOCK_ENABLE();

    LL_TIM_DisableCounter(BOARD_TICK_TIMER);
    LL_TIM_SetPrescaler(BOARD_TICK_TIMER, (timerClockHz / TICK_COUNTER_HZ) - 1U);
    LL_TIM_SetAutoReload(BOARD_TICK_TIMER, (TICK_COUNTER_HZ / TICK_RATE_HZ) - 1U);
    // The prescaler is only taken over on an update event
    LL_TIM_GenerateEvent_UPDATE(BOARD_TICK_TIMER);
    LL_TIM_ClearFlag_UPDATE(BOARD_TICK_TIMER);
    LL_TIM_EnableIT_UPDATE(BOARD_TICK_TIMER);
    LL_TIM_EnableCounter(BOARD_TICK_TIMER);

    HAL_NVIC_SetPriority(BOARD_TICK_IRQ, tickPriority, 0U);
    HAL_NVIC_EnableIRQ(BOARD_TICK_IRQ);
    uwTickPrio = tickPriority;

    return HAL_OK;
}

void BOARD_TICK_IRQ_HANDLER(void)
{
    if (LL_TIM_IsActiveFlag_UPDATE(BOARD_TICK_TIMER) != 0U)
    {
        LL_TIM_ClearFlag_UPDATE(BOARD_TICK_TIMER);
        HAL_IncTick();
    }
}
