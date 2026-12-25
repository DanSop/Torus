/// @file
/// @brief VT100/ANSI line editor implementation (key decoding, editing, history, tab completion)

// Own header
#include "Srv_LineEditor.h"

// Project configuration
#include "Cfg_App.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define KEY_CTRL_A    0x01
#define KEY_CTRL_C    0x03
#define KEY_CTRL_E    0x05
#define KEY_BACKSPACE 0x08
#define KEY_TAB       0x09
#define KEY_LF        0x0A
#define KEY_CR        0x0D
#define KEY_CTRL_U    0x15
#define KEY_ESCAPE    0x1B
#define KEY_DELETE    0x7F

#define PRINTABLE_FIRST ' '
#define PRINTABLE_LAST  '~'

// Numeric parameters in "ESC [ <n> ~" sequences
#define CSI_HOME       1U
#define CSI_DELETE     3U
#define CSI_END        4U
#define CSI_HOME_RXVT  7U
#define CSI_END_RXVT   8U
#define DECIMAL_BASE   10U
#define MOVE_TEXT_SIZE 16U

#define TEXT_ERASE_TO_END "\x1b[K"
#define TEXT_ERASE_BELOW  "\x1b[J"
#define TEXT_CURSOR_UP    "\x1b[A"
#define TEXT_CURSOR_LEFT  "\x1b[D"
#define TEXT_CURSOR_RIGHT "\x1b[C"
#define TEXT_BELL         "\a"

typedef enum EscapeState
{
    ESCAPE_NONE = 0, // Zero-initialized default
    ESCAPE_STARTED,  // Saw ESC
    ESCAPE_SEQUENCE, // Saw ESC [ or ESC O; collecting parameter/final bytes
} EscapeState_t;

// ---- Private variables ----

static const char *g_prompt;
static Srv_LineEditor_Write_t g_write;
static Srv_LineEditor_Candidate_t g_candidate;

// Active edit buffer
static char g_line[CFG_CLI_LINE_SIZE];
static size_t g_length;
static size_t g_cursor;
static bool g_isActive;
static bool g_isLogAbove;

// Escape-sequence and CRLF decoder state
static EscapeState_t g_escapeState;
static uint32_t g_escapeNumber;
static bool g_wasCarriageReturn;

// Circular history buffer (g_historyNewest indexes latest entry)
static char g_history[CFG_CLI_HISTORY_DEPTH][CFG_CLI_LINE_SIZE];
static size_t g_historyCount;
static size_t g_historyNewest;
static size_t g_historyOffset;          // 0 = active draft, 1..g_historyCount = older entries
static char g_draft[CFG_CLI_LINE_SIZE]; // Saved unsent line while browsing history

// ---- Private functions ----

static void WriteText(const char *text)
{
    g_write(text, strlen(text));
}

// Redraw prompt and line, then position terminal cursor at g_cursor
static void Refresh(void)
{
    char moveText[MOVE_TEXT_SIZE];
    int moveLength = 0;

    WriteText("\r");
    WriteText(g_prompt);
    g_write(g_line, g_length);
    WriteText(TEXT_ERASE_TO_END);

    if (g_cursor < g_length)
    {
        moveLength = snprintf(moveText, sizeof(moveText), "\x1b[%uD", (unsigned int)(g_length - g_cursor));
        if (moveLength > 0)
        {
            g_write(moveText, (size_t)moveLength);
        }
    }
}

static void SetLine(const char *text)
{
    size_t length = strlen(text);

    if (length >= sizeof(g_line))
    {
        length = sizeof(g_line) - 1U;
    }

    memcpy(g_line, text, length);
    g_length = length;
    g_cursor = length;
    Refresh();
}

static void InsertChar(char value)
{
    if (g_length >= (sizeof(g_line) - 1U))
    {
        WriteText(TEXT_BELL);
        return;
    }

    memmove(&g_line[g_cursor + 1U], &g_line[g_cursor], g_length - g_cursor);
    g_line[g_cursor] = value;
    g_length++;
    g_cursor++;

    // Fast path: append at end of line without full redraw
    if (g_cursor == g_length)
    {
        g_write(&value, 1U);
    }
    else
    {
        Refresh();
    }
}

static void DeleteBeforeCursor(void)
{
    if (g_cursor == 0U) return;

    memmove(&g_line[g_cursor - 1U], &g_line[g_cursor], g_length - g_cursor);
    g_cursor--;
    g_length--;
    Refresh();
}

static void DeleteAtCursor(void)
{
    if (g_cursor >= g_length) return;

    memmove(&g_line[g_cursor], &g_line[g_cursor + 1U], g_length - g_cursor - 1U);
    g_length--;
    Refresh();
}

static void MoveLeft(void)
{
    if (g_cursor == 0U) return;

    g_cursor--;
    WriteText(TEXT_CURSOR_LEFT);
}

static void MoveRight(void)
{
    if (g_cursor >= g_length) return;

    g_cursor++;
    WriteText(TEXT_CURSOR_RIGHT);
}

static void MoveHome(void)
{
    g_cursor = 0U;
    Refresh();
}

static void MoveEnd(void)
{
    g_cursor = g_length;
    Refresh();
}

static void ClearLine(void)
{
    g_length = 0U;
    g_cursor = 0U;
    Refresh();
}

// Offset 1 is the newest entry
static const char *HistoryEntry(size_t offset)
{
    size_t index = (g_historyNewest + CFG_CLI_HISTORY_DEPTH - (offset - 1U)) % CFG_CLI_HISTORY_DEPTH;
    return g_history[index];
}

// Requires NUL-terminated g_line; skips empty lines and consecutive duplicates
static void HistoryAdd(void)
{
    if (g_length == 0U) return;
    if ((g_historyCount > 0U) && (strcmp(g_line, HistoryEntry(1U)) == 0)) return;

    if (g_historyCount > 0U)
    {
        g_historyNewest = (g_historyNewest + 1U) % CFG_CLI_HISTORY_DEPTH;
    }

    memcpy(g_history[g_historyNewest], g_line, g_length + 1U);

    if (g_historyCount < CFG_CLI_HISTORY_DEPTH)
    {
        g_historyCount++;
    }
}

static void HistoryOlder(void)
{
    if (g_historyOffset >= g_historyCount)
    {
        WriteText(TEXT_BELL);
        return;
    }

    if (g_historyOffset == 0U)
    {
        memcpy(g_draft, g_line, g_length);
        g_draft[g_length] = '\0';
    }

    g_historyOffset++;
    SetLine(HistoryEntry(g_historyOffset));
}

static void HistoryNewer(void)
{
    if (g_historyOffset == 0U) return;

    g_historyOffset--;

    if (g_historyOffset == 0U)
    {
        SetLine(g_draft);
    }
    else
    {
        SetLine(HistoryEntry(g_historyOffset));
    }
}

static bool IsMatch(const char *name)
{
    return strncasecmp(name, g_line, g_length) == 0;
}

static size_t CommonPrefixLength(const char *first, const char *second, size_t limit)
{
    size_t length = 0U;

    while ((length < limit) && (first[length] != '\0') && (first[length] == second[length]))
    {
        length++;
    }

    return length;
}

static void ListMatches(void)
{
    const char *name = NULL;

    WriteText("\n\n");
    for (size_t i = 0U; (name = g_candidate(i)) != NULL; i++)
    {
        if (IsMatch(name))
        {
            WriteText(name);
            WriteText("  ");
        }
    }
    WriteText("\n\n");
    g_isLogAbove = false;
}

// Complete first word to longest common prefix, or list matches when ambiguous
static void Complete(void)
{
    const char *name       = NULL;
    const char *firstMatch = NULL;
    size_t matchCount      = 0U;
    size_t commonLength    = 0U;

    // Only complete first word with cursor at end
    if ((g_candidate == NULL) || (g_cursor != g_length) || (memchr(g_line, ' ', g_length) != NULL))
    {
        WriteText(TEXT_BELL);
        return;
    }

    for (size_t i = 0U; (name = g_candidate(i)) != NULL; i++)
    {
        if (!IsMatch(name)) continue;

        if (matchCount == 0U)
        {
            firstMatch   = name;
            commonLength = strlen(name);
        }
        else
        {
            commonLength = CommonPrefixLength(firstMatch, name, commonLength);
        }
        matchCount++;
    }

    if (matchCount == 0U)
    {
        WriteText(TEXT_BELL);
        return;
    }

    // Overwrite typed prefix to normalize casing to candidate spelling
    if (((commonLength > g_length) || (matchCount == 1U)) && (commonLength < sizeof(g_line)))
    {
        memcpy(g_line, firstMatch, commonLength);
        g_length = commonLength;
        g_cursor = commonLength;
        Refresh();
    }
    else if (matchCount > 1U)
    {
        ListMatches();
        Refresh();
    }

    if (matchCount == 1U)
    {
        InsertChar(' ');
    }
}

static void HandleSequenceEnd(char finalByte)
{
    switch (finalByte)
    {
        case 'A':
            HistoryOlder();
            break;
        case 'B':
            HistoryNewer();
            break;
        case 'C':
            MoveRight();
            break;
        case 'D':
            MoveLeft();
            break;
        case 'H':
            MoveHome();
            break;
        case 'F':
            MoveEnd();
            break;
        case '~':
            if ((g_escapeNumber == CSI_HOME) || (g_escapeNumber == CSI_HOME_RXVT))
            {
                MoveHome();
            }
            else if ((g_escapeNumber == CSI_END) || (g_escapeNumber == CSI_END_RXVT))
            {
                MoveEnd();
            }
            else if (g_escapeNumber == CSI_DELETE)
            {
                DeleteAtCursor();
            }
            break;
        default:
            break;
    }
}

// Returns true if byte was consumed by an escape sequence
static bool HandleEscape(char value)
{
    switch (g_escapeState)
    {
        case ESCAPE_STARTED:
            g_escapeState  = ((value == '[') || (value == 'O')) ? ESCAPE_SEQUENCE : ESCAPE_NONE;
            g_escapeNumber = 0U;
            return true;

        case ESCAPE_SEQUENCE:
            if ((value >= '0') && (value <= '9'))
            {
                g_escapeNumber = (g_escapeNumber * DECIMAL_BASE) + (uint32_t)(value - '0');
            }
            else if (value == ';')
            {
                // Ignore CSI modifier parameter (e.g. Ctrl+Arrow); key is still identified by final byte
                g_escapeNumber = 0U;
            }
            else
            {
                g_escapeState = ESCAPE_NONE;
                HandleSequenceEnd(value);
            }
            return true;

        case ESCAPE_NONE:
        default:
            if (value != KEY_ESCAPE) return false;

            g_escapeState = ESCAPE_STARTED;
            return true;
    }
}

static bool AcceptLine(void)
{
    g_line[g_length] = '\0';
    HistoryAdd();
    g_isActive   = false;
    g_isLogAbove = false;
    WriteText("\n");

    return true;
}

// ---- Public functions ----

void Srv_LineEditor_Init(const char *prompt, Srv_LineEditor_Write_t write, Srv_LineEditor_Candidate_t candidate)
{
    g_prompt    = prompt;
    g_write     = write;
    g_candidate = candidate;
}

void Srv_LineEditor_Start(void)
{
    g_length        = 0U;
    g_cursor        = 0U;
    g_historyOffset = 0U;
    g_escapeState   = ESCAPE_NONE;
    g_isActive      = true;

    WriteText("\n");
    Refresh();
}

bool Srv_LineEditor_Input(char value)
{
    bool wasCarriageReturn = g_wasCarriageReturn;

    if (!g_isActive) return false;

    g_wasCarriageReturn = (value == KEY_CR);

    if (HandleEscape(value)) return false;

    switch (value)
    {
        case KEY_CR:
            return AcceptLine();

        case KEY_LF:
            // Swallow LF immediately following CR so CRLF submits once
            if (wasCarriageReturn) return false;

            return AcceptLine();

        case KEY_BACKSPACE:
        case KEY_DELETE:
            DeleteBeforeCursor();
            break;

        case KEY_TAB:
            Complete();
            break;

        case KEY_CTRL_A:
            MoveHome();
            break;

        case KEY_CTRL_E:
            MoveEnd();
            break;

        case KEY_CTRL_U:
            ClearLine();
            break;

        case KEY_CTRL_C:
            WriteText("^C\n");
            g_isLogAbove = false;
            Srv_LineEditor_Start();
            break;

        default:
            if ((value >= PRINTABLE_FIRST) && (value <= PRINTABLE_LAST))
            {
                InsertChar(value);
            }
            break;
    }

    return false;
}

char *Srv_LineEditor_Line(void)
{
    return g_line;
}

void Srv_LineEditor_Hide(void)
{
    if (!g_isActive) return;

    WriteText("\r");

    if (g_isLogAbove)
    {
        WriteText(TEXT_CURSOR_UP);
    }

    WriteText(TEXT_ERASE_BELOW);
}

void Srv_LineEditor_Show(void)
{
    g_isLogAbove = true;

    if (!g_isActive) return;

    WriteText("\n");
    Refresh();
}
