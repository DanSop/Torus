/// @file
/// @brief Defines the task table with the init function, the run function, the stack and the storage of every task

// Own header
#include "task_table.h"

// Task modules
#include "console.h"
#include "heartbeat.h"

// Task priorities and stack sizes
#include "task_config.h"

// OS layer
#include "os.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

typedef struct task_entry
{
    task_init_t init;
    os_task_def_t def;
} task_entry_t;

// ---- Private variables ----

// The kernel uses these while the tasks run
static os_stack_t g_consoleStack[TASK_CONSOLE_STACK_WORDS];
static os_stack_t g_heartbeatStack[TASK_HEARTBEAT_STACK_WORDS];
static os_task_t g_consoleTask;
static os_task_t g_heartbeatTask;

// The console comes first so that the tasks after it can log during their initialisation
static const task_entry_t g_tasks[TASK_COUNT] = {
    [TASK_CONSOLE] =
        {
            .init = console_task_init,
            .def =
                {
                    .name       = "console",
                    .entry      = console_task_run,
                    .priority   = TASK_CONSOLE_PRIORITY,
                    .stack      = g_consoleStack,
                    .stackWords = TASK_CONSOLE_STACK_WORDS,
                    .task       = &g_consoleTask,
                },
        },
    [TASK_HEARTBEAT] =
        {
            .init = heartbeat_task_init,
            .def =
                {
                    .name       = "heartbeat",
                    .entry      = heartbeat_task_run,
                    .priority   = TASK_HEARTBEAT_PRIORITY,
                    .stack      = g_heartbeatStack,
                    .stackWords = TASK_HEARTBEAT_STACK_WORDS,
                    .task       = &g_heartbeatTask,
                },
        },
};

// ---- Public functions ----

bool task_table_init(task_id_t id)
{
    if (id >= TASK_COUNT) return false;

    return g_tasks[id].init();
}

bool task_table_create(task_id_t id)
{
    if (id >= TASK_COUNT) return false;

    return os_task_create(&g_tasks[id].def, NULL);
}

os_task_t *task_table_task(task_id_t id)
{
    if (id >= TASK_COUNT) return NULL;

    return g_tasks[id].def.task;
}
