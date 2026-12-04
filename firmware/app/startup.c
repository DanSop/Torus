/// @file
/// @brief Implements the startup task as a state machine that initialises and then creates every task in the table

// Own header
#include "startup.h"

// Application
#include "task_table.h"

// Task priorities and stack sizes
#include "task_config.h"

// Services
#include "log.h"

// OS layer
#include "os.h"

// Board support
#include "system.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

#define LOG_TAG "startup"

typedef enum startup_state
{
    STARTUP_STATE_INIT,   // Every task is initialised, in table order
    STARTUP_STATE_CREATE, // Every task is created, in table order
    STARTUP_STATE_DONE,
    STARTUP_STATE_FAILED,
} startup_state_t;

// ---- Private variables ----

// The kernel uses these while the startup task runs
static os_stack_t g_stack[TASK_STARTUP_STACK_WORDS];
static os_task_t g_task;

// ---- Private functions ----

static bool init_tasks(void)
{
    for (size_t id = 0U; id < TASK_COUNT; id++)
    {
        if (!task_table_init((task_id_t)id)) return false;
    }

    return true;
}

static bool create_tasks(void)
{
    for (size_t id = 0U; id < TASK_COUNT; id++)
    {
        if (!task_table_create((task_id_t)id)) return false;
    }

    return true;
}

static startup_state_t next_state(bool isOk, startup_state_t next)
{
    if (!isOk) return STARTUP_STATE_FAILED;

    return next;
}

static void startup_task(void *argument)
{
    startup_state_t state = STARTUP_STATE_INIT;

    for (;;)
    {
        switch (state)
        {
            case STARTUP_STATE_INIT:
                state = next_state(init_tasks(), STARTUP_STATE_CREATE);
                break;

            case STARTUP_STATE_CREATE:
                state = next_state(create_tasks(), STARTUP_STATE_DONE);
                break;

            case STARTUP_STATE_DONE:
                LOG_INFO(LOG_TAG, "all tasks started");
                os_task_exit();

            case STARTUP_STATE_FAILED:
            default:
                system_fault();
        }
    }
}

// ---- Public functions ----

bool startup_create(void)
{
    const os_task_def_t def = {
        .name       = "startup",
        .entry      = startup_task,
        .priority   = TASK_STARTUP_PRIORITY,
        .stack      = g_stack,
        .stackWords = TASK_STARTUP_STACK_WORDS,
        .task       = &g_task,
    };

    return os_task_create(&def, NULL);
}
