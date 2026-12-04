/// @file
/// @brief Implements the heartbeat task, which blinks the heartbeat LED to show that the scheduler is running

#ifndef HEARTBEAT_H_
#define HEARTBEAT_H_

/// @brief Entry function of the heartbeat task. The startup task creates the task from the task table
void heartbeat_task(void *argument);

#endif // HEARTBEAT_H_
