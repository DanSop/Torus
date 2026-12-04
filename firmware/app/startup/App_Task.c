/// @file
/// @brief Implements the helpers for the task context

// Own header
#include "App_Task.h"

// OS layer
#include "Osal.h"

// Standard library
#include <stdint.h>

// ---- Private variables ----

static const char *const g_stateNames[APP_TASK_STATE_COUNT] = {
    [APP_TASK_STATE_RESET] = "RESET",           [APP_TASK_STATE_INIT_START] = "INIT_START",
    [APP_TASK_STATE_INIT_DONE] = "INIT_DONE",   [APP_TASK_STATE_START_START] = "START_START",
    [APP_TASK_STATE_START_DONE] = "START_DONE", [APP_TASK_STATE_RUNNING] = "RUNNING",
};

// ---- Public functions ----

void App_Task_MarkActive(App_Task_Context_t *context)
{
    context->runCount++;
    context->lastActiveMs = Osal_TimeMs();
}

const char *App_Task_StateName(uint32_t state)
{
    if (state >= APP_TASK_STATE_COUNT) return "UNKNOWN";

    return g_stateNames[state];
}
