/// @file
/// @brief Implements the command lookup, the argument splitting and the built-in help command

// Own header
#include "Cli.h"

// Project configuration and the line editor
#include "TorusConfig.h"
#include "LineEditor.h"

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

static const Cli_Command_t *g_commands;
static size_t g_commandCount;
static Cli_Write_t g_write;

// ---- Private functions ----

static const Cli_Command_t *FindCommand(const char *name)
{
    for (size_t i = 0U; i < g_commandCount; i++)
    {
        if (strcmp(name, g_commands[i].name) == 0) return &g_commands[i];
    }

    return NULL;
}

// Returns the names that are offered for Tab completion. The built-in help command comes first
static const char *CandidateName(size_t index)
{
    if (index == 0U) return HELP_COMMAND;
    if (index > g_commandCount) return NULL;

    return g_commands[index - 1U].name;
}

// Splits the line into words in place. Double quotes keep spaces inside one word
static bool SplitWords(char *line, char *argv[], int *argc)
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

static void PrintUsage(const char *name, const char *usage)
{
    Cli_Printf("usage: %s %s\n", name, usage);
}

static Cli_Status_t RunHelp(int argc, char *argv[])
{
    const Cli_Command_t *command = NULL;

    if (argc == 1)
    {
        Cli_Printf("  %-10s %s\n", HELP_COMMAND, HELP_TEXT);
        for (size_t i = 0U; i < g_commandCount; i++)
        {
            Cli_Printf("  %-10s %s\n", g_commands[i].name, g_commands[i].help);
        }

        return CLI_STATUS_OK;
    }

    if (argc != 2) return CLI_STATUS_USAGE;

    command = FindCommand(argv[1]);
    if (command == NULL)
    {
        Cli_Printf("unknown command: %s\n", argv[1]);
        return CLI_STATUS_ERROR;
    }

    PrintUsage(command->name, command->usage);
    Cli_Printf("%s\n", command->help);

    return CLI_STATUS_OK;
}

// ---- Public functions ----

void Cli_Init(const Cli_Command_t *commands, size_t commandCount, Cli_Write_t write)
{
    g_commands     = commands;
    g_commandCount = commandCount;
    g_write        = write;

    LineEditor_Init(CLI_PROMPT, write, CandidateName);
}

void Cli_Start(void)
{
    LineEditor_Start();
}

bool Cli_Input(char value)
{
    return LineEditor_Input(value);
}

void Cli_Execute(void)
{
    char *argv[CLI_ARGS_MAX];
    const Cli_Command_t *command = NULL;
    int argc                     = 0;

    if (!SplitWords(LineEditor_Line(), argv, &argc))
    {
        Cli_Printf("too many words, the limit is %u\n", (unsigned int)CLI_ARGS_MAX);
        return;
    }

    if (argc == 0) return;

    if (strcmp(argv[0], HELP_COMMAND) == 0)
    {
        if (RunHelp(argc, argv) == CLI_STATUS_USAGE)
        {
            PrintUsage(HELP_COMMAND, HELP_USAGE);
        }

        return;
    }

    command = FindCommand(argv[0]);
    if (command == NULL)
    {
        Cli_Printf("unknown command: %s (try 'help')\n", argv[0]);
        return;
    }

    if (command->handler(argc, argv) == CLI_STATUS_USAGE)
    {
        PrintUsage(command->name, command->usage);
    }
}

void Cli_Printf(const char *format, ...)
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

void Cli_HideLine(void)
{
    LineEditor_Hide();
}

void Cli_ShowLine(void)
{
    LineEditor_Show();
}
