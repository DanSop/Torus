/// @file
/// @brief Implements the heartbeat task

// Own header
#include "App_HeartbeatTask.h"

// Application
#include "App_Task.h"

// Project configuration
#include "Cfg_App.h"
#include "Cfg_Tasks.h"

// OS layer
#include "Osal.h"

// Board support
#include "Bsp_Led.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

// ---- Private variables ----

// Only the heartbeat task and its Init and Start functions write the context
static App_Task_Context_t g_context;

// The kernel uses the stack while the task runs
static Osal_Stack_t g_stack[CFG_TASK_HEARTBEAT_STACK_WORDS];

// ---- Private functions ----

static void Run(void *argument)
{
    g_context.state = APP_TASK_STATE_RUNNING;

    for (;;)
    {
        App_Task_MarkActive(&g_context);
        Bsp_Led_Toggle(BSP_LED_HEARTBEAT);
        Osal_DelayMs(CFG_HEARTBEAT_PERIOD_MS / 2U);
    }
}

// ---- Public functions ----

bool App_HeartbeatTask_Init(void)
{
    g_context.state = APP_TASK_STATE_INIT_START;

    Bsp_Led_Init();

    g_context.state = APP_TASK_STATE_INIT_DONE;

    return true;
}

bool App_HeartbeatTask_Start(void)
{
    const Osal_TaskDef_t def = {
        .name       = "heartbeat",
        .entry      = Run,
        .priority   = CFG_TASK_HEARTBEAT_PRIORITY,
        .stack      = g_stack,
        .stackWords = CFG_TASK_HEARTBEAT_STACK_WORDS,
        .task       = &g_context.task,
    };

    g_context.state = APP_TASK_STATE_START_START;

    if (!Osal_TaskCreate(&def, NULL)) return false;

    g_context.state = APP_TASK_STATE_START_DONE;

    return true;
}

const App_Task_Context_t *App_HeartbeatTask_Context(void)
{
    return &g_context;
}
