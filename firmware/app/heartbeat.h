/// @file
/// @brief Heartbeat task: blinks the heartbeat LED so a running scheduler is visible at a glance

#ifndef HEARTBEAT_H_
#define HEARTBEAT_H_

/// @brief Task entry. Created from the task table by the startup task
void heartbeat_task(void *argument);

#endif // HEARTBEAT_H_
