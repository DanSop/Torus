/// @file
/// @brief Implements an editable command line for a serial terminal, with cursor keys, history and name completion
///
/// The bytes from the terminal are passed in one at a time. The editor writes the echo and redraws the line. It
/// has no knowledge of commands or hardware. There is only one command line, so there is only one editor
///
/// The left, right, home, end, backspace and delete keys edit the line. The up and down keys step through the
/// history. Tab completes the first word. Ctrl-A and Ctrl-E move to the start and the end of the line. Ctrl-U
/// clears the line and Ctrl-C abandons it

#ifndef LINE_EDITOR_H_
#define LINE_EDITOR_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Function that sends the editor output to the terminal. A lone `\n` must be shown as a new line
typedef void (*line_editor_write_t)(const char *data, size_t length);

/// @brief Function that returns the completion candidate at an index, or NULL when the index is past the last one
typedef const char *(*line_editor_candidate_t)(size_t index);

/// @brief Sets up the editor
/// @param[in] prompt The text that is shown in front of the line. It must stay valid
/// @param[in] candidate The source of the names for Tab completion, or NULL to disable completion
void line_editor_init(const char *prompt, line_editor_write_t write, line_editor_candidate_t candidate);

/// @brief Starts a new empty line and shows the prompt
void line_editor_start(void);

/// @brief Handles one byte from the terminal
/// @return true when Enter finished the line. The editor then ignores input until line_editor_start() is called
bool line_editor_input(char value);

/// @brief Returns the finished line as a terminated string
/// @note The caller may modify the line until the next call to line_editor_start()
char *line_editor_line(void);

/// @brief Clears the prompt and the line from the terminal so that other text can be printed in their place
void line_editor_hide(void);

/// @brief Draws the prompt and the line again after line_editor_hide()
void line_editor_show(void);

#endif // LINE_EDITOR_H_
