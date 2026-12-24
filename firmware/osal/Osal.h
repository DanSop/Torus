/// @file
/// @brief Static-allocation OS abstraction layer (tasks, notifications, critical sections, sync primitives, timers)
///
/// All objects are caller-owned and statically backed by Osal_Port.h; creation never allocates from a heap.
/// Code outside firmware/osal/ must go through this interface rather than calling the kernel directly.

#ifndef OSAL_H_
#define OSAL_H_

// Kernel-specific storage types
#include "Osal_Port.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define OSAL_WAIT_FOREVER     UINT32_MAX  ///< Infinite wait timeout
#define OSAL_EVENT_FLAGS_MASK 0x00FFFFFFU ///< Usable event flag bits (top 8 bits reserved by FreeRTOS)

/// @brief Task entry point (must not return; terminate via Osal_TaskExit())
typedef void (*Osal_TaskEntry_t)(void *argument);

/// @brief Unrecoverable kernel fault handler (must not return)
typedef void (*Osal_FatalHandler_t)(void);

/// @brief Software timer callback
/// @warning Runs in the RTOS timer daemon task; keep short and non-blocking
typedef void (*Osal_TimerCallback_t)(void *argument);

/// @brief Static task creation descriptor
typedef struct Osal_TaskDef
{
    const char *name;
    Osal_TaskEntry_t entry;
    uint32_t priority; ///< 0..OSAL_PRIORITY_MAX (higher value = higher priority)
    Osal_Stack_t *stack;
    uint32_t stackWords;
    Osal_Task_t *task; ///< Caller-owned TCB storage
} Osal_TaskDef_t;

/// @brief Kernel task scheduler state
typedef enum Osal_TaskState
{
    OSAL_TASK_RUNNING,
    OSAL_TASK_READY,
    OSAL_TASK_BLOCKED,
    OSAL_TASK_SUSPENDED,
    OSAL_TASK_DELETED,
    OSAL_TASK_UNKNOWN,
} Osal_TaskState_t;

/// @brief Task runtime snapshot
typedef struct Osal_TaskInfo
{
    const char *name;
    Osal_TaskState_t state;
    uint32_t priority;
    uint32_t stackFreeWords; ///< Stack high-water mark (minimum remaining words)
} Osal_TaskInfo_t;

/// @brief Static software timer creation descriptor
typedef struct Osal_TimerDef
{
    const char *name;
    uint32_t periodMs; ///< Expiration period in ms (must round to >= 1 kernel tick)
    bool isPeriodic;   ///< Auto-reload when true, one-shot when false
    Osal_TimerCallback_t callback;
    void *argument;
    Osal_Timer_t *timer; ///< Caller-owned timer storage
} Osal_TimerDef_t;

/// @brief Initialize OSAL state before creating any objects or starting the scheduler
/// @param[in] fatalHandler Invoked on failed kernel assert or stack overflow
/// @param[in] cpuClockHz Core clock feeding the RTOS tick timer
void Osal_Init(Osal_FatalHandler_t fatalHandler, uint32_t cpuClockHz);

/// @brief Start the RTOS scheduler (does not return)
_Noreturn void Osal_Start(void);

/// @brief Create a statically backed task
/// @return false if parameters are invalid or creation failed
bool Osal_TaskCreate(const Osal_TaskDef_t *def, void *argument);

/// @brief Delete the calling task (does not return)
_Noreturn void Osal_TaskExit(void);

/// @brief Query runtime info for a task
/// @param[out] info Written only on true return
/// @return false if the task has not been created
bool Osal_TaskGetInfo(const Osal_Task_t *task, Osal_TaskInfo_t *info);

/// @brief Query runtime info for kernel-owned tasks (idle, timer daemon)
/// @return Number of entries written (up to maxCount)
size_t Osal_KernelTaskList(Osal_TaskInfo_t *list, size_t maxCount);

/// @brief Kernel name and version string
const char *Osal_KernelName(void);

/// @brief Lower-case display name for a task state
const char *Osal_TaskStateName(Osal_TaskState_t state);

/// @brief OR notification bits into a task and wake it if waiting
void Osal_TaskNotify(Osal_Task_t *task, uint32_t bits);

/// @brief ISR-safe variant of Osal_TaskNotify()
/// @warning Caller ISR priority must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
void Osal_TaskNotifyFromIsr(Osal_Task_t *task, uint32_t bits);

/// @brief Wait for any notification bits and clear all pending bits on wakeup
/// @param[out] bits Optional; written only on true return
/// @param[in] timeoutMs Timeout in ms, or OSAL_WAIT_FOREVER
/// @return false on timeout
bool Osal_TaskNotifyWait(uint32_t *bits, uint32_t timeoutMs);

/// @brief Block the calling task for delayMs milliseconds
void Osal_DelayMs(uint32_t delayMs);

/// @brief Milliseconds since scheduler start (wraps every ~49.7 days)
uint32_t Osal_TimeMs(void);

/// @brief Mask RTOS-aware interrupts and return previous interrupt mask state
/// @note Nestable and safe to call before Osal_Start()
/// @warning Keep brief; do not call OSAL functions inside except Osal_TimeMs()
uint32_t Osal_CriticalEnter(void);

/// @brief Restore interrupt mask state returned by Osal_CriticalEnter()
void Osal_CriticalExit(uint32_t state);

/// @brief Create a non-recursive mutex
/// @return false on kernel error
bool Osal_MutexCreate(Osal_Mutex_t *mutex);

/// @brief Acquire a mutex (blocks indefinitely)
/// @warning Non-recursive (re-locking deadlocks); task context only
void Osal_MutexLock(Osal_Mutex_t *mutex);

/// @brief Release a mutex (owner task only)
void Osal_MutexUnlock(Osal_Mutex_t *mutex);

/// @brief Create an initially empty binary semaphore
/// @return false on kernel error
bool Osal_SemCreate(Osal_Sem_t *sem);

/// @brief Create a counting semaphore
/// @return false on kernel error
bool Osal_SemCreateCounting(Osal_Sem_t *sem, uint32_t maxCount, uint32_t initialCount);

/// @brief Take a semaphore
/// @param[in] timeoutMs Timeout in ms, or OSAL_WAIT_FOREVER
/// @return false on timeout
bool Osal_SemTake(Osal_Sem_t *sem, uint32_t timeoutMs);

/// @brief Give a semaphore from task context
void Osal_SemGive(Osal_Sem_t *sem);

/// @brief Give a semaphore from ISR context
/// @warning Caller ISR priority must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
void Osal_SemGiveFromIsr(Osal_Sem_t *sem);

/// @brief Create a fixed-size copy queue
/// @param[in] buffer Caller-owned storage of at least itemSize * itemCount bytes
/// @return false on kernel error
bool Osal_QueueCreate(Osal_Queue_t *queue, void *buffer, size_t itemSize, size_t itemCount);

/// @brief Enqueue an item to the back of the queue
/// @param[in] timeoutMs Timeout in ms, or OSAL_WAIT_FOREVER
/// @return false on timeout
bool Osal_QueueSend(Osal_Queue_t *queue, const void *item, uint32_t timeoutMs);

/// @brief Enqueue an item from ISR context
/// @return false if full
/// @warning Caller ISR priority must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
bool Osal_QueueSendFromIsr(Osal_Queue_t *queue, const void *item);

/// @brief Dequeue the front item
/// @param[out] item Written only on true return
/// @param[in] timeoutMs Timeout in ms, or OSAL_WAIT_FOREVER
/// @return false on timeout
bool Osal_QueueReceive(Osal_Queue_t *queue, void *item, uint32_t timeoutMs);

/// @brief Create a stopped software timer (start with Osal_TimerStart())
/// @return false if periodMs < 1 tick or kernel rejected the timer
bool Osal_TimerCreate(const Osal_TimerDef_t *def);

/// @brief Start or reset a software timer (non-blocking daemon enqueue)
/// @return false if the timer command queue is full
bool Osal_TimerStart(Osal_Timer_t *timer);

/// @brief Stop a software timer (non-blocking daemon enqueue)
/// @return false if the timer command queue is full
bool Osal_TimerStop(Osal_Timer_t *timer);

/// @brief Create an event group with all flags cleared
/// @return false on kernel error
bool Osal_EventCreate(Osal_Event_t *event);

/// @brief Set event flags (within OSAL_EVENT_FLAGS_MASK)
void Osal_EventSet(Osal_Event_t *event, uint32_t flags);

/// @brief Set event flags from ISR context (deferred via timer daemon)
/// @return false if the timer command queue is full
/// @warning Caller ISR priority must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
bool Osal_EventSetFromIsr(Osal_Event_t *event, uint32_t flags);

/// @brief Clear event flags
void Osal_EventClear(Osal_Event_t *event, uint32_t flags);

/// @brief Wait for event flags and auto-clear the matched bits
/// @param[in] flags Bitmask within OSAL_EVENT_FLAGS_MASK
/// @param[in] isAllRequired true = wait for all bits, false = wait for any bit
/// @param[in] timeoutMs Timeout in ms, or OSAL_WAIT_FOREVER
/// @param[out] received Optional; receives matched bits
/// @return false on timeout
bool Osal_EventWait(Osal_Event_t *event, uint32_t flags, bool isAllRequired, uint32_t timeoutMs, uint32_t *received);

#endif // OSAL_H_
