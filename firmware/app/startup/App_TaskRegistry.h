/// @file
/// @brief Central application task table for two-phase startup and CLI inspection
///
/// To add a task: implement Init/Start/Context, add a row in App_TaskRegistry.c, and size it in Cfg_Tasks.h.

#ifndef APP_TASK_REGISTRY_H_
#define APP_TASK_REGISTRY_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Run every task's Init() in table order (aborts on first failure)
bool App_TaskRegistry_InitAll(void);

/// @brief Run every task's Start() in table order (aborts on first failure)
bool App_TaskRegistry_StartAll(void);

/// @brief Number of registered application tasks
size_t App_TaskRegistry_Count(void);

/// @brief Task name at index, or NULL if out of range
const char *App_TaskRegistry_Name(size_t index);

/// @brief Read-only task context at index, or NULL if out of range
const App_Task_Context_t *App_TaskRegistry_Context(size_t index);

#endif // APP_TASK_REGISTRY_H_
