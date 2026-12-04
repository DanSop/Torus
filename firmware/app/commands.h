/// @file
/// @brief Defines the console commands of this firmware
///
/// To add a command, write its handler in commands.c and add a row to the command table in that file

#ifndef COMMANDS_H_
#define COMMANDS_H_

// Services
#include "cli.h"

// Standard library
#include <stddef.h>

/// @brief Returns the command table that is passed to cli_init()
/// @param[out] count Receives the number of commands in the table
const cli_command_t *commands_get(size_t *count);

#endif // COMMANDS_H_
