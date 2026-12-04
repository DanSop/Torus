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

// Standard library
#include <stdbool.h>

// ---- Public functions ----

bool heartbeat_task_init(void)
{
    led_init();

    return true;
}

void heartbeat_task_run(void *argument)
{
    for (;;)
    {
        led_toggle(LED_HEARTBEAT);
        os_delay_ms(HEARTBEAT_PERIOD_MS / 2U);
    }
}
