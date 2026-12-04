/// @file
/// @brief Implements the OS interface on top of the FreeRTOS kernel

// Own header
#include "os.h"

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

#define TASK_LIST_MAX 16U
#define MS_PER_SECOND 1000U

// ---- Private variables ----

static os_fatal_handler_t g_fatalHandler;
static uint32_t g_cpuClockHz;

// ---- Private functions ----

static _Noreturn void fatal(void)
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

static os_task_state_t task_state(eTaskState state)
{
    switch (state)
    {
        case eRunning:
            return OS_TASK_RUNNING;
        case eReady:
            return OS_TASK_READY;
        case eBlocked:
            return OS_TASK_BLOCKED;
        case eSuspended:
            return OS_TASK_SUSPENDED;
        case eDeleted:
            return OS_TASK_DELETED;
        default:
            return OS_TASK_UNKNOWN;
    }
}

static TickType_t timeout_ticks(uint32_t timeoutMs)
{
    if (timeoutMs == OS_WAIT_FOREVER) return portMAX_DELAY;

    return pdMS_TO_TICKS(timeoutMs);
}

// The kernel calls this function for every expired timer. It passes the call on to the callback of that timer
static void timer_expired(TimerHandle_t handle)
{
    const os_timer_t *timer = pvTimerGetTimerID(handle);

    timer->callback(timer->argument);
}

// ---- Public functions ----

void os_init(os_fatal_handler_t fatalHandler, uint32_t cpuClockHz)
{
    g_fatalHandler = fatalHandler;
    g_cpuClockHz   = cpuClockHz;
}

uint32_t os_cpu_clock_hz(void)
{
    return g_cpuClockHz;
}

void os_assert_failed(void)
{
    fatal();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *taskName)
{
    // The kernel calls this function when a task has run past the end of its stack
    fatal();
}

void os_start(void)
{
    vTaskStartScheduler();

    // This line is only reached when the kernel could not create its own tasks
    fatal();
}

bool os_task_create(const os_task_def_t *def, void *argument)
{
    if (def->priority > OS_PRIORITY_MAX) return false;

    def->task->handle = xTaskCreateStatic(def->entry, def->name, def->stackWords, argument, (UBaseType_t)def->priority,
                                          def->stack, &def->task->control);

    return def->task->handle != NULL;
}

void os_task_exit(void)
{
    vTaskDelete(NULL);

    // The call above does not return because it deletes the calling task
    for (;;)
    {
    }
}

size_t os_task_list(os_task_info_t *list, size_t maxCount)
{
    TaskStatus_t status[TASK_LIST_MAX];
    size_t count = (size_t)uxTaskGetSystemState(status, TASK_LIST_MAX, NULL);

    if (count > maxCount)
    {
        count = maxCount;
    }

    for (size_t i = 0U; i < count; i++)
    {
        list[i].name           = status[i].pcTaskName;
        list[i].state          = task_state(status[i].eCurrentState);
        list[i].priority       = (uint32_t)status[i].uxCurrentPriority;
        list[i].stackFreeWords = (uint32_t)status[i].usStackHighWaterMark;
    }

    return count;
}

const char *os_task_state_name(os_task_state_t state)
{
    switch (state)
    {
        case OS_TASK_RUNNING:
            return "running";
        case OS_TASK_READY:
            return "ready";
        case OS_TASK_BLOCKED:
            return "blocked";
        case OS_TASK_SUSPENDED:
            return "suspended";
        case OS_TASK_DELETED:
            return "deleted";
        default:
            return "unknown";
    }
}

void os_task_notify(os_task_t *task, uint32_t bits)
{
    xTaskNotify(task->handle, bits, eSetBits);
}

void os_task_notify_from_isr(os_task_t *task, uint32_t bits)
{
    BaseType_t isHigherPriorityTaskWoken = pdFALSE;

    xTaskNotifyFromISR(task->handle, bits, eSetBits, &isHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(isHigherPriorityTaskWoken);
}

bool os_task_notify_wait(uint32_t *bits, uint32_t timeoutMs)
{
    uint32_t pending      = 0U;
    BaseType_t isNotified = xTaskNotifyWait(0U, UINT32_MAX, &pending, timeout_ticks(timeoutMs));

    if (isNotified != pdTRUE) return false;

    *bits = pending;

    return true;
}

void os_delay_ms(uint32_t delayMs)
{
    vTaskDelay(pdMS_TO_TICKS(delayMs));
}

uint32_t os_time_ms(void)
{
    // The tick count is widened first so that the multiplication cannot overflow at tick rates above 1 kHz
    uint64_t timeMs = ((uint64_t)xTaskGetTickCount() * MS_PER_SECOND) / configTICK_RATE_HZ;

    return (uint32_t)timeMs;
}

bool os_mutex_create(os_mutex_t *mutex)
{
    mutex->handle = xSemaphoreCreateRecursiveMutexStatic(&mutex->control);

    return mutex->handle != NULL;
}

void os_mutex_lock(os_mutex_t *mutex)
{
    xSemaphoreTakeRecursive(mutex->handle, portMAX_DELAY);
}

void os_mutex_unlock(os_mutex_t *mutex)
{
    xSemaphoreGiveRecursive(mutex->handle);
}

bool os_sem_create(os_sem_t *sem)
{
    sem->handle = xSemaphoreCreateBinaryStatic(&sem->control);

    return sem->handle != NULL;
}

bool os_sem_create_counting(os_sem_t *sem, uint32_t maxCount, uint32_t initialCount)
{
    sem->handle = xSemaphoreCreateCountingStatic((UBaseType_t)maxCount, (UBaseType_t)initialCount, &sem->control);

    return sem->handle != NULL;
}

bool os_sem_take(os_sem_t *sem, uint32_t timeoutMs)
{
    return xSemaphoreTake(sem->handle, timeout_ticks(timeoutMs)) == pdTRUE;
}

void os_sem_give(os_sem_t *sem)
{
    xSemaphoreGive(sem->handle);
}

void os_sem_give_from_isr(os_sem_t *sem)
{
    BaseType_t isHigherPriorityTaskWoken = pdFALSE;

    xSemaphoreGiveFromISR(sem->handle, &isHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(isHigherPriorityTaskWoken);
}

bool os_queue_create(os_queue_t *queue, void *buffer, size_t itemSize, size_t itemCount)
{
    queue->handle = xQueueCreateStatic((UBaseType_t)itemCount, (UBaseType_t)itemSize, buffer, &queue->control);

    return queue->handle != NULL;
}

bool os_queue_send(os_queue_t *queue, const void *item, uint32_t timeoutMs)
{
    BaseType_t isSent = xQueueSend(queue->handle, item, timeout_ticks(timeoutMs));

    return isSent == pdTRUE;
}

bool os_queue_send_from_isr(os_queue_t *queue, const void *item)
{
    BaseType_t isHigherPriorityTaskWoken = pdFALSE;
    BaseType_t isSent                    = xQueueSendFromISR(queue->handle, item, &isHigherPriorityTaskWoken);

    portYIELD_FROM_ISR(isHigherPriorityTaskWoken);

    return isSent == pdTRUE;
}

bool os_queue_receive(os_queue_t *queue, void *item, uint32_t timeoutMs)
{
    BaseType_t isReceived = xQueueReceive(queue->handle, item, timeout_ticks(timeoutMs));

    return isReceived == pdTRUE;
}

bool os_timer_create(const os_timer_def_t *def)
{
    BaseType_t autoReload = def->isPeriodic ? pdTRUE : pdFALSE;
    os_timer_t *timer     = def->timer;

    timer->callback = def->callback;
    timer->argument = def->argument;
    timer->handle =
        xTimerCreateStatic(def->name, pdMS_TO_TICKS(def->periodMs), autoReload, timer, timer_expired, &timer->control);

    return timer->handle != NULL;
}

bool os_timer_start(os_timer_t *timer)
{
    BaseType_t isQueued = xTimerStart(timer->handle, 0U);

    return isQueued == pdPASS;
}

bool os_timer_stop(os_timer_t *timer)
{
    BaseType_t isQueued = xTimerStop(timer->handle, 0U);

    return isQueued == pdPASS;
}

bool os_event_create(os_event_t *event)
{
    event->handle = xEventGroupCreateStatic(&event->control);

    return event->handle != NULL;
}

void os_event_set(os_event_t *event, uint32_t flags)
{
    xEventGroupSetBits(event->handle, (EventBits_t)flags);
}

bool os_event_set_from_isr(os_event_t *event, uint32_t flags)
{
    BaseType_t isHigherPriorityTaskWoken = pdFALSE;
    BaseType_t isQueued = xEventGroupSetBitsFromISR(event->handle, (EventBits_t)flags, &isHigherPriorityTaskWoken);

    portYIELD_FROM_ISR(isHigherPriorityTaskWoken);

    return isQueued == pdPASS;
}

void os_event_clear(os_event_t *event, uint32_t flags)
{
    xEventGroupClearBits(event->handle, (EventBits_t)flags);
}

bool os_event_wait(os_event_t *event, uint32_t flags, bool isAllRequired, uint32_t timeoutMs, uint32_t *received)
{
    BaseType_t waitForAll = isAllRequired ? pdTRUE : pdFALSE;
    EventBits_t setFlags =
        xEventGroupWaitBits(event->handle, (EventBits_t)flags, pdTRUE, waitForAll, timeout_ticks(timeoutMs));
    uint32_t matched = (uint32_t)setFlags & flags;
    bool isMet       = (matched != 0U);

    // When all flags are required, a timeout can still leave some of them set
    if (isAllRequired)
    {
        isMet = (matched == flags);
    }

    *received = matched;

    return isMet;
}
