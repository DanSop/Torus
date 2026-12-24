/// @file
/// @brief Board-independent MCU control (clocks, reset reason, reset, fatal halt)

#ifndef BSP_MCU_H_
#define BSP_MCU_H_

// Standard library
#include <stdbool.h>
#include <stdint.h>

/// @brief Initialize HAL, clocks, cache, HAL tick timer, and NVIC priorities
/// @return false if regulator scaling, oscillator, or PLL init failed
/// @warning Call once at the start of main(), before Osal_Start()
bool Bsp_Mcu_Init(void);

/// @brief Core clock frequency in Hz
uint32_t Bsp_Mcu_ClockHz(void);

/// @brief Human-readable cause of the last reset (captured once during Bsp_Mcu_Init())
const char *Bsp_Mcu_ResetReason(void);

/// @brief Trigger a software reset via NVIC_SystemReset()
_Noreturn void Bsp_Mcu_Reset(void);

/// @brief Unrecoverable fault trap: mask IRQs, light fault LED, spin forever
/// @note Safe from any context (including ISRs and pre-init)
_Noreturn void Bsp_Mcu_Halt(void);

#endif // BSP_MCU_H_
