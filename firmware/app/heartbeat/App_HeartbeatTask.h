/// @file
/// @brief Periodic heartbeat LED task (liveness indicator)

#ifndef APP_HEARTBEAT_TASK_H_
#define APP_HEARTBEAT_TASK_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>

/// @brief Initialize LED driver for heartbeat output
bool App_HeartbeatTask_Init(void);

/// @brief Create heartbeat task
/// @return false on kernel error
bool App_HeartbeatTask_Start(void);

/// @brief Read-only heartbeat task context
const App_Task_Context_t *App_HeartbeatTask_Context(void);

#endif // APP_HEARTBEAT_TASK_H_
