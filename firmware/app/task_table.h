/// @file
/// @brief Defines every task of the firmware in one table and creates the tasks on request
///
/// To add a task, give it an identifier in this file, a priority and a stack size in task_config.h, and a row in
/// task_table.c

#ifndef TASK_TABLE_H_
#define TASK_TABLE_H_

// OS layer
#include "os.h"

// Standard library
#include <stdbool.h>

/// @brief Identifies every task in the firmware
typedef enum task_id
{
    TASK_STARTUP,
    TASK_CONSOLE,
    TASK_HEARTBEAT,
    TASK_COUNT,
} task_id_t;

/// @brief Creates one task from its table row. The task is ready to run when the function returns
/// @return false if the kernel rejected the task
/// @warning Call this function only once for each task
bool task_table_start(task_id_t id);

/// @brief Returns the OS object of a task, for example as the target of a task notification
/// @return NULL if the identifier is not valid
os_task_t *task_table_task(task_id_t id);

#endif // TASK_TABLE_H_
