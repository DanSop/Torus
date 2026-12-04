/// @file
/// @brief Priority and stack size of every task, kept together so the whole system is sized in one place
///
/// A higher priority number runs first; the highest usable one is OS_PRIORITY_MAX. Stack sizes are in words of
/// 4 bytes. The `tasks` console command shows how much of each stack has never been used, which is the number
/// to look at before changing a size. The tasks themselves are created from the table in task_table.c

#ifndef TASK_CONFIG_H_
#define TASK_CONFIG_H_

#define TASK_STARTUP_PRIORITY    4U
#define TASK_STARTUP_STACK_WORDS 1024U

#define TASK_CONSOLE_PRIORITY    2U
#define TASK_CONSOLE_STACK_WORDS 1024U

#define TASK_HEARTBEAT_PRIORITY    1U
#define TASK_HEARTBEAT_STACK_WORDS 512U

#endif // TASK_CONFIG_H_
