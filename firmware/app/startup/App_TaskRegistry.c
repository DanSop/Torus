/// @file
/// @brief Application task registry table

// Own header
#include "App_TaskRegistry.h"

// Application
#include "App_ConsoleTask.h"
#include "App_DebugTask.h"
#include "App_HeartbeatTask.h"
#include "App_Task.h"

// Project configuration
#include "Cfg_App.h"

// Services
#include "Srv_Log.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

#define LOG_TAG    "startup"
#define TASK_COUNT (sizeof(g_tasks) / sizeof(g_tasks[0]))

typedef bool (*TaskStepFunction_t)(void);
typedef const App_Task_Context_t *(*TaskContextFunction_t)(void);

typedef struct TaskEntry
{
    const char *name;
    TaskStepFunction_t init;  // Allocate task-local OS objects; no cross-task calls
    TaskStepFunction_t start; // Create task and bind drivers/inter-task dependencies
    TaskContextFunction_t context;
} TaskEntry_t;

// ---- Private variables ----

// Startup executes Init() then Start() in table order (console must precede tasks that log)
static const TaskEntry_t g_tasks[] = {
    {
        .name    = "console",
        .init    = App_ConsoleTask_Init,
        .start   = App_ConsoleTask_Start,
        .context = App_ConsoleTask_Context,
    },
    {
        .name    = "heartbeat",
        .init    = App_HeartbeatTask_Init,
        .start   = App_HeartbeatTask_Start,
        .context = App_HeartbeatTask_Context,
    },
#if CFG_DEBUG_TASK_ENABLE
    {
        .name    = "debug",
        .init    = App_DebugTask_Init,
        .start   = App_DebugTask_Start,
        .context = App_DebugTask_Context,
    },
#endif
};

// ---- Public functions ----

bool App_TaskRegistry_InitAll(void)
{
    for (size_t i = 0U; i < TASK_COUNT; i++)
    {
        if (!g_tasks[i].init())
        {
            SRV_LOG_ERROR(LOG_TAG, "the %s task failed to initialise", g_tasks[i].name);
            return false;
        }
    }

    return true;
}

bool App_TaskRegistry_StartAll(void)
{
    for (size_t i = 0U; i < TASK_COUNT; i++)
    {
        if (!g_tasks[i].start())
        {
            SRV_LOG_ERROR(LOG_TAG, "the %s task failed to start", g_tasks[i].name);
            return false;
        }
    }

    return true;
}

size_t App_TaskRegistry_Count(void)
{
    return TASK_COUNT;
}

const char *App_TaskRegistry_Name(size_t index)
{
    if (index >= TASK_COUNT) return NULL;

    return g_tasks[index].name;
}

const App_Task_Context_t *App_TaskRegistry_Context(size_t index)
{
    if (index >= TASK_COUNT) return NULL;

    return g_tasks[index].context();
}
