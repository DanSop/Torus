/// @file
/// @brief Application CLI command table provider

#ifndef APP_CONSOLE_COMMANDS_H_
#define APP_CONSOLE_COMMANDS_H_

// Services
#include "Srv_Cli.h"

// Standard library
#include <stddef.h>

/// @brief Return static CLI command table and its entry count
const Srv_Cli_Command_t *App_ConsoleCommands_Get(size_t *count);

#endif // APP_CONSOLE_COMMANDS_H_
