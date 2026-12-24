/// @file
/// @brief Implements the OS interface on top of the FreeRTOS kernel

// Own header
#include "Osal.h"

// FreeRTOS kernel
#include "FreeRTOS.h"
#include "event_groups.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#include "timers.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MS_PER_SECOND 1000U
#define KERNEL_NAME   "FreeRTOS " tskKERNEL_VERSION_NUMBER

// ---- Private variables ----

static Osal_FatalHandler_t g_fatalHandler;
static uint32_t g_cpuClockHz;

// ---- Private functions ----

static _Noreturn void Fatal(void)
{
    taskDISABLE_INTERRUPTS();

    if (g_fatalHandler != NULL)
    {
        g_fatalHandler();
    }

    for (;;)
    {
    }
}

static Osal_TaskState_t TaskState(eTaskState state)
{
    switch (state)
    {
        case eRunning:
            return OSAL_TASK_RUNNING;
        case eReady:
            return OSAL_TASK_READY;
        case eBlocked:
            return OSAL_TASK_BLOCKED;
        case eSuspended:
            return OSAL_TASK_SUSPENDED;
        case eDeleted:
            return OSAL_TASK_DELETED;
        default:
            return OSAL_TASK_UNKNOWN;
    }
}

static TickType_t TimeoutTicks(uint32_t timeoutMs)
{
    if (timeoutMs == OSAL_WAIT_FOREVER) return portMAX_DELAY;

    return pdMS_TO_TICKS(timeoutMs);
}

static void FillInfo(const TaskStatus_t *status, Osal_TaskInfo_t *info)
{
    info->name           = status->pcTaskName;
    info->state          = TaskState(status->eCurrentState);
    info->priority       = (uint32_t)status->uxCurrentPriority;
    info->stackFreeWords = (uint32_t)status->usStackHighWaterMark;
}

// The kernel calls this function for every expired timer. It passes the call on to the callback of that timer
static void TimerExpired(TimerHandle_t handle)
{
    const Osal_Timer_t *timer = pvTimerGetTimerID(handle);

    timer->callback(timer->argument);
}

// ---- Public functions ----

void Osal_Init(Osal_FatalHandler_t fatalHandler, uint32_t cpuClockHz)
{
    g_fatalHandler = fatalHandler;
    g_cpuClockHz   = cpuClockHz;
}

uint32_t Osal_CpuClockHz(void)
{
    return g_cpuClockHz;
}

void Osal_AssertFailed(void)
{
    Fatal();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *taskName)
{
    // The kernel calls this function when a task has run past the end of its stack
    Fatal();
}

void Osal_Start(void)
{
    vTaskStartScheduler();

    // This line is only reached when the kernel could not create its own tasks
    Fatal();
}

bool Osal_TaskCreate(const Osal_TaskDef_t *def, void *argument)
{
    if (def->priority > OSAL_PRIORITY_MAX) return false;

    def->task->handle = xTaskCreateStatic(def->entry, def->name, def->stackWords, argument, (UBaseType_t)def->priority,
                                          def->stack, &def->task->control);

    return def->task->handle != NULL;
}

void Osal_TaskExit(void)
{
    vTaskDelete(NULL);

    // The call above does not return because it deletes the calling task
    for (;;)
    {
    }
}

bool Osal_TaskGetInfo(const Osal_Task_t *task, Osal_TaskInfo_t *info)
{
    TaskStatus_t status = {0};

    if (task->handle == NULL) return false;

    vTaskGetInfo(task->handle, &status, pdTRUE, eInvalid);
    FillInfo(&status, info);

    return true;
}

size_t Osal_KernelTaskList(Osal_TaskInfo_t *list, size_t maxCount)
{
    const TaskHandle_t handles[] = {
        xTaskGetIdleTaskHandle(),
#if configUSE_TIMERS
        xTimerGetTimerDaemonTaskHandle(),
#endif
    };
    const size_t handleCount = sizeof(handles) / sizeof(handles[0]);
    TaskStatus_t status      = {0};
    size_t count             = 0U;

    for (size_t i = 0U; (i < handleCount) && (count < maxCount); i++)
    {
        vTaskGetInfo(handles[i], &status, pdTRUE, eInvalid);
        FillInfo(&status, &list[count]);
        count++;
    }

    return count;
}

const char *Osal_KernelName(void)
{
    return KERNEL_NAME;
}

const char *Osal_TaskStateName(Osal_TaskState_t state)
{
    switch (state)
    {
        case OSAL_TASK_RUNNING:
            return "running";
        case OSAL_TASK_READY:
            return "ready";
        case OSAL_TASK_BLOCKED:
            return "blocked";
        case OSAL_TASK_SUSPENDED:
            return "suspended";
        case OSAL_TASK_DELETED:
            return "deleted";
        default:
            return "unknown";
    }
}

void Osal_TaskNotify(Osal_Task_t *task, uint32_t bits)
{
    xTaskNotify(task->handle, bits, eSetBits);
}

void Osal_TaskNotifyFromIsr(Osal_Task_t *task, uint32_t bits)
{
    BaseType_t isHigherPriorityTaskWoken = pdFALSE;

    xTaskNotifyFromISR(task->handle, bits, eSetBits, &isHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(isHigherPriorityTaskWoken);
}

bool Osal_TaskNotifyWait(uint32_t *bits, uint32_t timeoutMs)
{
    uint32_t pending      = 0U;
    BaseType_t isNotified = xTaskNotifyWait(0U, UINT32_MAX, &pending, TimeoutTicks(timeoutMs));

    if (isNotified != pdTRUE) return false;

    if (bits != NULL)
    {
        *bits = pending;
    }

    return true;
}

void Osal_DelayMs(uint32_t delayMs)
{
    vTaskDelay(pdMS_TO_TICKS(delayMs));
}

uint32_t Osal_TimeMs(void)
{
    // The tick count is widened first so that the multiplication cannot overflow at tick rates above 1 kHz
    uint64_t timeMs = ((uint64_t)xTaskGetTickCount() * MS_PER_SECOND) / configTICK_RATE_HZ;

    return (uint32_t)timeMs;
}

uint32_t Osal_CriticalEnter(void)
{
    // NOTE: taskENTER_CRITICAL() would leave the interrupts masked when it is used before the scheduler runs. This
    // variant restores the previous state and is also valid in a task
    return (uint32_t)taskENTER_CRITICAL_FROM_ISR();
}

void Osal_CriticalExit(uint32_t state)
{
    taskEXIT_CRITICAL_FROM_ISR(state);
}

bool Osal_MutexCreate(Osal_Mutex_t *mutex)
{
    mutex->handle = xSemaphoreCreateMutexStatic(&mutex->control);

    return mutex->handle != NULL;
}

void Osal_MutexLock(Osal_Mutex_t *mutex)
{
    xSemaphoreTake(mutex->handle, portMAX_DELAY);
}

void Osal_MutexUnlock(Osal_Mutex_t *mutex)
{
    xSemaphoreGive(mutex->handle);
}

bool Osal_SemCreate(Osal_Sem_t *sem)
{
    sem->handle = xSemaphoreCreateBinaryStatic(&sem->control);

    return sem->handle != NULL;
}

bool Osal_SemCreateCounting(Osal_Sem_t *sem, uint32_t maxCount, uint32_t initialCount)
{
    sem->handle = xSemaphoreCreateCountingStatic((UBaseType_t)maxCount, (UBaseType_t)initialCount, &sem->control);

    return sem->handle != NULL;
}

bool Osal_SemTake(Osal_Sem_t *sem, uint32_t timeoutMs)
{
    return xSemaphoreTake(sem->handle, TimeoutTicks(timeoutMs)) == pdTRUE;
}

void Osal_SemGive(Osal_Sem_t *sem)
{
    xSemaphoreGive(sem->handle);
}

void Osal_SemGiveFromIsr(Osal_Sem_t *sem)
{
    BaseType_t isHigherPriorityTaskWoken = pdFALSE;

    xSemaphoreGiveFromISR(sem->handle, &isHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(isHigherPriorityTaskWoken);
}

bool Osal_QueueCreate(Osal_Queue_t *queue, void *buffer, size_t itemSize, size_t itemCount)
{
    queue->handle = xQueueCreateStatic((UBaseType_t)itemCount, (UBaseType_t)itemSize, buffer, &queue->control);

    return queue->handle != NULL;
}

bool Osal_QueueSend(Osal_Queue_t *queue, const void *item, uint32_t timeoutMs)
{
    BaseType_t isSent = xQueueSend(queue->handle, item, TimeoutTicks(timeoutMs));

    return isSent == pdTRUE;
}

bool Osal_QueueSendFromIsr(Osal_Queue_t *queue, const void *item)
{
    BaseType_t isHigherPriorityTaskWoken = pdFALSE;
    BaseType_t isSent                    = xQueueSendFromISR(queue->handle, item, &isHigherPriorityTaskWoken);

    portYIELD_FROM_ISR(isHigherPriorityTaskWoken);

    return isSent == pdTRUE;
}

bool Osal_QueueReceive(Osal_Queue_t *queue, void *item, uint32_t timeoutMs)
{
    BaseType_t isReceived = xQueueReceive(queue->handle, item, TimeoutTicks(timeoutMs));

    return isReceived == pdTRUE;
}

bool Osal_TimerCreate(const Osal_TimerDef_t *def)
{
    BaseType_t autoReload = def->isPeriodic ? pdTRUE : pdFALSE;
    TickType_t period     = pdMS_TO_TICKS(def->periodMs);
    Osal_Timer_t *timer   = def->timer;

    // The kernel stops the firmware with an assertion when the period is 0 ticks
    if (period == 0U) return false;

    timer->callback = def->callback;
    timer->argument = def->argument;
    timer->handle   = xTimerCreateStatic(def->name, period, autoReload, timer, TimerExpired, &timer->control);

    return timer->handle != NULL;
}

bool Osal_TimerStart(Osal_Timer_t *timer)
{
    BaseType_t isQueued = xTimerStart(timer->handle, 0U);

    return isQueued == pdPASS;
}

bool Osal_TimerStop(Osal_Timer_t *timer)
{
    BaseType_t isQueued = xTimerStop(timer->handle, 0U);

    return isQueued == pdPASS;
}

bool Osal_EventCreate(Osal_Event_t *event)
{
    event->handle = xEventGroupCreateStatic(&event->control);

    return event->handle != NULL;
}

void Osal_EventSet(Osal_Event_t *event, uint32_t flags)
{
    xEventGroupSetBits(event->handle, (EventBits_t)flags);
}

bool Osal_EventSetFromIsr(Osal_Event_t *event, uint32_t flags)
{
    BaseType_t isHigherPriorityTaskWoken = pdFALSE;
    BaseType_t isQueued = xEventGroupSetBitsFromISR(event->handle, (EventBits_t)flags, &isHigherPriorityTaskWoken);

    portYIELD_FROM_ISR(isHigherPriorityTaskWoken);

    return isQueued == pdPASS;
}

void Osal_EventClear(Osal_Event_t *event, uint32_t flags)
{
    xEventGroupClearBits(event->handle, (EventBits_t)flags);
}

bool Osal_EventWait(Osal_Event_t *event, uint32_t flags, bool isAllRequired, uint32_t timeoutMs, uint32_t *received)
{
    BaseType_t waitForAll = isAllRequired ? pdTRUE : pdFALSE;
    EventBits_t setFlags =
        xEventGroupWaitBits(event->handle, (EventBits_t)flags, pdTRUE, waitForAll, TimeoutTicks(timeoutMs));
    uint32_t matched = (uint32_t)setFlags & flags;
    bool isMet       = (matched != 0U);

    // When all flags are required, a timeout can still leave some of them set
    if (isAllRequired)
    {
        isMet = (matched == flags);
    }

    if (received != NULL)
    {
        *received = matched;
    }

    return isMet;
}
