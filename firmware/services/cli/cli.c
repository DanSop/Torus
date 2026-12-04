/// @file
/// @brief Implements the command lookup, the argument splitting and the built-in help command

// Own header
#include "cli.h"

// Project configuration and the line editor
#include "config.h"
#include "line_editor.h"

// Standard library
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define HELP_COMMAND "help"
#define HELP_USAGE   "[command]"
#define HELP_TEXT    "List the commands, or describe one"

// ---- Private variables ----

static const cli_command_t *g_commands;
static size_t g_commandCount;
static cli_write_t g_write;

// ---- Private functions ----

static const cli_command_t *find_command(const char *name)
{
    for (size_t i = 0U; i < g_commandCount; i++)
    {
        if (strcmp(name, g_commands[i].name) == 0) return &g_commands[i];
    }

    return NULL;
}

// Returns the names that are offered for Tab completion. The built-in help command comes first
static const char *candidate_name(size_t index)
{
    if (index == 0U) return HELP_COMMAND;
    if (index > g_commandCount) return NULL;

    return g_commands[index - 1U].name;
}

// Splits the line into words in place. Double quotes keep spaces inside one word
static bool split_words(char *line, char *argv[], int *argc)
{
    char *cursor = line;
    int count    = 0;

    for (;;)
    {
        while (*cursor == ' ')
        {
            cursor++;
        }
        if (*cursor == '\0') break;

        if (count >= (int)CLI_ARGS_MAX) return false;

        if (*cursor == '"')
        {
            cursor++;
            argv[count] = cursor;
            while ((*cursor != '\0') && (*cursor != '"'))
            {
                cursor++;
            }
        }
        else
        {
            argv[count] = cursor;
            while ((*cursor != '\0') && (*cursor != ' '))
            {
                cursor++;
            }
        }
        count++;

        if (*cursor == '\0') break;

        *cursor = '\0';
        cursor++;
    }

    *argc = count;

    return true;
}

static void print_usage(const char *name, const char *usage)
{
    cli_printf("usage: %s %s\n", name, usage);
}

static cli_status_t run_help(int argc, char *argv[])
{
    const cli_command_t *command = NULL;

    if (argc == 1)
    {
        cli_printf("  %-10s %s\n", HELP_COMMAND, HELP_TEXT);
        for (size_t i = 0U; i < g_commandCount; i++)
        {
            cli_printf("  %-10s %s\n", g_commands[i].name, g_commands[i].help);
        }

        return CLI_STATUS_OK;
    }

    if (argc != 2) return CLI_STATUS_USAGE;

    command = find_command(argv[1]);
    if (command == NULL)
    {
        cli_printf("unknown command: %s\n", argv[1]);
        return CLI_STATUS_ERROR;
    }

    print_usage(command->name, command->usage);
    cli_printf("%s\n", command->help);

    return CLI_STATUS_OK;
}

// ---- Public functions ----

void cli_init(const cli_command_t *commands, size_t commandCount, cli_write_t write)
{
    g_commands     = commands;
    g_commandCount = commandCount;
    g_write        = write;

    line_editor_init(CLI_PROMPT, write, candidate_name);
}

void cli_start(void)
{
    line_editor_start();
}

bool cli_input(char value)
{
    return line_editor_input(value);
}

void cli_execute(void)
{
    char *argv[CLI_ARGS_MAX];
    const cli_command_t *command = NULL;
    int argc                     = 0;

    if (!split_words(line_editor_line(), argv, &argc))
    {
        cli_printf("too many words, the limit is %u\n", (unsigned int)CLI_ARGS_MAX);
        return;
    }

    if (argc == 0) return;

    if (strcmp(argv[0], HELP_COMMAND) == 0)
    {
        if (run_help(argc, argv) == CLI_STATUS_USAGE)
        {
            print_usage(HELP_COMMAND, HELP_USAGE);
        }

        return;
    }

    command = find_command(argv[0]);
    if (command == NULL)
    {
        cli_printf("unknown command: %s (try 'help')\n", argv[0]);
        return;
    }

    if (command->handler(argc, argv) == CLI_STATUS_USAGE)
    {
        print_usage(command->name, command->usage);
    }
}

void cli_printf(const char *format, ...)
{
    char text[CLI_OUTPUT_SIZE];
    va_list arguments;
    size_t length = 0U;
    int written   = 0;

    va_start(arguments, format);
    written = vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);

    if (written <= 0) return;

    // The text that did not fit has already been cut by vsnprintf
    length = (size_t)written;
    if (length >= sizeof(text))
    {
        length = sizeof(text) - 1U;
    }

    g_write(text, length);
}

void cli_hide_line(void)
{
    line_editor_hide();
}

void cli_show_line(void)
{
    line_editor_show();
}
