/// @file
/// @brief Implements the command line interface, which runs commands from a table through an editable prompt with
/// history
///
/// The application supplies the command table and a function that writes to the terminal. It passes the received
/// bytes to Srv_Cli_Input() and calls Srv_Cli_Execute() when a line is complete. The `help` command is built in.
/// Command names are matched without regard to upper and lower case.
/// To add a command, add a row to the command table of the application and write its handler

#ifndef SRV_CLI_H_
#define SRV_CLI_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Reports how a command ended
typedef enum Srv_Cli_Status
{
    SRV_CLI_STATUS_OK,
    SRV_CLI_STATUS_USAGE, ///< The arguments were wrong. The CLI prints the usage line of the command
    SRV_CLI_STATUS_ERROR, ///< The command reported its own error
} Srv_Cli_Status_t;

/// @brief Handler that runs one command
/// @param[in] argc The number of words, including the command name
/// @param[in] argv The words. argv[0] is the command name
typedef Srv_Cli_Status_t (*Srv_Cli_Handler_t)(int argc, char *argv[]);

/// @brief Describes one row of the command table
typedef struct Srv_Cli_Command
{
    const char *name;
    const char *usage; ///< The argument summary that is shown after the name, or "" if there are no arguments
    const char *help;  ///< One line that says what the command does
    Srv_Cli_Handler_t handler;
} Srv_Cli_Command_t;

/// @brief Function that sends text to the terminal. A lone `\n` must be shown as a new line
typedef void (*Srv_Cli_Write_t)(const char *data, size_t length);

/// @brief Sets up the CLI
/// @param[in] prompt The text that is shown in front of the command line. It must stay valid
/// @param[in] commands The command table, which must stay valid
void Srv_Cli_Init(const char *prompt, const Srv_Cli_Command_t *commands, size_t commandCount, Srv_Cli_Write_t write);

/// @brief Shows the prompt and starts taking input for a new line
void Srv_Cli_Start(void);

/// @brief Handles one byte from the terminal
/// @return true when a full line is waiting for Srv_Cli_Execute()
bool Srv_Cli_Input(char value);

/// @brief Runs the command on the finished line. Call Srv_Cli_Start() afterwards to show the next prompt
/// @return SRV_CLI_STATUS_OK if the command succeeded or the line was empty
Srv_Cli_Status_t Srv_Cli_Execute(void);

/// @brief Prints formatted text to the terminal. Command handlers use it for their output
void Srv_Cli_Printf(const char *format, ...) __attribute__((format(printf, 1, 2)));

/// @brief Clears the prompt and the line being typed so that other text can be printed
void Srv_Cli_HideLine(void);

/// @brief Draws the prompt and the line being typed again after Srv_Cli_HideLine()
void Srv_Cli_ShowLine(void);

#endif // SRV_CLI_H_
