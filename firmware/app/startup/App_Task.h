/// @file
/// @brief Per-task lifecycle state and basic telemetry
///
/// Single-writer (owning task), multi-reader (registry/CLI). Fields are single 32-bit words for lock-free reads.

#ifndef APP_TASK_H_
#define APP_TASK_H_

// OS layer
#include "Osal.h"

// Standard library
#include <stdint.h>

/// @brief Task lifecycle progression (a task halted in *_START failed in that phase)
typedef enum App_Task_State
{
    APP_TASK_STATE_RESET,
    APP_TASK_STATE_INIT_START,
    APP_TASK_STATE_INIT_DONE,
    APP_TASK_STATE_START_START,
    APP_TASK_STATE_START_DONE,
    APP_TASK_STATE_RUNNING,
    APP_TASK_STATE_COUNT,
} App_Task_State_t;

/// @brief Task control block and telemetry
typedef struct App_Task_Context
{
    volatile uint32_t state;        ///< App_Task_State_t value
    volatile uint32_t runCount;     ///< Main loop iteration count
    volatile uint32_t errorCount;   ///< Task-reported error count
    volatile uint32_t lastActiveMs; ///< Osal_TimeMs() of last loop iteration
    Osal_Task_t task;               ///< OSAL task storage
} App_Task_Context_t;

/// @brief Increment runCount and update lastActiveMs
/// @warning Owning task only
void App_Task_MarkActive(App_Task_Context_t *context);

/// @brief Upper-case display name for a lifecycle state
const char *App_Task_StateName(uint32_t state);

#endif // APP_TASK_H_
