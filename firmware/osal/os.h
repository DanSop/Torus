/// @file
/// @brief The operating system as the firmware sees it: tasks, time, mutexes and semaphores
///
/// Application and service code uses this interface and never the kernel's own. The kernel behind it is chosen
/// by which os_port.h and os.c are built. Everything is statically allocated: the caller owns the storage of
/// each object, so an object exists for the whole run time and creating one cannot run out of memory

#ifndef OS_H_
#define OS_H_

// Kernel-specific storage types
#include "os_port.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define OS_WAIT_FOREVER UINT32_MAX ///< Timeout value that blocks until the event happens

/// @brief Body of a task. It must never return; a task that is done calls os_task_exit()
typedef void (*os_task_entry_t)(void *argument);

/// @brief Receives the reason for an unrecoverable kernel error and must not return
typedef void (*os_fatal_handler_t)(const char *reason);

/// @brief Everything needed to create one task
typedef struct os_task_def
{
    const char *name;
    os_task_entry_t entry;
    uint32_t priority; ///< Higher runs first, 0 to OS_PRIORITY_MAX
    os_stack_t *stack;
    uint32_t stackWords;
    os_task_t *task; ///< Storage the kernel keeps the task in
} os_task_def_t;

/// @brief What a task is doing
typedef enum os_task_state
{
    OS_TASK_RUNNING,
    OS_TASK_READY,
    OS_TASK_BLOCKED,
    OS_TASK_SUSPENDED,
    OS_TASK_DELETED,
    OS_TASK_UNKNOWN,
} os_task_state_t;

/// @brief Snapshot of one task
typedef struct os_task_info
{
    const char *name;
    os_task_state_t state;
    uint32_t priority;
    uint32_t stackFreeWords; ///< Smallest amount of stack that has ever been left unused
} os_task_info_t;

/// @brief Prepares the OS layer
/// @param[in] fatalHandler Called on a failed kernel assertion or a task stack overflow
/// @param[in] cpuClockHz Clock the kernel's tick timer runs from
/// @warning Call before any other function of this module
void os_init(os_fatal_handler_t fatalHandler, uint32_t cpuClockHz);

/// @brief Starts the scheduler with the tasks created so far
_Noreturn void os_start(void);

/// @brief Creates a task that is ready to run
/// @return false when the definition is not valid
bool os_task_create(const os_task_def_t *def, void *argument);

/// @brief Ends the calling task
_Noreturn void os_task_exit(void);

/// @brief Fills a list with a snapshot of every task
/// @return Number of entries written, at most maxCount
size_t os_task_list(os_task_info_t *list, size_t maxCount);

/// @brief Short lower-case name of a task state
const char *os_task_state_name(os_task_state_t state);

/// @brief Blocks the calling task
void os_delay_ms(uint32_t delayMs);

/// @brief Milliseconds since the scheduler started. Wraps after about 49 days
uint32_t os_time_ms(void);

/// @brief Creates a mutex. The task that holds it may lock it again
/// @return false when the kernel rejected it
bool os_mutex_create(os_mutex_t *mutex);

/// @brief Waits for the mutex and takes it
/// @warning Never from an interrupt handler
void os_mutex_lock(os_mutex_t *mutex);

/// @brief Releases the mutex once for each os_mutex_lock()
void os_mutex_unlock(os_mutex_t *mutex);

/// @brief Creates a binary semaphore, initially empty
/// @return false when the kernel rejected it
bool os_sem_create(os_sem_t *sem);

/// @brief Waits for the semaphore
/// @param[in] timeoutMs Longest wait, or OS_WAIT_FOREVER
/// @return false when the timeout ran out first
bool os_sem_take(os_sem_t *sem, uint32_t timeoutMs);

/// @brief Signals the semaphore from a task
void os_sem_give(os_sem_t *sem);

/// @brief Signals the semaphore from an interrupt handler
/// @warning The handler's priority must not be more urgent than the kernel's syscall limit
void os_sem_give_from_isr(os_sem_t *sem);

#endif // OS_H_
