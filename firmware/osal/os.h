/// @file
/// @brief Provides the operating system interface of the firmware: tasks, task notifications, time, mutexes,
/// semaphores, queues, software timers and event flags
///
/// Application code and service code use this interface and never call the kernel directly. The kernel behind the
/// interface is selected by the os_port.h and os.c files that are built. All objects are statically allocated.
/// The caller owns the storage of each object, so an object exists for the whole run time and creating one
/// cannot fail for lack of memory

#ifndef OS_H_
#define OS_H_

// Kernel-specific storage types
#include "os_port.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define OS_WAIT_FOREVER     UINT32_MAX  ///< The timeout value that blocks until the event happens
#define OS_EVENT_FLAGS_MASK 0x00FFFFFFU ///< The event flags that can be used. The kernel reserves the top 8 bits

/// @brief Entry function of a task. It must never return. A task that has finished calls os_task_exit()
typedef void (*os_task_entry_t)(void *argument);

/// @brief Handler that is called on an unrecoverable kernel error. It must not return
typedef void (*os_fatal_handler_t)(void);

/// @brief Function that is called when a software timer expires
/// @warning The callback runs in the timer task of the kernel. It must be short and it must not block
typedef void (*os_timer_callback_t)(void *argument);

/// @brief Holds everything that is needed to create one task
typedef struct os_task_def
{
    const char *name;
    os_task_entry_t entry;
    uint32_t priority; ///< A higher value runs first. The range is 0 to OS_PRIORITY_MAX
    os_stack_t *stack;
    uint32_t stackWords;
    os_task_t *task; ///< The storage in which the kernel keeps the task
} os_task_def_t;

/// @brief Describes what a task is doing
typedef enum os_task_state
{
    OS_TASK_RUNNING,
    OS_TASK_READY,
    OS_TASK_BLOCKED,
    OS_TASK_SUSPENDED,
    OS_TASK_DELETED,
    OS_TASK_UNKNOWN,
} os_task_state_t;

/// @brief Holds a snapshot of one task
typedef struct os_task_info
{
    const char *name;
    os_task_state_t state;
    uint32_t priority;
    uint32_t stackFreeWords; ///< The smallest amount of stack that has ever been left unused
} os_task_info_t;

/// @brief Holds everything that is needed to create one software timer
typedef struct os_timer_def
{
    const char *name;
    uint32_t periodMs; ///< The time until the timer expires. It must not be 0
    bool isPeriodic;   ///< A periodic timer restarts itself each time it expires
    os_timer_callback_t callback;
    void *argument;    ///< The value that is passed to the callback
    os_timer_t *timer; ///< The storage in which the kernel keeps the timer
} os_timer_def_t;

/// @brief Prepares the OS layer
/// @param[in] fatalHandler The function that is called on a failed kernel assertion or a task stack overflow
/// @param[in] cpuClockHz The frequency of the clock that drives the tick timer of the kernel
/// @warning Call this function before any other function of this module
void os_init(os_fatal_handler_t fatalHandler, uint32_t cpuClockHz);

/// @brief Starts the scheduler with the tasks that have been created so far
_Noreturn void os_start(void);

/// @brief Creates a task that is ready to run
/// @return false if the definition is not valid
bool os_task_create(const os_task_def_t *def, void *argument);

/// @brief Ends the calling task
_Noreturn void os_task_exit(void);

/// @brief Fills a list with a snapshot of every task
/// @return The number of entries written, which is at most maxCount
size_t os_task_list(os_task_info_t *list, size_t maxCount);

/// @brief Returns the short lower-case name of a task state
const char *os_task_state_name(os_task_state_t state);

/// @brief Sets notification bits of a task and wakes the task if it is waiting for a notification
/// @param[in] bits The bits to set. They are combined with the bits that are already pending
void os_task_notify(os_task_t *task, uint32_t bits);

/// @brief Sets notification bits of a task from an interrupt handler
/// @warning The priority of the handler must not be more urgent than the syscall limit of the kernel
void os_task_notify_from_isr(os_task_t *task, uint32_t bits);

/// @brief Waits until the calling task has been notified
/// @param[out] bits Receives the pending notification bits, which are then cleared. It is only written when the
/// function returns true
/// @param[in] timeoutMs The longest time to wait, or OS_WAIT_FOREVER
/// @return false if the timeout expired first
bool os_task_notify_wait(uint32_t *bits, uint32_t timeoutMs);

/// @brief Blocks the calling task for the given time
void os_delay_ms(uint32_t delayMs);

/// @brief Returns the number of milliseconds since the scheduler started. The value wraps after about 49 days
uint32_t os_time_ms(void);

/// @brief Creates a mutex. The task that holds it may lock it again
/// @return false if the kernel rejected the mutex
bool os_mutex_create(os_mutex_t *mutex);

/// @brief Waits for the mutex and takes it
/// @warning This function must not be called from an interrupt handler
void os_mutex_lock(os_mutex_t *mutex);

/// @brief Releases the mutex once for each os_mutex_lock()
void os_mutex_unlock(os_mutex_t *mutex);

/// @brief Creates a binary semaphore that is initially empty
/// @return false if the kernel rejected the semaphore
bool os_sem_create(os_sem_t *sem);

/// @brief Creates a counting semaphore
/// @param[in] maxCount The highest count that the semaphore can reach
/// @param[in] initialCount The count that the semaphore starts with
/// @return false if the kernel rejected the semaphore
bool os_sem_create_counting(os_sem_t *sem, uint32_t maxCount, uint32_t initialCount);

/// @brief Waits for the semaphore
/// @param[in] timeoutMs The longest time to wait, or OS_WAIT_FOREVER
/// @return false if the timeout expired first
bool os_sem_take(os_sem_t *sem, uint32_t timeoutMs);

/// @brief Signals the semaphore from a task
void os_sem_give(os_sem_t *sem);

/// @brief Signals the semaphore from an interrupt handler
/// @warning The priority of the handler must not be more urgent than the syscall limit of the kernel
void os_sem_give_from_isr(os_sem_t *sem);

/// @brief Creates a queue of fixed-size items. An item is copied into the queue and copied out again
/// @param[in] buffer The storage for the items. Its size must be at least itemSize * itemCount bytes
/// @return false if the kernel rejected the queue
bool os_queue_create(os_queue_t *queue, void *buffer, size_t itemSize, size_t itemCount);

/// @brief Adds an item to the back of the queue
/// @param[in] timeoutMs The longest time to wait for free space, or OS_WAIT_FOREVER
/// @return false if the queue was still full when the timeout expired
bool os_queue_send(os_queue_t *queue, const void *item, uint32_t timeoutMs);

/// @brief Adds an item to the back of the queue from an interrupt handler
/// @return false if the queue is full
/// @warning The priority of the handler must not be more urgent than the syscall limit of the kernel
bool os_queue_send_from_isr(os_queue_t *queue, const void *item);

/// @brief Takes the item at the front of the queue
/// @param[out] item Receives the item. It is only written when the function returns true
/// @param[in] timeoutMs The longest time to wait for an item, or OS_WAIT_FOREVER
/// @return false if the queue was still empty when the timeout expired
bool os_queue_receive(os_queue_t *queue, void *item, uint32_t timeoutMs);

/// @brief Creates a software timer. The timer does not run until os_timer_start() is called
/// @return false if the kernel rejected the timer
bool os_timer_create(const os_timer_def_t *def);

/// @brief Starts the timer, or restarts it if it is already running
/// @return false if the request could not be passed to the timer task
bool os_timer_start(os_timer_t *timer);

/// @brief Stops the timer
/// @return false if the request could not be passed to the timer task
bool os_timer_stop(os_timer_t *timer);

/// @brief Creates a group of event flags with all flags cleared
/// @return false if the kernel rejected the group
bool os_event_create(os_event_t *event);

/// @brief Sets event flags and wakes the tasks that are waiting for them
/// @param[in] flags The flags to set, within OS_EVENT_FLAGS_MASK
void os_event_set(os_event_t *event, uint32_t flags);

/// @brief Sets event flags from an interrupt handler. The timer task sets the flags shortly afterwards
/// @return false if the request could not be passed to the timer task
/// @warning The priority of the handler must not be more urgent than the syscall limit of the kernel
bool os_event_set_from_isr(os_event_t *event, uint32_t flags);

/// @brief Clears event flags
void os_event_clear(os_event_t *event, uint32_t flags);

/// @brief Waits for event flags and clears the flags that were waited for
/// @param[in] flags The flags to wait for, within OS_EVENT_FLAGS_MASK
/// @param[in] isAllRequired true waits until all of the flags are set. false waits until any one of them is set
/// @param[in] timeoutMs The longest time to wait, or OS_WAIT_FOREVER
/// @param[out] received Receives the flags from the requested set that were set
/// @return false if the timeout expired before the flags were set
bool os_event_wait(os_event_t *event, uint32_t flags, bool isAllRequired, uint32_t timeoutMs, uint32_t *received);

#endif // OS_H_
