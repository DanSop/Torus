/// @file
/// @brief Implements the heartbeat task, which blinks the heartbeat LED to show that the scheduler is running

#ifndef HEARTBEAT_H_
#define HEARTBEAT_H_

// Standard library
#include <stdbool.h>

/// @brief Initialises the heartbeat LED
/// @return true, because the LED setup cannot fail
bool heartbeat_task_init(void);

/// @brief Entry function of the heartbeat task. It toggles the heartbeat LED for as long as the scheduler runs
void heartbeat_task_run(void *argument);

#endif // HEARTBEAT_H_
