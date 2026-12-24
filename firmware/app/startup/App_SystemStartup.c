/// @file
/// @brief Two-phase startup state machine implementation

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
#define HALT_DELAY_MS 100U // Wait for UART shift-out before halting

typedef enum StartupState
{
    STARTUP_STATE_INIT,   // Run App_TaskRegistry_InitAll()
    STARTUP_STATE_START,  // Run App_TaskRegistry_StartAll()
    STARTUP_STATE_DONE,   // Delete startup task
    STARTUP_STATE_FAILED, // Drain logs and halt; task contexts retain last reached state
} StartupState_t;

// ---- Private variables ----

static Osal_Stack_t g_stack[CFG_TASK_STARTUP_STACK_WORDS];
static Osal_Task_t g_task;

// ---- Private functions ----

static StartupState_t NextState(bool isOk, StartupState_t next)
{
    if (!isOk) return STARTUP_STATE_FAILED;

    return next;
}

// Drain queued logs synchronously and busy-wait (keeps CPU from yielding to partially started tasks)
static void SendLogBeforeHalt(void)
{
    uint32_t startMs = 0U;

    // Console task has not run yet (startup outranks it), so drain directly over polled UART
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
