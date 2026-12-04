/// @file
/// @brief Holds the table of application tasks

// Own header
#include "TaskRegistry.h"

// Task modules
#include "ConsoleTask.h"
#include "HeartbeatTask.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

#define TASK_COUNT (sizeof(g_tasks) / sizeof(g_tasks[0]))

typedef bool (*TaskFunction_t)(void);

typedef struct TaskEntry
{
    const char *name;
    TaskFunction_t init;  // Creates the OS objects and the data of the task. It must not use another task
    TaskFunction_t start; // Creates the task and connects it to its drivers and to the other tasks
} TaskEntry_t;

// ---- Private variables ----

// The console comes first so that the tasks after it can log while they start
static const TaskEntry_t g_tasks[] = {
    {
        .name  = "console",
        .init  = ConsoleTask_Init,
        .start = ConsoleTask_Start,
    },
    {
        .name  = "heartbeat",
        .init  = HeartbeatTask_Init,
        .start = HeartbeatTask_Start,
    },
};

// The name of the task whose Init or Start function failed, kept for the debugger
static const char *volatile g_failedTaskName;

// ---- Public functions ----

bool TaskRegistry_InitAll(void)
{
    for (size_t i = 0U; i < TASK_COUNT; i++)
    {
        if (!g_tasks[i].init())
        {
            g_failedTaskName = g_tasks[i].name;
            return false;
        }
    }

    return true;
}

bool TaskRegistry_StartAll(void)
{
    for (size_t i = 0U; i < TASK_COUNT; i++)
    {
        if (!g_tasks[i].start())
        {
            g_failedTaskName = g_tasks[i].name;
            return false;
        }
    }

    return true;
}
