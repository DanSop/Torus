/// @file
/// @brief Provides the millisecond tick of the vendor HAL from a timer, because the RTOS uses SysTick

#ifndef HAL_TICK_H_
#define HAL_TICK_H_

/// @brief Counts one HAL tick. The tick timer interrupt handler in Interrupts.c calls this function
/// @warning This function runs in interrupt context
void HalTick_IrqHandler(void);

#endif // HAL_TICK_H_
