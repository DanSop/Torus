/// @file
/// @brief Board LEDs, named by what they show

#ifndef LED_H_
#define LED_H_

// Standard library
#include <stdbool.h>

/// @brief Every LED the firmware drives
typedef enum led_id
{
    LED_HEARTBEAT,
    LED_FAULT,
    LED_COUNT,
} led_id_t;

/// @brief Configures the LED pins as outputs, all LEDs off
/// @note May be called more than once
void led_init(void);

/// @brief Switches one LED
void led_set(led_id_t led, bool isOn);

/// @brief Inverts one LED
void led_toggle(led_id_t led);

#endif // LED_H_
