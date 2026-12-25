/// @file
/// @brief CLI dispatch, in-place argument tokenization, and built-in help command

// Own header
#include "Srv_Cli.h"

// Project configuration and the line editor
#include "Cfg_App.h"
#include "Srv_LineEditor.h"

// Standard library
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define HELP_COMMAND "help"
#define HELP_USAGE   "[command]"
#define HELP_TEXT    "List the commands, or describe one"

// ---- Private variables ----

static const Srv_Cli_Command_t *g_commands;
static size_t g_commandCount;
static Srv_Cli_Write_t g_write;
static bool g_isFirstOutput;

// ---- Private functions ----

static const Srv_Cli_Command_t *FindCommand(const char *name)
{
    for (size_t i = 0U; i < g_commandCount; i++)
    {
        if (strcasecmp(name, g_commands[i].name) == 0) return &g_commands[i];
    }

    return NULL;
}

// Tab-completion candidate source (index 0 is built-in "help")
static const char *CandidateName(size_t index)
{
    if (index == 0U) return HELP_COMMAND;
    if (index > g_commandCount) return NULL;

    return g_commands[index - 1U].name;
}

// Tokenize line in place; double quotes preserve spaces within a token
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

        if (count >= (int)CFG_CLI_ARGS_MAX) return false;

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
    if (usage[0] == '\0')
    {
        Srv_Cli_Printf("usage: %s\n", name);
        return;
    }

    Srv_Cli_Printf("usage: %s %s\n", name, usage);
}

static Srv_Cli_Status_t RunHelp(int argc, char *argv[])
{
    const Srv_Cli_Command_t *command = NULL;

    if (argc == 1)
    {
        Srv_Cli_Printf("  %-10s %s\n", HELP_COMMAND, HELP_TEXT);
        for (size_t i = 0U; i < g_commandCount; i++)
        {
            Srv_Cli_Printf("  %-10s %s\n", g_commands[i].name, g_commands[i].help);
        }

        return SRV_CLI_STATUS_OK;
    }

    if (argc != 2) return SRV_CLI_STATUS_USAGE;

    if (strcasecmp(argv[1], HELP_COMMAND) == 0)
    {
        PrintUsage(HELP_COMMAND, HELP_USAGE);
        Srv_Cli_Printf("%s\n", HELP_TEXT);
        return SRV_CLI_STATUS_OK;
    }

    command = FindCommand(argv[1]);
    if (command == NULL)
    {
        Srv_Cli_Printf("unknown command: %s\n", argv[1]);
        return SRV_CLI_STATUS_ERROR;
    }

    PrintUsage(command->name, command->usage);
    Srv_Cli_Printf("%s\n", command->help);

    return SRV_CLI_STATUS_OK;
}

// ---- Public functions ----

void Srv_Cli_Init(const char *prompt, const Srv_Cli_Command_t *commands, size_t commandCount, Srv_Cli_Write_t write)
{
    g_commands     = commands;
    g_commandCount = commandCount;
    g_write        = write;

    Srv_LineEditor_Init(prompt, write, CandidateName);
}

void Srv_Cli_Start(void)
{
    Srv_LineEditor_Start();
}

bool Srv_Cli_Input(char value)
{
    return Srv_LineEditor_Input(value);
}

Srv_Cli_Status_t Srv_Cli_Execute(void)
{
    char *argv[CFG_CLI_ARGS_MAX];
    const Srv_Cli_Command_t *command = NULL;
    Srv_Cli_Status_t status          = SRV_CLI_STATUS_OK;
    const char *name                 = HELP_COMMAND;
    const char *usage                = HELP_USAGE;
    int argc                         = 0;

    g_isFirstOutput = true;

    if (!SplitWords(Srv_LineEditor_Line(), argv, &argc))
    {
        Srv_Cli_Printf("too many arguments (limit %u)\n", (unsigned int)CFG_CLI_ARGS_MAX);
        return SRV_CLI_STATUS_ERROR;
    }

    if (argc == 0) return SRV_CLI_STATUS_OK;

    if (strcasecmp(argv[0], HELP_COMMAND) == 0)
    {
        status = RunHelp(argc, argv);
    }
    else
    {
        command = FindCommand(argv[0]);
        if (command == NULL)
        {
            Srv_Cli_Printf("unknown command: %s (try 'help')\n", argv[0]);
            return SRV_CLI_STATUS_ERROR;
        }

        name   = command->name;
        usage  = command->usage;
        status = command->handler(argc, argv);
    }

    if (status == SRV_CLI_STATUS_USAGE)
    {
        PrintUsage(name, usage);
    }

    return status;
}

void Srv_Cli_Printf(const char *format, ...)
{
    char text[CFG_CLI_OUTPUT_SIZE];
    va_list arguments;
    size_t length = 0U;
    int written   = 0;

    va_start(arguments, format);
    written = vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);

    if (written <= 0) return;

    // Clamp length when vsnprintf truncates
    length = (size_t)written;
    if (length >= sizeof(text))
    {
        length = sizeof(text) - 1U;
    }

    if (g_isFirstOutput)
    {
        g_isFirstOutput = false;
        g_write("\n", 1U);
    }

    g_write(text, length);
}

void Srv_Cli_HideLine(void)
{
    Srv_LineEditor_Hide();
}

void Srv_Cli_ShowLine(void)
{
    Srv_LineEditor_Show();
}
