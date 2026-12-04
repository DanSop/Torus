/// @file
/// @brief Defines every application task in one table and gives the startup task access to it
///
/// To add a task, give it an identifier in this file, a priority and a stack size in task_config.h, and a row in
/// task_table.c. The task module provides an init function and a run function

#ifndef TASK_TABLE_H_
#define TASK_TABLE_H_

// OS layer
#include "os.h"

// Standard library
#include <stdbool.h>

/// @brief Identifies every application task. The startup task initialises and creates the tasks in this order
typedef enum task_id
{
    TASK_CONSOLE,
    TASK_HEARTBEAT,
    TASK_COUNT,
} task_id_t;

/// @brief Function that prepares a task before it runs. It creates the OS objects of the task and initialises the
/// drivers that the task owns
/// @return false if the task could not be prepared
typedef bool (*task_init_t)(void);

/// @brief Calls the init function of a task
/// @return false if the identifier is not valid or the init function failed
bool task_table_init(task_id_t id);

/// @brief Creates a task from its table row. The task is ready to run when the function returns
/// @return false if the identifier is not valid or the kernel rejected the task
bool task_table_create(task_id_t id);

/// @brief Returns the OS object of a task, for example as the target of a task notification
/// @return NULL if the identifier is not valid
os_task_t *task_table_task(task_id_t id);

#endif // TASK_TABLE_H_
