/// @file
/// @brief Controls the board LEDs, which are named by what they indicate

#ifndef LED_H_
#define LED_H_

// Standard library
#include <stdbool.h>

/// @brief Identifies every LED that the firmware drives
typedef enum led_id
{
    LED_HEARTBEAT,
    LED_FAULT,
    LED_COUNT,
} led_id_t;

/// @brief Configures the LED pins as outputs and turns all LEDs off
/// @note This function may be called more than once
void led_init(void);

/// @brief Turns one LED on or off
void led_set(led_id_t led, bool isOn);

/// @brief Toggles one LED
void led_toggle(led_id_t led);

#endif // LED_H_
