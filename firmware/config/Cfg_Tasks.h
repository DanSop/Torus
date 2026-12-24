/// @file
/// @brief Defines the priority and the stack size of every task, so that the whole system is sized in one place
///
/// A task with a higher priority number runs first, and the highest usable priority is OSAL_PRIORITY_MAX. Stack
/// sizes are given in words of 4 bytes. The `tasks` console command shows how much of each stack has never been
/// used. Check that value before changing a stack size. The startup task must have the highest priority of the
/// tasks in this file, because the other tasks must not run before it has finished

#ifndef CFG_TASKS_H_
#define CFG_TASKS_H_

#define CFG_TASK_STARTUP_PRIORITY    4U
#define CFG_TASK_STARTUP_STACK_WORDS 1024U

#define CFG_TASK_CONSOLE_PRIORITY    2U
#define CFG_TASK_CONSOLE_STACK_WORDS 1024U

#define CFG_TASK_HEARTBEAT_PRIORITY    1U
#define CFG_TASK_HEARTBEAT_STACK_WORDS 512U

#define CFG_TASK_DEBUG_PRIORITY    1U
#define CFG_TASK_DEBUG_STACK_WORDS 512U

#endif // CFG_TASKS_H_
