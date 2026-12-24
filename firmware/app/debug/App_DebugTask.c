/// @file
/// @brief Implements the debug task

// Own header
#include "App_DebugTask.h"

// Application
#include "App_Task.h"

// Project configuration
#include "Cfg_App.h"
#include "Cfg_Tasks.h"

// OS layer
#include "Osal.h"

// Services
#include "Srv_Log.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

#define LOG_TAG "debug"

// ---- Private variables ----

// Only the debug task and its Init and Start functions write the context
static App_Task_Context_t g_context;

// The kernel uses the stack while the task runs
static Osal_Stack_t g_stack[CFG_TASK_DEBUG_STACK_WORDS];

// ---- Private functions ----

static void Run(void *argument)
{
    g_context.state = APP_TASK_STATE_RUNNING;

    for (;;)
    {
        App_Task_MarkActive(&g_context);
        SRV_LOG_ERROR(LOG_TAG, "an example of an error line");
        SRV_LOG_WARN(LOG_TAG, "an example of a warning line");
        SRV_LOG_INFO(LOG_TAG, "an example of an info line");
        SRV_LOG_DEBUG(LOG_TAG, "an example of a debug line");
        Osal_DelayMs(CFG_DEBUG_PERIOD_MS);
    }
}

// ---- Public functions ----

bool App_DebugTask_Init(void)
{
    g_context.state = APP_TASK_STATE_INIT_START;
    g_context.state = APP_TASK_STATE_INIT_DONE;

    return true;
}

bool App_DebugTask_Start(void)
{
    const Osal_TaskDef_t def = {
        .name       = "debug",
        .entry      = Run,
        .priority   = CFG_TASK_DEBUG_PRIORITY,
        .stack      = g_stack,
        .stackWords = CFG_TASK_DEBUG_STACK_WORDS,
        .task       = &g_context.task,
    };

    g_context.state = APP_TASK_STATE_START_START;

    if (!Osal_TaskCreate(&def, NULL)) return false;

    g_context.state = APP_TASK_STATE_START_DONE;

    return true;
}

const App_Task_Context_t *App_DebugTask_Context(void)
{
    return &g_context;
}
