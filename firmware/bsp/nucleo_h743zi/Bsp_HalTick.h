/// @file
/// @brief Provides the millisecond tick of the vendor HAL from a timer, because the RTOS uses SysTick

#ifndef BSP_HAL_TICK_H_
#define BSP_HAL_TICK_H_

/// @brief Counts one HAL tick. The tick timer interrupt handler in Bsp_Interrupts.c calls this function
/// @warning This function runs in interrupt context
void Bsp_HalTick_IrqHandler(void);

#endif // BSP_HAL_TICK_H_
