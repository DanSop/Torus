/// @file
/// @brief Implements the heartbeat task

// Own header
#include "HeartbeatTask.h"

// Task priorities and stack sizes
#include "TaskConfig.h"

// Project configuration
#include "TorusConfig.h"

// OS layer
#include "Osal.h"

// Board support
#include "BspLed.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

// ---- Private variables ----

// The kernel uses these while the task runs
static Osal_Stack_t g_stack[TASK_HEARTBEAT_STACK_WORDS];
static Osal_Task_t g_task;

// ---- Private functions ----

static void Run(void *argument)
{
    for (;;)
    {
        BspLed_Toggle(BSP_LED_HEARTBEAT);
        Osal_DelayMs(HEARTBEAT_PERIOD_MS / 2U);
    }
}

// ---- Public functions ----

bool HeartbeatTask_Init(void)
{
    BspLed_Init();

    return true;
}

bool HeartbeatTask_Start(void)
{
    const Osal_TaskDef_t def = {
        .name       = "heartbeat",
        .entry      = Run,
        .priority   = TASK_HEARTBEAT_PRIORITY,
        .stack      = g_stack,
        .stackWords = TASK_HEARTBEAT_STACK_WORDS,
        .task       = &g_task,
    };

    return Osal_TaskCreate(&def, NULL);
}
