/// @file
/// @brief Defines the FreeRTOS storage types that Osal.h uses
///
/// This file is the only place where kernel types reach the rest of the firmware. Code outside the OS layer
/// treats these types as opaque blocks of memory and reaches the kernel through Osal.h

#ifndef OSAL_PORT_H_
#define OSAL_PORT_H_

// FreeRTOS kernel
#include "FreeRTOS.h"
#include "event_groups.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#include "timers.h"

#define OSAL_PRIORITY_MAX (configMAX_PRIORITIES - 1U)

/// @brief Represents one word of a task stack
typedef StackType_t Osal_Stack_t;

/// @brief Holds the storage of one task
typedef struct Osal_Task
{
    StaticTask_t control;
    TaskHandle_t handle;
} Osal_Task_t;

/// @brief Holds the storage of one mutex
typedef struct Osal_Mutex
{
    StaticSemaphore_t control;
    SemaphoreHandle_t handle;
} Osal_Mutex_t;

/// @brief Holds the storage of one semaphore
typedef struct Osal_Sem
{
    StaticSemaphore_t control;
    SemaphoreHandle_t handle;
} Osal_Sem_t;

/// @brief Holds the storage of one queue. The items are stored in a buffer that the caller provides
typedef struct Osal_Queue
{
    StaticQueue_t control;
    QueueHandle_t handle;
} Osal_Queue_t;

/// @brief Holds the storage of one software timer
typedef struct Osal_Timer
{
    StaticTimer_t control;
    TimerHandle_t handle;
    void (*callback)(void *argument);
    void *argument;
} Osal_Timer_t;

/// @brief Holds the storage of one group of event flags
typedef struct Osal_Event
{
    StaticEventGroup_t control;
    EventGroupHandle_t handle;
} Osal_Event_t;

#endif // OSAL_PORT_H_
