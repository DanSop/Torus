/// @file
/// @brief Console: the serial terminal shared by the command line and the log
///
/// The console task reads the UART and feeds the CLI. Log lines from any task are written to the same terminal;
/// when one arrives while a command is being typed, the prompt and the typed text are redrawn below it

#ifndef CONSOLE_H_
#define CONSOLE_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Connects the CLI and the log to the UART
/// @return false when an OS object could not be created
/// @warning Call once, after uart_init() and before the console task is created
bool console_init(void);

/// @brief Task entry. Created from the task table by the startup task
void console_task(void *argument);

/// @brief Writes text to the terminal. A `\n` is sent as a carriage return and a line feed
/// @note Callable from any task. Blocks while the UART transmit buffer is full
void console_write(const char *data, size_t length);

#endif // CONSOLE_H_
