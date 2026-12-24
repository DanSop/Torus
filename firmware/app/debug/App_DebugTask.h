/// @file
/// @brief Implements the debug task, which runs code that is only needed for debugging
///
/// The task is part of the build when CFG_DEBUG_TASK_ENABLE is set

#ifndef APP_DEBUG_TASK_H_
#define APP_DEBUG_TASK_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>

/// @brief Initialises the debug task
/// @return false if the task could not be initialised
bool App_DebugTask_Init(void);

/// @brief Creates the debug task
/// @return false if the kernel rejected the task
bool App_DebugTask_Start(void);

/// @brief Returns the context of the debug task, for reading its state and its telemetry
const App_Task_Context_t *App_DebugTask_Context(void);

#endif // APP_DEBUG_TASK_H_
