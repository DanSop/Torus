// Own header
#include "os.h"

// FreeRTOS kernel
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define TASK_LIST_MAX      16U
#define FATAL_MESSAGE_SIZE 96U
#define MS_PER_SECOND      1000U

static os_fatal_handler_t g_fatalHandler;
static uint32_t g_cpuClockHz;
static char g_fatalMessage[FATAL_MESSAGE_SIZE];

static _Noreturn void fatal(const char *reason)
{
    taskDISABLE_INTERRUPTS();

    if (g_fatalHandler != NULL)
    {
        g_fatalHandler(reason);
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

void os_init(os_fatal_handler_t fatalHandler, uint32_t cpuClockHz)
{
    g_fatalHandler = fatalHandler;
    g_cpuClockHz   = cpuClockHz;
}

uint32_t os_cpu_clock_hz(void)
{
    return g_cpuClockHz;
}

void os_assert_failed(const char *file, int line)
{
    snprintf(g_fatalMessage, sizeof(g_fatalMessage), "kernel assert at %s:%d", file, line);
    fatal(g_fatalMessage);
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *taskName)
{
    // The kernel calls this when a task has run past the end of its stack
    snprintf(g_fatalMessage, sizeof(g_fatalMessage), "stack overflow in task %s", taskName);
    fatal(g_fatalMessage);
}

void os_start(void)
{
    vTaskStartScheduler();

    // Only reached when the kernel could not create its own tasks
    fatal("scheduler did not start");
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

    // Deleting the calling task does not return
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

void os_delay_ms(uint32_t delayMs)
{
    vTaskDelay(pdMS_TO_TICKS(delayMs));
}

uint32_t os_time_ms(void)
{
    // Widened first so the multiplication cannot overflow at tick rates above 1 kHz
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
