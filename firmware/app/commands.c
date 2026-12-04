/// @file
/// @brief Implements the console commands and the command table

// Own header
#include "commands.h"

// Services
#include "cli.h"
#include "log.h"
#include "version.h"

// OS layer
#include "os.h"

// Board support
#include "system.h"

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

static cli_status_t run_version(int argc, char *argv[])
{
    const version_info_t *version = version_get();

    if (argc != 1) return CLI_STATUS_USAGE;

    cli_printf("Torus %s\n", version->string);
    cli_printf("board     %s\n", version->board);
    cli_printf("branch    %s\n", version->gitBranch);
    cli_printf("commit    %s %s\n", version->gitHash, version->commitDate);
    cli_printf("compiler  %s\n", version->compiler);
    cli_printf("cpu       %lu MHz\n", (unsigned long)(system_clock_hz() / HZ_PER_MHZ));

    return CLI_STATUS_OK;
}

static cli_status_t run_uptime(int argc, char *argv[])
{
    uint32_t nowMs   = os_time_ms();
    uint32_t seconds = nowMs / MS_PER_SECOND;
    uint32_t minutes = seconds / SECONDS_PER_MIN;
    uint32_t hours   = minutes / MINUTES_PER_HOUR;

    if (argc != 1) return CLI_STATUS_USAGE;

    cli_printf("up %lud %02lu:%02lu:%02lu.%03lu\n", (unsigned long)(hours / HOURS_PER_DAY),
               (unsigned long)(hours % HOURS_PER_DAY), (unsigned long)(minutes % MINUTES_PER_HOUR),
               (unsigned long)(seconds % SECONDS_PER_MIN), (unsigned long)(nowMs % MS_PER_SECOND));

    return CLI_STATUS_OK;
}

static cli_status_t run_tasks(int argc, char *argv[])
{
    os_task_info_t tasks[TASK_LIST_MAX];
    size_t count = 0U;

    if (argc != 1) return CLI_STATUS_USAGE;

    count = os_task_list(tasks, TASK_LIST_MAX);

    cli_printf("%-16s %-10s %4s %16s\n", "name", "state", "prio", "stack free words");
    for (size_t i = 0U; i < count; i++)
    {
        cli_printf("%-16s %-10s %4lu %16lu\n", tasks[i].name, os_task_state_name(tasks[i].state),
                   (unsigned long)tasks[i].priority, (unsigned long)tasks[i].stackFreeWords);
    }

    return CLI_STATUS_OK;
}

static cli_status_t run_log(int argc, char *argv[])
{
    log_level_t level = LOG_LEVEL_INFO;

    if (argc == 1)
    {
        cli_printf("log level: %s\n", log_level_name(log_get_level()));
        return CLI_STATUS_OK;
    }

    if ((argc != 2) || !log_level_from_name(argv[1], &level)) return CLI_STATUS_USAGE;

    log_set_level(level);

    return CLI_STATUS_OK;
}

static cli_status_t run_reset(int argc, char *argv[])
{
    if (argc != 1) return CLI_STATUS_USAGE;

    cli_printf("resetting\n");
    os_delay_ms(RESET_DELAY_MS);
    system_reset();
}

// The command table follows the handlers because it refers to them
static const cli_command_t g_commands[] = {
    {"version", "", "Show the firmware version and the commit it was built from", run_version},
    {"uptime", "", "Show the time since start", run_uptime},
    {"tasks", "", "List the tasks with their state and unused stack", run_tasks},
    {"log", "[error|warn|info|debug]", "Show or set the log level", run_log},
    {"reset", "", "Restart the firmware", run_reset},
};

// ---- Public functions ----

const cli_command_t *commands_get(size_t *count)
{
    *count = sizeof(g_commands) / sizeof(g_commands[0]);

    return g_commands;
}
