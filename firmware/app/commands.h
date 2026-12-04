/// @file
/// @brief The console commands of this firmware
///
/// To add a command: write its handler in commands.c and add a row to the table there

#ifndef COMMANDS_H_
#define COMMANDS_H_

// Services
#include "cli.h"

// Standard library
#include <stddef.h>

/// @brief The command table, for cli_init()
/// @param[out] count Number of commands in the table
const cli_command_t *commands_get(size_t *count);

#endif // COMMANDS_H_
