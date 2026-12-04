/// @file
/// @brief Core of the board: clocks, reset and the one place every fatal error ends up

#ifndef SYSTEM_H_
#define SYSTEM_H_

// Standard library
#include <stdbool.h>
#include <stdint.h>

/// @brief Brings up the vendor HAL, the time base and the clock tree
/// @return false when an oscillator or the PLL did not start
/// @warning Call once, first thing in main(), before the scheduler runs
bool system_init(void);

/// @brief CPU clock frequency in Hz
uint32_t system_clock_hz(void);

/// @brief Resets the microcontroller
_Noreturn void system_reset(void);

/// @brief Stops the firmware after an unrecoverable error: interrupts masked, fault LED on, then halt
/// @note Safe from any context, including interrupt handlers and before the drivers are initialised
_Noreturn void system_fault(void);

#endif // SYSTEM_H_
