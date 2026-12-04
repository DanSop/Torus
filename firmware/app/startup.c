// Own header
#include "startup.h"

// Application
#include "console.h"
#include "task_table.h"

// Services
#include "cli.h"
#include "log.h"
#include "version.h"

// OS layer
#include "os.h"

// Board support
#include "led.h"
#include "system.h"
#include "uart.h"

// Standard library
#include <stdbool.h>
#include <stdio.h>

#define LOG_TAG            "startup"
#define FAULT_MESSAGE_SIZE 48U

typedef enum startup_state
{
    STARTUP_STATE_DRIVERS,
    STARTUP_STATE_CONSOLE,
    STARTUP_STATE_APPLICATION,
    STARTUP_STATE_COMPLETE,
    STARTUP_STATE_FAILED,
    STARTUP_STATE_COUNT,
} startup_state_t;

static const char *const g_stateNames[STARTUP_STATE_COUNT] = {
    [STARTUP_STATE_DRIVERS] = "drivers",         [STARTUP_STATE_CONSOLE] = "console",
    [STARTUP_STATE_APPLICATION] = "application", [STARTUP_STATE_COMPLETE] = "complete",
    [STARTUP_STATE_FAILED] = "failed",
};

static startup_state_t g_failedState;
static char g_faultMessage[FAULT_MESSAGE_SIZE];

static bool init_drivers(void)
{
    led_init();

    return uart_init();
}

static bool init_console(void)
{
    const version_info_t *version = version_get();

    if (!console_init()) return false;
    if (!task_table_start(TASK_CONSOLE)) return false;

    cli_printf("\nTorus %s %s %s\n", version->string, version->buildType, version->board);
    LOG_INFO(LOG_TAG, "console ready");

    return true;
}

static bool init_application(void)
{
    if (!task_table_start(TASK_HEARTBEAT)) return false;

    LOG_INFO(LOG_TAG, "application tasks created");

    return true;
}

// Moves on when the stage succeeded, otherwise remembers which stage failed
static startup_state_t next_state(startup_state_t current, bool isOk, startup_state_t next)
{
    if (isOk) return next;

    g_failedState = current;

    return STARTUP_STATE_FAILED;
}

void startup_task(void *argument)
{
    startup_state_t state = STARTUP_STATE_DRIVERS;

    for (;;)
    {
        switch (state)
        {
            case STARTUP_STATE_DRIVERS:
                state = next_state(state, init_drivers(), STARTUP_STATE_CONSOLE);
                break;

            case STARTUP_STATE_CONSOLE:
                state = next_state(state, init_console(), STARTUP_STATE_APPLICATION);
                break;

            case STARTUP_STATE_APPLICATION:
                state = next_state(state, init_application(), STARTUP_STATE_COMPLETE);
                break;

            case STARTUP_STATE_COMPLETE:
                LOG_INFO(LOG_TAG, "startup complete");
                os_task_exit();

            case STARTUP_STATE_FAILED:
            default:
                snprintf(g_faultMessage, sizeof(g_faultMessage), "startup failed in stage: %s",
                         g_stateNames[g_failedState]);
                system_fault(g_faultMessage);
        }
    }
}
