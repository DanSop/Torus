/// @file
/// @brief Implements the console, which is the serial terminal shared by the command line and the log
///
/// The console task reads the UART and passes the received bytes to the CLI. Log lines from any task are written
/// to the same terminal. When a log line arrives while a command is being typed, the prompt and the typed text
/// are redrawn below it

#ifndef CONSOLE_H_
#define CONSOLE_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Connects the CLI and the log to the UART
/// @return false if an OS object could not be created
/// @warning Call this function once, after uart_init() and before the console task is created
bool console_init(void);

/// @brief Entry function of the console task. The startup task creates the task from the task table
void console_task(void *argument);

/// @brief Writes text to the terminal. Each `\n` is sent as a carriage return followed by a line feed
/// @note This function can be called from any task. It blocks while the UART transmit buffer is full
void console_write(const char *data, size_t length);

#endif // CONSOLE_H_
