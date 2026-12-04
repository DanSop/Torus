/// @file
/// @brief Implements the heartbeat task

// Own header
#include "App_HeartbeatTask.h"

// Task priorities and stack sizes
#include "Cfg_Tasks.h"

// Project configuration
#include "Cfg_App.h"

// OS layer
#include "Osal.h"

// Board support
#include "Bsp_Led.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

// ---- Private variables ----

// The kernel uses these while the task runs
static Osal_Stack_t g_stack[CFG_TASK_HEARTBEAT_STACK_WORDS];
static Osal_Task_t g_task;

// ---- Private functions ----

static void Run(void *argument)
{
    for (;;)
    {
        Bsp_Led_Toggle(BSP_LED_HEARTBEAT);
        Osal_DelayMs(CFG_HEARTBEAT_PERIOD_MS / 2U);
    }
}

// ---- Public functions ----

bool App_HeartbeatTask_Init(void)
{
    Bsp_Led_Init();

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
        .task       = &g_task,
    };

    return Osal_TaskCreate(&def, NULL);
}
