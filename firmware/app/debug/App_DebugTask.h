/// @file
/// @brief Optional periodic debug task (included when CFG_DEBUG_TASK_ENABLE == 1)

#ifndef APP_DEBUG_TASK_H_
#define APP_DEBUG_TASK_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>

/// @brief Initialize debug task state
bool App_DebugTask_Init(void);

/// @brief Create debug task
/// @return false on kernel error
bool App_DebugTask_Start(void);

/// @brief Read-only debug task context
const App_Task_Context_t *App_DebugTask_Context(void);

#endif // APP_DEBUG_TASK_H_
