/// @file
/// @brief Controls the board LEDs, which are named by what they indicate

#ifndef BSP_LED_H_
#define BSP_LED_H_

// Standard library
#include <stdbool.h>

/// @brief Identifies every LED that the firmware drives
typedef enum BspLed_Id
{
    BSP_LED_HEARTBEAT,
    BSP_LED_FAULT,
    BSP_LED_COUNT,
} BspLed_Id_t;

/// @brief Configures the LED pins as outputs and turns all LEDs off
/// @note This function may be called more than once
void BspLed_Init(void);

/// @brief Turns one LED on or off
void BspLed_Set(BspLed_Id_t led, bool isOn);

/// @brief Toggles one LED
void BspLed_Toggle(BspLed_Id_t led);

#endif // BSP_LED_H_
