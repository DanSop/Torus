/// @file
/// @brief Defines the console commands of this firmware
///
/// To add a command, write its handler in ConsoleCommands.c and add a row to the command table in that file

#ifndef CONSOLE_COMMANDS_H_
#define CONSOLE_COMMANDS_H_

// Services
#include "Cli.h"

// Standard library
#include <stddef.h>

/// @brief Returns the command table that is passed to Cli_Init()
/// @param[out] count Receives the number of commands in the table
const Cli_Command_t *ConsoleCommands_Get(size_t *count);

#endif // CONSOLE_COMMANDS_H_
