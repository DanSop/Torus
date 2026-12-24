/// @file
/// @brief Table-driven CLI with built-in `help`, case-insensitive lookup, and interactive line editing
///
/// Feed RX bytes to Srv_Cli_Input() and call Srv_Cli_Execute() when it returns true.

#ifndef SRV_CLI_H_
#define SRV_CLI_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Command return status
typedef enum Srv_Cli_Status
{
    SRV_CLI_STATUS_OK,
    SRV_CLI_STATUS_USAGE, ///< Triggers automatic usage line printout
    SRV_CLI_STATUS_ERROR, ///< Command printed its own error
} Srv_Cli_Status_t;

/// @brief Command handler (argv[0] is the command name)
typedef Srv_Cli_Status_t (*Srv_Cli_Handler_t)(int argc, char *argv[]);

/// @brief Command table entry
typedef struct Srv_Cli_Command
{
    const char *name;
    const char *usage; ///< Argument summary after command name ("" if none)
    const char *help;  ///< One-line description
    Srv_Cli_Handler_t handler;
} Srv_Cli_Command_t;

/// @brief Terminal output sink (must translate '\n' to CRLF)
typedef void (*Srv_Cli_Write_t)(const char *data, size_t length);

/// @brief Initialize CLI with persistent prompt string, command table, and output sink
void Srv_Cli_Init(const char *prompt, const Srv_Cli_Command_t *commands, size_t commandCount, Srv_Cli_Write_t write);

/// @brief Print the prompt and enable line editing
void Srv_Cli_Start(void);

/// @brief Feed one received byte to the line editor
/// @return true when a complete line is ready for Srv_Cli_Execute()
bool Srv_Cli_Input(char value);

/// @brief Tokenize and execute the completed line (call Srv_Cli_Start() afterward)
/// @return SRV_CLI_STATUS_OK on success or empty line
Srv_Cli_Status_t Srv_Cli_Execute(void);

/// @brief Formatted print to the terminal sink (truncated at CFG_CLI_OUTPUT_SIZE)
void Srv_Cli_Printf(const char *format, ...) __attribute__((format(printf, 1, 2)));

/// @brief Erase the active prompt/input line so async output can be printed cleanly
void Srv_Cli_HideLine(void);

/// @brief Redraw the active prompt/input line after Srv_Cli_HideLine()
void Srv_Cli_ShowLine(void);

#endif // SRV_CLI_H_
