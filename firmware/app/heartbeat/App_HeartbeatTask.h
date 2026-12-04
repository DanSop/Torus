/// @file
/// @brief Implements the heartbeat task, which blinks the heartbeat LED to show that the scheduler is running

#ifndef APP_HEARTBEAT_TASK_H_
#define APP_HEARTBEAT_TASK_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>

/// @brief Initialises the heartbeat LED
/// @return true, because the LED setup cannot fail
bool App_HeartbeatTask_Init(void);

/// @brief Creates the heartbeat task
/// @return false if the kernel rejected the task
bool App_HeartbeatTask_Start(void);

/// @brief Returns the context of the heartbeat task, for reading its state and its telemetry
const App_Task_Context_t *App_HeartbeatTask_Context(void);

#endif // APP_HEARTBEAT_TASK_H_
