/// @file
/// @brief Controls the board LEDs, which are named by what they indicate

#ifndef BSP_LED_H_
#define BSP_LED_H_

// Standard library
#include <stdbool.h>

/// @brief Identifies every LED that the firmware drives
typedef enum Bsp_Led_Id
{
    BSP_LED_HEARTBEAT,
    BSP_LED_FAULT,
    BSP_LED_COUNT,
} Bsp_Led_Id_t;

/// @brief Configures the LED pins as outputs and turns all LEDs off
/// @note This function may be called more than once
void Bsp_Led_Init(void);

/// @brief Turns one LED on or off
void Bsp_Led_Set(Bsp_Led_Id_t led, bool isOn);

/// @brief Toggles one LED
void Bsp_Led_Toggle(Bsp_Led_Id_t led);

#endif // BSP_LED_H_
