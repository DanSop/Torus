/// @file
/// @brief Defines the task table with the stack and the storage of every task

// Own header
#include "task_table.h"

// Task entry functions
#include "console.h"
#include "heartbeat.h"
#include "startup.h"

// Task priorities and stack sizes
#include "task_config.h"

// OS layer
#include "os.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

// ---- Private variables ----

static os_stack_t g_startupStack[TASK_STARTUP_STACK_WORDS];
static os_stack_t g_consoleStack[TASK_CONSOLE_STACK_WORDS];
static os_stack_t g_heartbeatStack[TASK_HEARTBEAT_STACK_WORDS];

static os_task_t g_startupTask;
static os_task_t g_consoleTask;
static os_task_t g_heartbeatTask;

static const os_task_def_t g_tasks[TASK_COUNT] = {
    [TASK_STARTUP] =
        {
            .name       = "startup",
            .entry      = startup_task,
            .priority   = TASK_STARTUP_PRIORITY,
            .stack      = g_startupStack,
            .stackWords = TASK_STARTUP_STACK_WORDS,
            .task       = &g_startupTask,
        },
    [TASK_CONSOLE] =
        {
            .name       = "console",
            .entry      = console_task,
            .priority   = TASK_CONSOLE_PRIORITY,
            .stack      = g_consoleStack,
            .stackWords = TASK_CONSOLE_STACK_WORDS,
            .task       = &g_consoleTask,
        },
    [TASK_HEARTBEAT] =
        {
            .name       = "heartbeat",
            .entry      = heartbeat_task,
            .priority   = TASK_HEARTBEAT_PRIORITY,
            .stack      = g_heartbeatStack,
            .stackWords = TASK_HEARTBEAT_STACK_WORDS,
            .task       = &g_heartbeatTask,
        },
};

// ---- Public functions ----

bool task_table_start(task_id_t id)
{
    if (id >= TASK_COUNT) return false;

    return os_task_create(&g_tasks[id], NULL);
}

os_task_t *task_table_task(task_id_t id)
{
    if (id >= TASK_COUNT) return NULL;

    return g_tasks[id].task;
}
