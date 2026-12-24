/// @file
/// @brief FreeRTOS static storage definitions for Osal.h (treat as opaque outside firmware/osal/)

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

/// @brief Task stack word type
typedef StackType_t Osal_Stack_t;

/// @brief Static task storage
typedef struct Osal_Task
{
    StaticTask_t control;
    TaskHandle_t handle;
} Osal_Task_t;

/// @brief Static mutex storage
typedef struct Osal_Mutex
{
    StaticSemaphore_t control;
    SemaphoreHandle_t handle;
} Osal_Mutex_t;

/// @brief Static semaphore storage
typedef struct Osal_Sem
{
    StaticSemaphore_t control;
    SemaphoreHandle_t handle;
} Osal_Sem_t;

/// @brief Static queue control block (item buffer is caller-owned)
typedef struct Osal_Queue
{
    StaticQueue_t control;
    QueueHandle_t handle;
} Osal_Queue_t;

/// @brief Static software timer storage
typedef struct Osal_Timer
{
    StaticTimer_t control;
    TimerHandle_t handle;
    void (*callback)(void *argument);
    void *argument;
} Osal_Timer_t;

/// @brief Static event group storage
typedef struct Osal_Event
{
    StaticEventGroup_t control;
    EventGroupHandle_t handle;
} Osal_Event_t;

#endif // OSAL_PORT_H_
