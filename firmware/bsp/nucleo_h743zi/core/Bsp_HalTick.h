/// @file
/// @brief Dedicated hardware timer timebase for ST HAL (leaves SysTick to FreeRTOS)

#ifndef BSP_HAL_TICK_H_
#define BSP_HAL_TICK_H_

/// @brief Advance HAL tick on timer update IRQ (invoked from Bsp_Interrupts.c)
/// @warning ISR context only
void Bsp_HalTick_IrqHandler(void);

#endif // BSP_HAL_TICK_H_
