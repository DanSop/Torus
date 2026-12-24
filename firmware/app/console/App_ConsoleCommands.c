/// @file
/// @brief Implements the console commands and the command table

// Own header
#include "App_ConsoleCommands.h"

// Application
#include "App_Task.h"
#include "App_TaskRegistry.h"

// Services
#include "Srv_Cli.h"
#include "Srv_Log.h"
#include "Srv_Version.h"

// OS layer
#include "Osal.h"

// Board support
#include "Bsp_Mcu.h"

// Standard library
#include <stddef.h>
#include <stdint.h>

#define KERNEL_TASK_MAX   4U
#define TEXT_CLEAR_SCREEN "\x1b[2J\x1b[H"
#define RESET_DELAY_MS    100U // This delay lets the last message leave the UART before the reset
#define MS_PER_SECOND     1000U
#define SECONDS_PER_MIN   60U
#define MINUTES_PER_HOUR  60U
#define HOURS_PER_DAY     24U
#define HZ_PER_MHZ        1000000U

// ---- Private functions ----

static Srv_Cli_Status_t RunVersion(int argc, char *argv[])
{
    const Srv_Version_Info_t *version = Srv_Version_Get();

    if (argc != 1) return SRV_CLI_STATUS_USAGE;

    Srv_Cli_Printf("%s\n", version->name);
    Srv_Cli_Printf("board     %s\n", version->board);
    Srv_Cli_Printf("branch    %s\n", version->gitBranch);
    Srv_Cli_Printf("commit    %s %s\n", version->gitHash, version->commitDate);
    Srv_Cli_Printf("compiler  %s\n", version->compiler);
    Srv_Cli_Printf("cpu       %lu MHz\n", (unsigned long)(Bsp_Mcu_ClockHz() / HZ_PER_MHZ));

    return SRV_CLI_STATUS_OK;
}

static Srv_Cli_Status_t RunUptime(int argc, char *argv[])
{
    uint32_t nowMs   = Osal_TimeMs();
    uint32_t seconds = nowMs / MS_PER_SECOND;
    uint32_t minutes = seconds / SECONDS_PER_MIN;
    uint32_t hours   = minutes / MINUTES_PER_HOUR;

    if (argc != 1) return SRV_CLI_STATUS_USAGE;

    Srv_Cli_Printf("up %lud %02lu:%02lu:%02lu.%03lu\n", (unsigned long)(hours / HOURS_PER_DAY),
                   (unsigned long)(hours % HOURS_PER_DAY), (unsigned long)(minutes % MINUTES_PER_HOUR),
                   (unsigned long)(seconds % SECONDS_PER_MIN), (unsigned long)(nowMs % MS_PER_SECOND));

    return SRV_CLI_STATUS_OK;
}

// Prints one task of the registry: its lifecycle state and telemetry, and its kernel state if it has been created
static void PrintTask(const char *name, const App_Task_Context_t *context)
{
    Osal_TaskInfo_t info  = {0};
    uint32_t lastActiveMs = context->lastActiveMs;

    Srv_Cli_Printf("%-12s %-12s ", name, App_Task_StateName(context->state));

    if (Osal_TaskGetInfo(&context->task, &info))
    {
        Srv_Cli_Printf("%-10s %4lu %10lu ", Osal_TaskStateName(info.state), (unsigned long)info.priority,
                       (unsigned long)info.stackFreeWords);
    }
    else
    {
        Srv_Cli_Printf("%-10s %4s %10s ", "-", "-", "-");
    }

    Srv_Cli_Printf("%8lu %6lu %7lu.%03lu\n", (unsigned long)context->runCount, (unsigned long)context->errorCount,
                   (unsigned long)(lastActiveMs / MS_PER_SECOND), (unsigned long)(lastActiveMs % MS_PER_SECOND));
}

static Srv_Cli_Status_t RunTasks(int argc, char *argv[])
{
    Osal_TaskInfo_t kernelTasks[KERNEL_TASK_MAX];
    size_t kernelCount = 0U;

    if (argc != 1) return SRV_CLI_STATUS_USAGE;

    Srv_Cli_Printf("%-12s %-12s %-10s %4s %10s %8s %6s %11s\n", "name", "lifecycle", "kernel", "prio", "stack free",
                   "runs", "errors", "last active");

    for (size_t i = 0U; i < App_TaskRegistry_Count(); i++)
    {
        PrintTask(App_TaskRegistry_Name(i), App_TaskRegistry_Context(i));
    }

    // The tasks that the kernel runs for itself have no context, so only their kernel state is shown
    kernelCount = Osal_KernelTaskList(kernelTasks, KERNEL_TASK_MAX);
    for (size_t i = 0U; i < kernelCount; i++)
    {
        Srv_Cli_Printf("%-12s %-12s %-10s %4lu %10lu\n", kernelTasks[i].name, "-",
                       Osal_TaskStateName(kernelTasks[i].state), (unsigned long)kernelTasks[i].priority,
                       (unsigned long)kernelTasks[i].stackFreeWords);
    }

    return SRV_CLI_STATUS_OK;
}

static Srv_Cli_Status_t RunClear(int argc, char *argv[])
{
    if (argc != 1) return SRV_CLI_STATUS_USAGE;

    Srv_Cli_Printf("%s", TEXT_CLEAR_SCREEN);

    return SRV_CLI_STATUS_OK;
}

static Srv_Cli_Status_t RunLog(int argc, char *argv[])
{
    Srv_Log_Level_t level = SRV_LOG_LEVEL_INFO;

    if (argc == 1)
    {
        Srv_Cli_Printf("log level: %s\n", Srv_Log_LevelName(Srv_Log_GetLevel()));
        Srv_Cli_Printf("lines dropped: %lu\n", (unsigned long)Srv_Log_DroppedCount());
        return SRV_CLI_STATUS_OK;
    }

    if ((argc != 2) || !Srv_Log_LevelFromName(argv[1], &level)) return SRV_CLI_STATUS_USAGE;

    Srv_Log_SetLevel(level);

    return SRV_CLI_STATUS_OK;
}

static Srv_Cli_Status_t RunReset(int argc, char *argv[])
{
    if (argc != 1) return SRV_CLI_STATUS_USAGE;

    Srv_Cli_Printf("resetting\n");
    Osal_DelayMs(RESET_DELAY_MS);
    Bsp_Mcu_Reset();
}

// The command table follows the handlers because it refers to them
static const Srv_Cli_Command_t g_commands[] = {
    {"version", "", "Show the firmware version and the commit it was built from", RunVersion},
    {"uptime", "", "Show the time since start", RunUptime},
    {"tasks", "", "List the tasks with their state, unused stack and telemetry", RunTasks},
    {"log", "[error|warn|info|debug]", "Show or set the log level", RunLog},
    {"clear", "", "Clear the terminal", RunClear},
    {"reset", "", "Restart the firmware", RunReset},
};

// ---- Public functions ----

const Srv_Cli_Command_t *App_ConsoleCommands_Get(size_t *count)
{
    *count = sizeof(g_commands) / sizeof(g_commands[0]);

    return g_commands;
}
