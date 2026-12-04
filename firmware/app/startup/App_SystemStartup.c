/// @file
/// @brief Implements the startup state machine

// Own header
#include "App_SystemStartup.h"

// Application
#include "App_TaskRegistry.h"

// Task priorities and stack sizes
#include "Cfg_Tasks.h"

// Services
#include "Srv_Log.h"

// OS layer
#include "Osal.h"

// Board support
#include "Bsp_Mcu.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

#define LOG_TAG "startup"

typedef enum StartupState
{
    STARTUP_STATE_INIT,   // The Init function of every task is called
    STARTUP_STATE_START,  // The Start function of every task is called
    STARTUP_STATE_DONE,   // The startup task deletes itself
    STARTUP_STATE_FAILED, // The firmware halts
} StartupState_t;

// ---- Private variables ----

// The kernel uses these while the startup task runs
static Osal_Stack_t g_stack[CFG_TASK_STARTUP_STACK_WORDS];
static Osal_Task_t g_task;

// The state in which the startup failed, kept for the debugger
static volatile StartupState_t g_failedState;

// ---- Private functions ----

static StartupState_t NextState(StartupState_t current, bool isOk, StartupState_t next)
{
    if (isOk) return next;

    g_failedState = current;

    return STARTUP_STATE_FAILED;
}

static void Run(void *argument)
{
    StartupState_t state = STARTUP_STATE_INIT;

    for (;;)
    {
        switch (state)
        {
            case STARTUP_STATE_INIT:
                state = NextState(state, App_TaskRegistry_InitAll(), STARTUP_STATE_START);
                break;

            case STARTUP_STATE_START:
                state = NextState(state, App_TaskRegistry_StartAll(), STARTUP_STATE_DONE);
                break;

            case STARTUP_STATE_DONE:
                SRV_LOG_INFO(LOG_TAG, "startup complete");
                Osal_TaskExit();

            case STARTUP_STATE_FAILED:
            default:
                Bsp_Mcu_Halt();
        }
    }
}

// ---- Public functions ----

bool App_SystemStartup_Create(void)
{
    const Osal_TaskDef_t def = {
        .name       = "startup",
        .entry      = Run,
        .priority   = CFG_TASK_STARTUP_PRIORITY,
        .stack      = g_stack,
        .stackWords = CFG_TASK_STARTUP_STACK_WORDS,
        .task       = &g_task,
    };

    return Osal_TaskCreate(&def, NULL);
}
