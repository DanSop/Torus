/// @file
/// @brief Provides the operating system interface of the firmware: tasks, time, mutexes and semaphores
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

#define OS_WAIT_FOREVER UINT32_MAX ///< The timeout value that blocks until the event happens

/// @brief Entry function of a task. It must never return. A task that has finished calls os_task_exit()
typedef void (*os_task_entry_t)(void *argument);

/// @brief Handler that is called on an unrecoverable kernel error. It must not return
typedef void (*os_fatal_handler_t)(void);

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

/// @brief Waits for the semaphore
/// @param[in] timeoutMs The longest time to wait, or OS_WAIT_FOREVER
/// @return false if the timeout expired first
bool os_sem_take(os_sem_t *sem, uint32_t timeoutMs);

/// @brief Signals the semaphore from a task
void os_sem_give(os_sem_t *sem);

/// @brief Signals the semaphore from an interrupt handler
/// @warning The priority of the handler must not be more urgent than the syscall limit of the kernel
void os_sem_give_from_isr(os_sem_t *sem);

#endif // OS_H_
