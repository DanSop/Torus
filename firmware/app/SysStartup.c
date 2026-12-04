/// @file
/// @brief Implements the startup state machine

// Own header
#include "SysStartup.h"

// Application
#include "TaskRegistry.h"

// Task priorities and stack sizes
#include "TaskConfig.h"

// Services
#include "Log.h"

// OS layer
#include "Osal.h"

// Board support
#include "Mcu.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

#define LOG_TAG "startup"

typedef enum SysStartup_State
{
    SYS_STARTUP_STATE_INIT,   // The Init function of every task is called
    SYS_STARTUP_STATE_START,  // The Start function of every task is called
    SYS_STARTUP_STATE_DONE,   // The startup task deletes itself
    SYS_STARTUP_STATE_FAILED, // The firmware halts
} SysStartup_State_t;

// ---- Private variables ----

// The kernel uses these while the startup task runs
static Osal_Stack_t g_stack[TASK_STARTUP_STACK_WORDS];
static Osal_Task_t g_task;

// The state in which the startup failed, kept for the debugger
static volatile SysStartup_State_t g_failedState;

// ---- Private functions ----

static SysStartup_State_t NextState(SysStartup_State_t current, bool isOk, SysStartup_State_t next)
{
    if (isOk) return next;

    g_failedState = current;

    return SYS_STARTUP_STATE_FAILED;
}

static void Run(void *argument)
{
    SysStartup_State_t state = SYS_STARTUP_STATE_INIT;

    for (;;)
    {
        switch (state)
        {
            case SYS_STARTUP_STATE_INIT:
                state = NextState(state, TaskRegistry_InitAll(), SYS_STARTUP_STATE_START);
                break;

            case SYS_STARTUP_STATE_START:
                state = NextState(state, TaskRegistry_StartAll(), SYS_STARTUP_STATE_DONE);
                break;

            case SYS_STARTUP_STATE_DONE:
                LOG_INFO(LOG_TAG, "startup complete");
                Osal_TaskExit();

            case SYS_STARTUP_STATE_FAILED:
            default:
                Mcu_Halt();
        }
    }
}

// ---- Public functions ----

bool SysStartup_Create(void)
{
    const Osal_TaskDef_t def = {
        .name       = "startup",
        .entry      = Run,
        .priority   = TASK_STARTUP_PRIORITY,
        .stack      = g_stack,
        .stackWords = TASK_STARTUP_STACK_WORDS,
        .task       = &g_task,
    };

    return Osal_TaskCreate(&def, NULL);
}
