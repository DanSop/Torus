/// @file
/// @brief VT100/ANSI single-instance line editor with cursor movement, history ring, and first-word tab completion
///
/// Keys: Left/Right/Home/End/Backspace/Delete, Up/Down (history), Tab (completion), Ctrl-A/E/U/C.

#ifndef SRV_LINE_EDITOR_H_
#define SRV_LINE_EDITOR_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Terminal output sink (must translate '\n' to CRLF)
typedef void (*Srv_LineEditor_Write_t)(const char *data, size_t length);

/// @brief Completion candidate iterator (return NULL once index is past the last candidate)
typedef const char *(*Srv_LineEditor_Candidate_t)(size_t index);

/// @brief Initialize editor with persistent prompt string, output sink, and optional completion source
void Srv_LineEditor_Init(const char *prompt, Srv_LineEditor_Write_t write, Srv_LineEditor_Candidate_t candidate);

/// @brief Reset input buffer, draw prompt, and accept input
void Srv_LineEditor_Start(void);

/// @brief Process one input byte
/// @return true when Enter completes the line (input is ignored until Srv_LineEditor_Start())
bool Srv_LineEditor_Input(char value);

/// @brief NUL-terminated completed line (caller may mutate in place until next Srv_LineEditor_Start())
char *Srv_LineEditor_Line(void);

/// @brief Clear prompt and active line from terminal before async output
void Srv_LineEditor_Hide(void);

/// @brief Redraw prompt and active line after Srv_LineEditor_Hide()
void Srv_LineEditor_Show(void);

#endif // SRV_LINE_EDITOR_H_
