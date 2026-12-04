/// @file
/// @brief Implements the line editor: key decoding, line editing, history and completion

// Own header
#include "line_editor.h"

// Project configuration
#include "config.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

// These are the numbers in the "ESC [ <number> ~" sequences that terminals send for the editing keys
#define CSI_HOME       1U
#define CSI_DELETE     3U
#define CSI_END        4U
#define CSI_HOME_RXVT  7U
#define CSI_END_RXVT   8U
#define DECIMAL_BASE   10U
#define MOVE_TEXT_SIZE 16U

#define TEXT_ERASE_TO_END "\x1b[K"
#define TEXT_CURSOR_LEFT  "\x1b[D"
#define TEXT_CURSOR_RIGHT "\x1b[C"
#define TEXT_BELL         "\a"

typedef enum escape_state
{
    ESCAPE_NONE = 0, // This value is zero so that the zero-initialised g_escapeState starts in this state
    ESCAPE_STARTED,  // ESC has been received
    ESCAPE_SEQUENCE, // ESC [ or ESC O has been received and bytes are collected until the final byte
} escape_state_t;

// ---- Private variables ----

static const char *g_prompt;
static line_editor_write_t g_write;
static line_editor_candidate_t g_candidate;

// These variables hold the line that is being edited
static char g_line[CLI_LINE_SIZE];
static size_t g_length;
static size_t g_cursor;
static bool g_isActive;

// These variables hold the decoding state of multi-byte keys
static escape_state_t g_escapeState;
static uint32_t g_escapeNumber;
static bool g_wasCarriageReturn;

// These variables hold the history ring. The newest line is at g_historyNewest
static char g_history[CLI_HISTORY_DEPTH][CLI_LINE_SIZE];
static size_t g_historyCount;
static size_t g_historyNewest;
static size_t g_historyOffset;      // This is 0 while a new line is edited and n while the nth newest entry is shown
static char g_draft[CLI_LINE_SIZE]; // The unfinished line, which is kept while history entries are shown

// ---- Private functions ----

static void write_text(const char *text)
{
    g_write(text, strlen(text));
}

// Redraws the whole line and puts the terminal cursor where the editing cursor is
static void refresh(void)
{
    char moveText[MOVE_TEXT_SIZE];
    int moveLength = 0;

    write_text("\r");
    write_text(g_prompt);
    g_write(g_line, g_length);
    write_text(TEXT_ERASE_TO_END);

    if (g_cursor < g_length)
    {
        moveLength = snprintf(moveText, sizeof(moveText), "\x1b[%uD", (unsigned int)(g_length - g_cursor));
        if (moveLength > 0)
        {
            g_write(moveText, (size_t)moveLength);
        }
    }
}

static void set_line(const char *text)
{
    size_t length = strlen(text);

    if (length >= sizeof(g_line))
    {
        length = sizeof(g_line) - 1U;
    }

    memcpy(g_line, text, length);
    g_length = length;
    g_cursor = length;
    refresh();
}

static void insert_char(char value)
{
    if (g_length >= (sizeof(g_line) - 1U))
    {
        write_text(TEXT_BELL);
        return;
    }

    memmove(&g_line[g_cursor + 1U], &g_line[g_cursor], g_length - g_cursor);
    g_line[g_cursor] = value;
    g_length++;
    g_cursor++;

    // When a character is typed at the end of the line, only that character needs to be echoed
    if (g_cursor == g_length)
    {
        g_write(&value, 1U);
    }
    else
    {
        refresh();
    }
}

static void delete_before_cursor(void)
{
    if (g_cursor == 0U) return;

    memmove(&g_line[g_cursor - 1U], &g_line[g_cursor], g_length - g_cursor);
    g_cursor--;
    g_length--;
    refresh();
}

static void delete_at_cursor(void)
{
    if (g_cursor >= g_length) return;

    memmove(&g_line[g_cursor], &g_line[g_cursor + 1U], g_length - g_cursor - 1U);
    g_length--;
    refresh();
}

static void move_left(void)
{
    if (g_cursor == 0U) return;

    g_cursor--;
    write_text(TEXT_CURSOR_LEFT);
}

static void move_right(void)
{
    if (g_cursor >= g_length) return;

    g_cursor++;
    write_text(TEXT_CURSOR_RIGHT);
}

static void move_home(void)
{
    g_cursor = 0U;
    refresh();
}

static void move_end(void)
{
    g_cursor = g_length;
    refresh();
}

static void clear_line(void)
{
    g_length = 0U;
    g_cursor = 0U;
    refresh();
}

// Offset 1 is the newest entry
static const char *history_entry(size_t offset)
{
    size_t index = (g_historyNewest + CLI_HISTORY_DEPTH - (offset - 1U)) % CLI_HISTORY_DEPTH;

    return g_history[index];
}

// This function expects g_line to be terminated
static void history_add(void)
{
    if (g_length == 0U) return;
    if ((g_historyCount > 0U) && (strcmp(g_line, history_entry(1U)) == 0)) return;

    if (g_historyCount > 0U)
    {
        g_historyNewest = (g_historyNewest + 1U) % CLI_HISTORY_DEPTH;
    }

    memcpy(g_history[g_historyNewest], g_line, g_length + 1U);

    if (g_historyCount < CLI_HISTORY_DEPTH)
    {
        g_historyCount++;
    }
}

static void history_older(void)
{
    if (g_historyOffset >= g_historyCount)
    {
        write_text(TEXT_BELL);
        return;
    }

    if (g_historyOffset == 0U)
    {
        memcpy(g_draft, g_line, g_length);
        g_draft[g_length] = '\0';
    }

    g_historyOffset++;
    set_line(history_entry(g_historyOffset));
}

static void history_newer(void)
{
    if (g_historyOffset == 0U) return;

    g_historyOffset--;

    if (g_historyOffset == 0U)
    {
        set_line(g_draft);
    }
    else
    {
        set_line(history_entry(g_historyOffset));
    }
}

static bool is_match(const char *name)
{
    return strncmp(name, g_line, g_length) == 0;
}

static size_t common_prefix_length(const char *first, const char *second, size_t limit)
{
    size_t length = 0U;

    while ((length < limit) && (first[length] != '\0') && (first[length] == second[length]))
    {
        length++;
    }

    return length;
}

static void list_matches(void)
{
    const char *name = NULL;

    write_text("\n");
    for (size_t i = 0U; (name = g_candidate(i)) != NULL; i++)
    {
        if (is_match(name))
        {
            write_text(name);
            write_text("  ");
        }
    }
    write_text("\n");
}

// Completes the first word as far as the candidates agree. It lists the candidates when they no longer agree
static void complete(void)
{
    const char *name       = NULL;
    const char *firstMatch = NULL;
    size_t matchCount      = 0U;
    size_t commonLength    = 0U;

    // Completion only applies to the first word, and only when the cursor is at its end
    if ((g_candidate == NULL) || (g_cursor != g_length) || (memchr(g_line, ' ', g_length) != NULL))
    {
        write_text(TEXT_BELL);
        return;
    }

    for (size_t i = 0U; (name = g_candidate(i)) != NULL; i++)
    {
        if (!is_match(name)) continue;

        if (matchCount == 0U)
        {
            firstMatch   = name;
            commonLength = strlen(name);
        }
        else
        {
            commonLength = common_prefix_length(firstMatch, name, commonLength);
        }
        matchCount++;
    }

    if (matchCount == 0U)
    {
        write_text(TEXT_BELL);
        return;
    }

    if (commonLength > g_length)
    {
        for (size_t i = g_length; i < commonLength; i++)
        {
            insert_char(firstMatch[i]);
        }
    }
    else if (matchCount > 1U)
    {
        list_matches();
        refresh();
    }

    if (matchCount == 1U)
    {
        insert_char(' ');
    }
}

static void handle_sequence_end(char finalByte)
{
    switch (finalByte)
    {
        case 'A':
            history_older();
            break;
        case 'B':
            history_newer();
            break;
        case 'C':
            move_right();
            break;
        case 'D':
            move_left();
            break;
        case 'H':
            move_home();
            break;
        case 'F':
            move_end();
            break;
        case '~':
            if ((g_escapeNumber == CSI_HOME) || (g_escapeNumber == CSI_HOME_RXVT))
            {
                move_home();
            }
            else if ((g_escapeNumber == CSI_END) || (g_escapeNumber == CSI_END_RXVT))
            {
                move_end();
            }
            else if (g_escapeNumber == CSI_DELETE)
            {
                delete_at_cursor();
            }
            break;
        default:
            break;
    }
}

// Returns true when the byte belonged to an escape sequence and needs no further handling
static bool handle_escape(char value)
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
                // A modifier follows, as in Ctrl-Right. The key itself is still identified by the final byte
                g_escapeNumber = 0U;
            }
            else
            {
                g_escapeState = ESCAPE_NONE;
                handle_sequence_end(value);
            }
            return true;

        case ESCAPE_NONE:
        default:
            if (value != KEY_ESCAPE) return false;

            g_escapeState = ESCAPE_STARTED;
            return true;
    }
}

static bool accept_line(void)
{
    g_line[g_length] = '\0';
    history_add();
    g_isActive = false;
    write_text("\n");

    return true;
}

// ---- Public functions ----

void line_editor_init(const char *prompt, line_editor_write_t write, line_editor_candidate_t candidate)
{
    g_prompt    = prompt;
    g_write     = write;
    g_candidate = candidate;
}

void line_editor_start(void)
{
    g_length        = 0U;
    g_cursor        = 0U;
    g_historyOffset = 0U;
    g_escapeState   = ESCAPE_NONE;
    g_isActive      = true;
    refresh();
}

bool line_editor_input(char value)
{
    bool wasCarriageReturn = g_wasCarriageReturn;

    if (!g_isActive) return false;

    g_wasCarriageReturn = (value == KEY_CR);

    if (handle_escape(value)) return false;

    switch (value)
    {
        case KEY_CR:
            return accept_line();

        case KEY_LF:
            // A terminal that sends CR LF for Enter must not produce a second, empty line
            if (wasCarriageReturn) return false;

            return accept_line();

        case KEY_BACKSPACE:
        case KEY_DELETE:
            delete_before_cursor();
            break;

        case KEY_TAB:
            complete();
            break;

        case KEY_CTRL_A:
            move_home();
            break;

        case KEY_CTRL_E:
            move_end();
            break;

        case KEY_CTRL_U:
            clear_line();
            break;

        case KEY_CTRL_C:
            write_text("^C\n");
            line_editor_start();
            break;

        default:
            if ((value >= PRINTABLE_FIRST) && (value <= PRINTABLE_LAST))
            {
                insert_char(value);
            }
            break;
    }

    return false;
}

char *line_editor_line(void)
{
    return g_line;
}

void line_editor_hide(void)
{
    if (!g_isActive) return;

    write_text("\r" TEXT_ERASE_TO_END);
}

void line_editor_show(void)
{
    if (!g_isActive) return;

    refresh();
}
