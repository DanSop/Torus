/// @file
/// @brief Implements the console task, which runs the serial terminal that the command line and the log share
///
/// The console task reads the UART and passes the received bytes to the command line. Log lines from any task are
/// written to the same terminal. When a log line arrives while a command is being typed, the prompt and the typed
/// text are redrawn below it.
///
/// The terminal can be written before the scheduler runs. Until the Init function has run, text is sent by polling
/// the UART. After that, text is queued and sent by the UART interrupt

#ifndef APP_CONSOLE_TASK_H_
#define APP_CONSOLE_TASK_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Sets up the command line, connects the log to the terminal and prints the boot screen
/// @warning Call this function once from main(), after the UART has been initialised and before the scheduler is
/// started
void App_ConsoleTask_EarlyInit(void);

/// @brief Creates the OS objects of the console. From here on, the terminal output is queued
/// @return false if an OS object could not be created
bool App_ConsoleTask_Init(void);

/// @brief Connects the console to the received data of the UART and creates the console task
/// @return false if the task could not be created
bool App_ConsoleTask_Start(void);

/// @brief Returns the context of the console task, for reading its state and its telemetry
const App_Task_Context_t *App_ConsoleTask_Context(void);

/// @brief Writes text to the terminal. Each `\n` is sent as a carriage return followed by a line feed
/// @note This function can be called from any task and before the scheduler runs. It blocks until the text has
/// been sent or queued
void App_ConsoleTask_Write(const char *data, size_t length);

#endif // APP_CONSOLE_TASK_H_
