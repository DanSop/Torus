/// @file
/// @brief Implements the command line interface, which runs commands from a table through an editable prompt with
/// history
///
/// The application supplies the command table and a function that writes to the terminal. It passes the received
/// bytes to cli_input() and calls cli_execute() when a line is complete. The `help` command is built in. To add a
/// command, add a row to the command table of the application and write its handler

#ifndef CLI_H_
#define CLI_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Reports how a command ended
typedef enum cli_status
{
    CLI_STATUS_OK,
    CLI_STATUS_USAGE, ///< The arguments were wrong. The CLI prints the usage line of the command
    CLI_STATUS_ERROR, ///< The command reported its own error
} cli_status_t;

/// @brief Handler that runs one command
/// @param[in] argc The number of words, including the command name
/// @param[in] argv The words. argv[0] is the command name
typedef cli_status_t (*cli_handler_t)(int argc, char *argv[]);

/// @brief Describes one row of the command table
typedef struct cli_command
{
    const char *name;
    const char *usage; ///< The argument summary that is shown after the name, or "" if there are no arguments
    const char *help;  ///< One line that says what the command does
    cli_handler_t handler;
} cli_command_t;

/// @brief Function that sends text to the terminal. A lone `\n` must be shown as a new line
typedef void (*cli_write_t)(const char *data, size_t length);

/// @brief Sets up the CLI
/// @param[in] commands The command table, which must stay valid
void cli_init(const cli_command_t *commands, size_t commandCount, cli_write_t write);

/// @brief Shows the prompt and starts taking input for a new line
void cli_start(void);

/// @brief Handles one byte from the terminal
/// @return true when a full line is waiting for cli_execute()
bool cli_input(char value);

/// @brief Runs the command on the finished line. Call cli_start() afterwards to show the next prompt
void cli_execute(void);

/// @brief Prints formatted text to the terminal. Command handlers use it for their output
void cli_printf(const char *format, ...) __attribute__((format(printf, 1, 2)));

/// @brief Clears the prompt and the line being typed so that other text can be printed
void cli_hide_line(void);

/// @brief Draws the prompt and the line being typed again after cli_hide_line()
void cli_show_line(void);

#endif // CLI_H_
