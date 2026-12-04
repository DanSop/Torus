/// @file
/// @brief Implements the console commands and the command table

// Own header
#include "ConsoleCommands.h"

// Services
#include "Cli.h"
#include "Log.h"
#include "Version.h"

// OS layer
#include "Osal.h"

// Board support
#include "Mcu.h"

// Standard library
#include <stddef.h>
#include <stdint.h>

#define TASK_LIST_MAX    16U
#define RESET_DELAY_MS   100U // This delay lets the last message leave the UART before the reset
#define MS_PER_SECOND    1000U
#define SECONDS_PER_MIN  60U
#define MINUTES_PER_HOUR 60U
#define HOURS_PER_DAY    24U
#define HZ_PER_MHZ       1000000U

// ---- Private functions ----

static Cli_Status_t RunVersion(int argc, char *argv[])
{
    const Version_Info_t *version = Version_Get();

    if (argc != 1) return CLI_STATUS_USAGE;

    Cli_Printf("Torus %s\n", version->string);
    Cli_Printf("board     %s\n", version->board);
    Cli_Printf("branch    %s\n", version->gitBranch);
    Cli_Printf("commit    %s %s\n", version->gitHash, version->commitDate);
    Cli_Printf("compiler  %s\n", version->compiler);
    Cli_Printf("cpu       %lu MHz\n", (unsigned long)(Mcu_ClockHz() / HZ_PER_MHZ));

    return CLI_STATUS_OK;
}

static Cli_Status_t RunUptime(int argc, char *argv[])
{
    uint32_t nowMs   = Osal_TimeMs();
    uint32_t seconds = nowMs / MS_PER_SECOND;
    uint32_t minutes = seconds / SECONDS_PER_MIN;
    uint32_t hours   = minutes / MINUTES_PER_HOUR;

    if (argc != 1) return CLI_STATUS_USAGE;

    Cli_Printf("up %lud %02lu:%02lu:%02lu.%03lu\n", (unsigned long)(hours / HOURS_PER_DAY),
               (unsigned long)(hours % HOURS_PER_DAY), (unsigned long)(minutes % MINUTES_PER_HOUR),
               (unsigned long)(seconds % SECONDS_PER_MIN), (unsigned long)(nowMs % MS_PER_SECOND));

    return CLI_STATUS_OK;
}

static Cli_Status_t RunTasks(int argc, char *argv[])
{
    Osal_TaskInfo_t tasks[TASK_LIST_MAX];
    size_t count = 0U;

    if (argc != 1) return CLI_STATUS_USAGE;

    count = Osal_TaskList(tasks, TASK_LIST_MAX);

    Cli_Printf("%-16s %-10s %4s %16s\n", "name", "state", "prio", "stack free words");
    for (size_t i = 0U; i < count; i++)
    {
        Cli_Printf("%-16s %-10s %4lu %16lu\n", tasks[i].name, Osal_TaskStateName(tasks[i].state),
                   (unsigned long)tasks[i].priority, (unsigned long)tasks[i].stackFreeWords);
    }

    return CLI_STATUS_OK;
}

static Cli_Status_t RunLog(int argc, char *argv[])
{
    Log_Level_t level = LOG_LEVEL_INFO;

    if (argc == 1)
    {
        Cli_Printf("log level: %s\n", Log_LevelName(Log_GetLevel()));
        return CLI_STATUS_OK;
    }

    if ((argc != 2) || !Log_LevelFromName(argv[1], &level)) return CLI_STATUS_USAGE;

    Log_SetLevel(level);

    return CLI_STATUS_OK;
}

static Cli_Status_t RunReset(int argc, char *argv[])
{
    if (argc != 1) return CLI_STATUS_USAGE;

    Cli_Printf("resetting\n");
    Osal_DelayMs(RESET_DELAY_MS);
    Mcu_Reset();
}

// The command table follows the handlers because it refers to them
static const Cli_Command_t g_commands[] = {
    {"version", "", "Show the firmware version and the commit it was built from", RunVersion},
    {"uptime", "", "Show the time since start", RunUptime},
    {"tasks", "", "List the tasks with their state and unused stack", RunTasks},
    {"log", "[error|warn|info|debug]", "Show or set the log level", RunLog},
    {"reset", "", "Restart the firmware", RunReset},
};

// ---- Public functions ----

const Cli_Command_t *ConsoleCommands_Get(size_t *count)
{
    *count = sizeof(g_commands) / sizeof(g_commands[0]);

    return g_commands;
}
