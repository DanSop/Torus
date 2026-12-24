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
#include <stdint.h>

#define LOG_TAG       "startup"
#define HALT_DELAY_MS 100U // This is long enough for the error message to leave the UART

typedef enum StartupState
{
    STARTUP_STATE_INIT,   // The Init function of every task is called
    STARTUP_STATE_START,  // The Start function of every task is called
    STARTUP_STATE_DONE,   // The startup task deletes itself
    STARTUP_STATE_FAILED, // The firmware halts. The context of each task shows how far that task got
} StartupState_t;

// ---- Private variables ----

// The kernel uses these while the startup task runs
static Osal_Stack_t g_stack[CFG_TASK_STARTUP_STACK_WORDS];
static Osal_Task_t g_task;

// ---- Private functions ----

static StartupState_t NextState(bool isOk, StartupState_t next)
{
    if (!isOk) return STARTUP_STATE_FAILED;

    return next;
}

// Sends the error message and waits for it to leave the UART, without giving the CPU to the tasks that are already
// created
static void SendLogBeforeHalt(void)
{
    uint32_t startMs = 0U;

    // The console task does not run any more, so the lines that are still queued are sent from here
    while (Srv_Log_SendNext())
    {
    }

    startMs = Osal_TimeMs();

    while ((Osal_TimeMs() - startMs) < HALT_DELAY_MS)
    {
    }
}

static void Run(void *argument)
{
    StartupState_t state = STARTUP_STATE_INIT;

    for (;;)
    {
        switch (state)
        {
            case STARTUP_STATE_INIT:
                state = NextState(App_TaskRegistry_InitAll(), STARTUP_STATE_START);
                break;

            case STARTUP_STATE_START:
                state = NextState(App_TaskRegistry_StartAll(), STARTUP_STATE_DONE);
                break;

            case STARTUP_STATE_DONE:
                SRV_LOG_INFO(LOG_TAG, "startup complete");
                Osal_TaskExit();

            case STARTUP_STATE_FAILED:
            default:
                SendLogBeforeHalt();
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
