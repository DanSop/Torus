/// @file
/// @brief Command line interface: a table of commands run from an editable, history-keeping prompt
///
/// The application supplies the command table and a function that writes to the terminal, feeds received bytes
/// to cli_input() and calls cli_execute() when a line is complete. `help` is built in. Adding a command is one
/// row in the application's table plus its handler

#ifndef CLI_H_
#define CLI_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief How a command ended
typedef enum cli_status
{
    CLI_STATUS_OK,
    CLI_STATUS_USAGE, ///< Wrong arguments; the CLI prints the command's usage line
    CLI_STATUS_ERROR, ///< The command reported its own error
} cli_status_t;

/// @brief Runs one command
/// @param[in] argc Number of words, the command name included
/// @param[in] argv The words; argv[0] is the command name
typedef cli_status_t (*cli_handler_t)(int argc, char *argv[]);

/// @brief One row of the command table
typedef struct cli_command
{
    const char *name;
    const char *usage; ///< Argument summary shown after the name, "" for none
    const char *help;  ///< One line saying what the command does
    cli_handler_t handler;
} cli_command_t;

/// @brief Sends text to the terminal. A lone `\n` must be shown as a new line
typedef void (*cli_write_t)(const char *data, size_t length);

/// @brief Sets up the CLI
/// @param[in] commands The command table. It must stay valid
void cli_init(const cli_command_t *commands, size_t commandCount, cli_write_t write);

/// @brief Shows the prompt and starts taking input for a new line
void cli_start(void);

/// @brief Handles one byte from the terminal
/// @return true when a full line is waiting for cli_execute()
bool cli_input(char value);

/// @brief Runs the command on the finished line. Call cli_start() afterwards for the next prompt
void cli_execute(void);

/// @brief printf to the terminal, for command handlers
void cli_printf(const char *format, ...) __attribute__((format(printf, 1, 2)));

/// @brief Clears the prompt and the line being typed, so other text can be printed
void cli_hide_line(void);

/// @brief Draws the prompt and the line being typed again after cli_hide_line()
void cli_show_line(void);

#endif // CLI_H_
