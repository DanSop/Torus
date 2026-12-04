/// @file
/// @brief Editable command line for a serial terminal: cursor keys, history and name completion
///
/// Bytes from the terminal go in one at a time and the editor writes the echo and redraws. It knows nothing about
/// commands or hardware. There is one line, so there is one editor
///
/// Keys: left, right, home, end, backspace and delete edit the line. Up and down walk the history. Tab completes
/// the first word. Ctrl-A and Ctrl-E jump to the start and end, Ctrl-U clears the line, Ctrl-C abandons it

#ifndef LINE_EDITOR_H_
#define LINE_EDITOR_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Sends editor output to the terminal. A lone `\n` must be shown as a new line
typedef void (*line_editor_write_t)(const char *data, size_t length);

/// @brief Returns the completion candidate at an index, or NULL past the last one
typedef const char *(*line_editor_candidate_t)(size_t index);

/// @brief Sets up the editor
/// @param[in] prompt Text shown in front of the line. It must stay valid
/// @param[in] candidate Source of names for Tab completion, or NULL for none
void line_editor_init(const char *prompt, line_editor_write_t write, line_editor_candidate_t candidate);

/// @brief Starts a new empty line and shows the prompt
void line_editor_start(void);

/// @brief Handles one byte from the terminal
/// @return true when Enter finished the line. The editor then ignores input until line_editor_start()
bool line_editor_input(char value);

/// @brief The finished line, terminated. The caller may modify it until the next line_editor_start()
char *line_editor_line(void);

/// @brief Clears the prompt and the line from the terminal, so other text can be printed in their place
void line_editor_hide(void);

/// @brief Draws the prompt and the line again after line_editor_hide()
void line_editor_show(void);

#endif // LINE_EDITOR_H_
