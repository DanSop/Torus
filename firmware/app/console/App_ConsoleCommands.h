/// @file
/// @brief Defines the console commands of this firmware
///
/// To add a command, write its handler in App_ConsoleCommands.c and add a row to the command table in that file

#ifndef APP_CONSOLE_COMMANDS_H_
#define APP_CONSOLE_COMMANDS_H_

// Services
#include "Srv_Cli.h"

// Standard library
#include <stddef.h>

/// @brief Returns the command table that is passed to Srv_Cli_Init()
/// @param[out] count Receives the number of commands in the table
const Srv_Cli_Command_t *App_ConsoleCommands_Get(size_t *count);

#endif // APP_CONSOLE_COMMANDS_H_
