/// @file
/// @brief Implements the console task, which runs the serial terminal that the command line and the log share
///
/// The console task reads the UART and passes the received bytes to the command line. It also writes the log lines
/// of all tasks to the same terminal. When a log line arrives while a command is being typed, the prompt and the
/// typed text are redrawn below it.
///
/// No other task writes the terminal, so a task that logs never waits for the UART. During the startup, before the
/// console task runs, text is sent by polling the UART. After that it is sent by the UART interrupt

#ifndef APP_CONSOLE_TASK_H_
#define APP_CONSOLE_TASK_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>

/// @brief Sets up the command line, connects the log to the terminal and prints the boot screen
/// @warning Call this function once from main(), after the UART has been initialised and before the scheduler is
/// started
void App_ConsoleTask_EarlyInit(void);

/// @brief Creates the OS objects of the console
/// @return false if an OS object could not be created
bool App_ConsoleTask_Init(void);

/// @brief Connects the console to the received data of the UART, creates the console task and starts the log queue
/// @return false if the task could not be created
bool App_ConsoleTask_Start(void);

/// @brief Returns the context of the console task, for reading its state and its telemetry
const App_Task_Context_t *App_ConsoleTask_Context(void);

#endif // APP_CONSOLE_TASK_H_
