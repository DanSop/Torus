/// @file
/// @brief Defines the context that every application task keeps: its lifecycle state and its basic telemetry
///
/// Each task owns one context and is the only writer of it. The task registry and the console only read it. The
/// fields are single words, so that another task can read them without a lock

#ifndef APP_TASK_H_
#define APP_TASK_H_

// OS layer
#include "Osal.h"

// Standard library
#include <stdint.h>

/// @brief Lifecycle state of a task. A task moves through the states in this order
typedef enum App_Task_State
{
    APP_TASK_STATE_RESET,      ///< The startup task has not reached this task
    APP_TASK_STATE_INIT_START, ///< The Init function is running. A task that stays here failed in its Init function
    APP_TASK_STATE_INIT_DONE,
    APP_TASK_STATE_START_START, ///< The Start function is running. A task that stays here failed in its Start function
    APP_TASK_STATE_START_DONE,
    APP_TASK_STATE_RUNNING, ///< The task loop is running
    APP_TASK_STATE_COUNT,
} App_Task_State_t;

/// @brief Context of one task
typedef struct App_Task_Context
{
    volatile uint32_t state;        ///< An App_Task_State_t value
    volatile uint32_t runCount;     ///< The number of times the task loop has run
    volatile uint32_t errorCount;   ///< The number of errors that the task has counted
    volatile uint32_t lastActiveMs; ///< The time at which the task loop last ran
    Osal_Task_t task;               ///< The OS object of the task
} App_Task_Context_t;

/// @brief Counts one run of the task loop and records the time of it
/// @warning Only the task that owns the context calls this function
void App_Task_MarkActive(App_Task_Context_t *context);

/// @brief Returns the name of a lifecycle state, for example "RUNNING"
const char *App_Task_StateName(uint32_t state);

#endif // APP_TASK_H_
