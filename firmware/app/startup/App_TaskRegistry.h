/// @file
/// @brief Lists every application task with its Init and Start functions, so that the startup task can bring up all
/// of them without knowing any of them
///
/// To add a task, write its module with an Init, a Start and a Context function, add a row to the table in
/// App_TaskRegistry.c and give the task a priority and a stack size in Cfg_Tasks.h

#ifndef APP_TASK_REGISTRY_H_
#define APP_TASK_REGISTRY_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Calls the Init function of every task, in table order
/// @return false if an Init function failed. The tasks after it are not initialised
bool App_TaskRegistry_InitAll(void);

/// @brief Calls the Start function of every task, in table order
/// @return false if a Start function failed. The tasks after it are not started
bool App_TaskRegistry_StartAll(void);

/// @brief Returns the number of tasks in the registry
size_t App_TaskRegistry_Count(void);

/// @brief Returns the name of a task
/// @return NULL if the index is not valid
const char *App_TaskRegistry_Name(size_t index);

/// @brief Returns the context of a task, for reading its state and its telemetry
/// @return NULL if the index is not valid
const App_Task_Context_t *App_TaskRegistry_Context(size_t index);

#endif // APP_TASK_REGISTRY_H_
