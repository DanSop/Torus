/// @file
/// @brief Implements the heartbeat task, which blinks the heartbeat LED to show that the scheduler is running

#ifndef HEARTBEAT_TASK_H_
#define HEARTBEAT_TASK_H_

// Standard library
#include <stdbool.h>

/// @brief Initialises the heartbeat LED
/// @return true, because the LED setup cannot fail
bool HeartbeatTask_Init(void);

/// @brief Creates the heartbeat task
/// @return false if the kernel rejected the task
bool HeartbeatTask_Start(void);

#endif // HEARTBEAT_TASK_H_
