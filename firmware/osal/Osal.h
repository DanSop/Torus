/// @file
/// @brief Provides the operating system interface of the firmware: tasks, task notifications, time, critical
/// sections, mutexes, semaphores, queues, software timers and event flags
///
/// Application code and service code use this interface and never call the kernel directly. The kernel behind the
/// interface is selected by the Osal_Port.h and Osal_FreeRtos.c files that are built. All objects are statically
/// allocated. The caller owns the storage of each object, so an object exists for the whole run time and creating
/// one cannot fail for lack of memory

#ifndef OSAL_H_
#define OSAL_H_

// Kernel-specific storage types
#include "Osal_Port.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define OSAL_WAIT_FOREVER     UINT32_MAX  ///< The timeout value that blocks until the event happens
#define OSAL_EVENT_FLAGS_MASK 0x00FFFFFFU ///< The event flags that can be used. The kernel reserves the top 8 bits

/// @brief Entry function of a task. It must never return. A task that has finished calls Osal_TaskExit()
typedef void (*Osal_TaskEntry_t)(void *argument);

/// @brief Handler that is called on an unrecoverable kernel error. It must not return
typedef void (*Osal_FatalHandler_t)(void);

/// @brief Function that is called when a software timer expires
/// @warning The callback runs in the timer task of the kernel. It must be short and it must not block
typedef void (*Osal_TimerCallback_t)(void *argument);

/// @brief Holds everything that is needed to create one task
typedef struct Osal_TaskDef
{
    const char *name;
    Osal_TaskEntry_t entry;
    uint32_t priority; ///< A higher value runs first. The range is 0 to OSAL_PRIORITY_MAX
    Osal_Stack_t *stack;
    uint32_t stackWords;
    Osal_Task_t *task; ///< The storage in which the kernel keeps the task
} Osal_TaskDef_t;

/// @brief Describes what a task is doing
typedef enum Osal_TaskState
{
    OSAL_TASK_RUNNING,
    OSAL_TASK_READY,
    OSAL_TASK_BLOCKED,
    OSAL_TASK_SUSPENDED,
    OSAL_TASK_DELETED,
    OSAL_TASK_UNKNOWN,
} Osal_TaskState_t;

/// @brief Holds a snapshot of one task
typedef struct Osal_TaskInfo
{
    const char *name;
    Osal_TaskState_t state;
    uint32_t priority;
    uint32_t stackFreeWords; ///< The smallest amount of stack that has ever been left unused
} Osal_TaskInfo_t;

/// @brief Holds everything that is needed to create one software timer
typedef struct Osal_TimerDef
{
    const char *name;
    uint32_t periodMs; ///< The time until the timer expires. It must be at least one tick of the kernel
    bool isPeriodic;   ///< A periodic timer restarts itself each time it expires
    Osal_TimerCallback_t callback;
    void *argument;      ///< The value that is passed to the callback
    Osal_Timer_t *timer; ///< The storage in which the kernel keeps the timer
} Osal_TimerDef_t;

/// @brief Prepares the OS layer
/// @param[in] fatalHandler The function that is called on a failed kernel assertion or a task stack overflow
/// @param[in] cpuClockHz The frequency of the clock that drives the tick timer of the kernel
/// @warning Call this function before any other function of this module
void Osal_Init(Osal_FatalHandler_t fatalHandler, uint32_t cpuClockHz);

/// @brief Starts the scheduler with the tasks that have been created so far
_Noreturn void Osal_Start(void);

/// @brief Creates a task that is ready to run
/// @return false if the definition is not valid
bool Osal_TaskCreate(const Osal_TaskDef_t *def, void *argument);

/// @brief Ends the calling task
_Noreturn void Osal_TaskExit(void);

/// @brief Reads a snapshot of one task
/// @param[out] info Receives the snapshot. It is only written when the function returns true
/// @return false if the task has not been created
bool Osal_TaskGetInfo(const Osal_Task_t *task, Osal_TaskInfo_t *info);

/// @brief Fills a list with a snapshot of the tasks that the kernel runs for itself, such as the idle task
/// @return The number of entries written, which is at most maxCount
size_t Osal_KernelTaskList(Osal_TaskInfo_t *list, size_t maxCount);

/// @brief Returns the name and the version of the kernel
const char *Osal_KernelName(void);

/// @brief Returns the short lower-case name of a task state
const char *Osal_TaskStateName(Osal_TaskState_t state);

/// @brief Sets notification bits of a task and wakes the task if it is waiting for a notification
/// @param[in] bits The bits to set. They are combined with the bits that are already pending
void Osal_TaskNotify(Osal_Task_t *task, uint32_t bits);

/// @brief Sets notification bits of a task from an interrupt handler
/// @warning The priority of the handler must not be more urgent than the syscall limit of the kernel
void Osal_TaskNotifyFromIsr(Osal_Task_t *task, uint32_t bits);

/// @brief Waits until the calling task has been notified
/// @param[out] bits Receives the pending notification bits, which are then cleared. It is only written when the
/// function returns true. It can be NULL when the bits are not needed
/// @param[in] timeoutMs The longest time to wait, or OSAL_WAIT_FOREVER
/// @return false if the timeout expired first
bool Osal_TaskNotifyWait(uint32_t *bits, uint32_t timeoutMs);

/// @brief Blocks the calling task for the given time
void Osal_DelayMs(uint32_t delayMs);

/// @brief Returns the number of milliseconds since the scheduler started. The value wraps after about 49 days
uint32_t Osal_TimeMs(void);

/// @brief Starts a critical section, in which no other task and no interrupt handler that uses this interface runs
/// @return The interrupt state to pass to Osal_CriticalExit()
/// @note Critical sections can be nested, and they can be used before the scheduler runs
/// @warning Keep the section short and do not call any other function of this module in it, except Osal_TimeMs()
uint32_t Osal_CriticalEnter(void);

/// @brief Ends a critical section
/// @param[in] state The value that the matching Osal_CriticalEnter() returned
void Osal_CriticalExit(uint32_t state);

/// @brief Creates a mutex
/// @return false if the kernel rejected the mutex
bool Osal_MutexCreate(Osal_Mutex_t *mutex);

/// @brief Waits for the mutex and takes it
/// @warning The task that holds the mutex must not lock it again, because it would wait for itself forever. This
/// function must not be called from an interrupt handler
void Osal_MutexLock(Osal_Mutex_t *mutex);

/// @brief Releases the mutex. Only the task that holds it may call this function
void Osal_MutexUnlock(Osal_Mutex_t *mutex);

/// @brief Creates a binary semaphore that is initially empty
/// @return false if the kernel rejected the semaphore
bool Osal_SemCreate(Osal_Sem_t *sem);

/// @brief Creates a counting semaphore
/// @param[in] maxCount The highest count that the semaphore can reach
/// @param[in] initialCount The count that the semaphore starts with
/// @return false if the kernel rejected the semaphore
bool Osal_SemCreateCounting(Osal_Sem_t *sem, uint32_t maxCount, uint32_t initialCount);

/// @brief Waits for the semaphore
/// @param[in] timeoutMs The longest time to wait, or OSAL_WAIT_FOREVER
/// @return false if the timeout expired first
bool Osal_SemTake(Osal_Sem_t *sem, uint32_t timeoutMs);

/// @brief Signals the semaphore from a task
void Osal_SemGive(Osal_Sem_t *sem);

/// @brief Signals the semaphore from an interrupt handler
/// @warning The priority of the handler must not be more urgent than the syscall limit of the kernel
void Osal_SemGiveFromIsr(Osal_Sem_t *sem);

/// @brief Creates a queue of fixed-size items. An item is copied into the queue and copied out again
/// @param[in] buffer The storage for the items. Its size must be at least itemSize * itemCount bytes
/// @return false if the kernel rejected the queue
bool Osal_QueueCreate(Osal_Queue_t *queue, void *buffer, size_t itemSize, size_t itemCount);

/// @brief Adds an item to the back of the queue
/// @param[in] timeoutMs The longest time to wait for free space, or OSAL_WAIT_FOREVER
/// @return false if the queue was still full when the timeout expired
bool Osal_QueueSend(Osal_Queue_t *queue, const void *item, uint32_t timeoutMs);

/// @brief Adds an item to the back of the queue from an interrupt handler
/// @return false if the queue is full
/// @warning The priority of the handler must not be more urgent than the syscall limit of the kernel
bool Osal_QueueSendFromIsr(Osal_Queue_t *queue, const void *item);

/// @brief Takes the item at the front of the queue
/// @param[out] item Receives the item. It is only written when the function returns true
/// @param[in] timeoutMs The longest time to wait for an item, or OSAL_WAIT_FOREVER
/// @return false if the queue was still empty when the timeout expired
bool Osal_QueueReceive(Osal_Queue_t *queue, void *item, uint32_t timeoutMs);

/// @brief Creates a software timer. The timer does not run until Osal_TimerStart() is called
/// @return false if the period is shorter than one tick or the kernel rejected the timer
bool Osal_TimerCreate(const Osal_TimerDef_t *def);

/// @brief Starts the timer, or restarts it if it is already running
/// @return false if the request could not be passed to the timer task
bool Osal_TimerStart(Osal_Timer_t *timer);

/// @brief Stops the timer
/// @return false if the request could not be passed to the timer task
bool Osal_TimerStop(Osal_Timer_t *timer);

/// @brief Creates a group of event flags with all flags cleared
/// @return false if the kernel rejected the group
bool Osal_EventCreate(Osal_Event_t *event);

/// @brief Sets event flags and wakes the tasks that are waiting for them
/// @param[in] flags The flags to set, within OSAL_EVENT_FLAGS_MASK
void Osal_EventSet(Osal_Event_t *event, uint32_t flags);

/// @brief Sets event flags from an interrupt handler. The timer task sets the flags shortly afterwards
/// @return false if the request could not be passed to the timer task
/// @warning The priority of the handler must not be more urgent than the syscall limit of the kernel
bool Osal_EventSetFromIsr(Osal_Event_t *event, uint32_t flags);

/// @brief Clears event flags
void Osal_EventClear(Osal_Event_t *event, uint32_t flags);

/// @brief Waits for event flags and clears the flags that were waited for
/// @param[in] flags The flags to wait for, within OSAL_EVENT_FLAGS_MASK
/// @param[in] isAllRequired true waits until all of the flags are set. false waits until any one of them is set
/// @param[in] timeoutMs The longest time to wait, or OSAL_WAIT_FOREVER
/// @param[out] received Receives the flags from the requested set that were set. It can be NULL when they are not
/// needed
/// @return false if the timeout expired before the flags were set
bool Osal_EventWait(Osal_Event_t *event, uint32_t flags, bool isAllRequired, uint32_t timeoutMs, uint32_t *received);

#endif // OSAL_H_
