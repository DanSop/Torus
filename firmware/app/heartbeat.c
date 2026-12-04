/// @file
/// @brief Implements the heartbeat task

// Own header
#include "heartbeat.h"

// Project configuration
#include "config.h"

// OS layer
#include "os.h"

// Board support
#include "led.h"

// ---- Public functions ----

void heartbeat_task(void *argument)
{
    for (;;)
    {
        led_toggle(LED_HEARTBEAT);
        os_delay_ms(HEARTBEAT_PERIOD_MS / 2U);
    }
}
