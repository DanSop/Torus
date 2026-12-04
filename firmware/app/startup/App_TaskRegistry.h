/// @file
/// @brief Lists every application task with its Init and Start functions, so that the startup task can bring up all
/// of them without knowing any of them
///
/// To add a task, write its module with an Init and a Start function, add a row to the table in App_TaskRegistry.c and
/// give the task a priority and a stack size in Cfg_Tasks.h

#ifndef APP_TASK_REGISTRY_H_
#define APP_TASK_REGISTRY_H_

// Standard library
#include <stdbool.h>

/// @brief Calls the Init function of every task, in table order
/// @return false if an Init function failed. The tasks after it are not initialised
bool App_TaskRegistry_InitAll(void);

/// @brief Calls the Start function of every task, in table order
/// @return false if a Start function failed. The tasks after it are not started
bool App_TaskRegistry_StartAll(void);

#endif // APP_TASK_REGISTRY_H_
