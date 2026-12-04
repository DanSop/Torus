/// @file
/// @brief Defines the FreeRTOS storage types that os.h uses
///
/// This file is the only place where kernel types reach the rest of the firmware. Code outside the OS layer
/// treats these types as opaque blocks of memory and reaches the kernel through os.h

#ifndef OS_PORT_H_
#define OS_PORT_H_

// FreeRTOS kernel
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#define OS_PRIORITY_MAX (configMAX_PRIORITIES - 1U)

/// @brief Represents one word of a task stack
typedef StackType_t os_stack_t;

/// @brief Holds the storage of one task
typedef struct os_task
{
    StaticTask_t control;
    TaskHandle_t handle;
} os_task_t;

/// @brief Holds the storage of one mutex
typedef struct os_mutex
{
    StaticSemaphore_t control;
    SemaphoreHandle_t handle;
} os_mutex_t;

/// @brief Holds the storage of one semaphore
typedef struct os_sem
{
    StaticSemaphore_t control;
    SemaphoreHandle_t handle;
} os_sem_t;

#endif // OS_PORT_H_
