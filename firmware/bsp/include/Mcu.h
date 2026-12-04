/// @file
/// @brief Provides the core functions of the board: clock setup, reset and the handling of unrecoverable errors

#ifndef MCU_H_
#define MCU_H_

// Standard library
#include <stdbool.h>
#include <stdint.h>

/// @brief Brings up the vendor HAL, the time base and the clock tree
/// @return false if an oscillator or the PLL did not start
/// @warning Call this function once at the start of main(), before the scheduler runs
bool Mcu_Init(void);

/// @brief Returns the CPU clock frequency in Hz
uint32_t Mcu_ClockHz(void);

/// @brief Resets the microcontroller
_Noreturn void Mcu_Reset(void);

/// @brief Stops the firmware after an unrecoverable error. It masks the interrupts, turns the fault LED on and halts
/// @note This function is safe to call from any context, including interrupt handlers, and before the drivers are
/// initialised
_Noreturn void Mcu_Halt(void);

#endif // MCU_H_
