/// @file
/// @brief Implements the console task, which runs the serial terminal that the command line and the log share
///
/// The console task reads the UART and passes the received bytes to the command line. Log lines from any task are
/// written to the same terminal. When a log line arrives while a command is being typed, the prompt and the typed
/// text are redrawn below it

#ifndef APP_CONSOLE_TASK_H_
#define APP_CONSOLE_TASK_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Creates the OS objects of the console and sets up the command line
/// @return false if an OS object could not be created
bool App_ConsoleTask_Init(void);

/// @brief Initialises the UART, connects the log to the terminal, prints the boot screen and creates the console task
/// @return false if the UART or the task could not be set up
bool App_ConsoleTask_Start(void);

/// @brief Returns the context of the console task, for reading its state and its telemetry
const App_Task_Context_t *App_ConsoleTask_Context(void);

/// @brief Writes text to the terminal. Each `\n` is sent as a carriage return followed by a line feed
/// @note This function can be called from any task. It blocks while the UART transmit buffer is full
void App_ConsoleTask_Write(const char *data, size_t length);

#endif // APP_CONSOLE_TASK_H_
