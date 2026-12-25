/// @file
/// @brief Task priorities and stack sizes (4-byte words)
///
/// Priorities range from 0 to OSAL_PRIORITY_MAX. CFG_TASK_STARTUP_PRIORITY must outrank all other application tasks
/// so none run before InitAll()/StartAll() finish. Check stack headroom via the `tasks` CLI command before shrinking

#ifndef CFG_TASKS_H_
#define CFG_TASKS_H_

#define CFG_TASK_STARTUP_PRIORITY   4U
#define CFG_TASK_CONSOLE_PRIORITY   2U
#define CFG_TASK_HEARTBEAT_PRIORITY 1U
#define CFG_TASK_DEBUG_PRIORITY     1U

#define CFG_TASK_STARTUP_STACK_WORDS   1024U
#define CFG_TASK_CONSOLE_STACK_WORDS   1024U
#define CFG_TASK_HEARTBEAT_STACK_WORDS 512U
#define CFG_TASK_DEBUG_STACK_WORDS     512U

#endif // CFG_TASKS_H_
