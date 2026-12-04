/// @file
/// @brief Implements the startup task, which brings up every application task and then deletes itself
///
/// The startup task is a state machine with two working states. In the init state it calls the Init function of
/// every task. In the start state it calls the Start function of every task. It runs at a higher priority than
/// every application task, so no application task runs before all of them have been started. If a task fails to
/// initialise or to start, the firmware halts

#ifndef APP_SYSTEM_STARTUP_H_
#define APP_SYSTEM_STARTUP_H_

// Standard library
#include <stdbool.h>

/// @brief Creates the startup task
/// @return false if the kernel rejected the task
/// @warning Call this function once, before the scheduler is started
bool App_SystemStartup_Create(void);

#endif // APP_SYSTEM_STARTUP_H_
