/// @file
/// @brief Implements the formatting and the level filtering of log lines

// Own header
#include "Log.h"

// Project configuration and OS layer
#include "TorusConfig.h"
#include "Osal.h"

// Standard library
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MS_PER_SECOND 1000U
#define LINE_END_SIZE 2U // One byte for the newline and one for the terminator

// ---- Private variables ----

static const char *const g_levelNames[LOG_LEVEL_COUNT] = {
    [LOG_LEVEL_ERROR] = "error",
    [LOG_LEVEL_WARN]  = "warn",
    [LOG_LEVEL_INFO]  = "info",
    [LOG_LEVEL_DEBUG] = "debug",
};

static const char g_levelLetters[LOG_LEVEL_COUNT] = {
    [LOG_LEVEL_ERROR] = 'E',
    [LOG_LEVEL_WARN]  = 'W',
    [LOG_LEVEL_INFO]  = 'I',
    [LOG_LEVEL_DEBUG] = 'D',
};

static Log_Sink_t g_sink;
static Log_Level_t g_level = LOG_LEVEL_INFO;

// ---- Public functions ----

void Log_Init(Log_Sink_t sink)
{
    g_sink = sink;
}

void Log_SetLevel(Log_Level_t level)
{
    if (level >= LOG_LEVEL_COUNT) return;

    g_level = level;
}

Log_Level_t Log_GetLevel(void)
{
    return g_level;
}

const char *Log_LevelName(Log_Level_t level)
{
    if (level >= LOG_LEVEL_COUNT) return "unknown";

    return g_levelNames[level];
}

bool Log_LevelFromName(const char *name, Log_Level_t *level)
{
    for (uint32_t i = 0U; i < LOG_LEVEL_COUNT; i++)
    {
        if (strcmp(name, g_levelNames[i]) == 0)
        {
            *level = (Log_Level_t)i;
            return true;
        }
    }

    return false;
}

void Log_Write(Log_Level_t level, const char *tag, const char *format, ...)
{
    char line[LOG_LINE_SIZE];
    va_list arguments;
    uint32_t nowMs = Osal_TimeMs();
    size_t length  = 0U;
    int written    = 0;

    if ((g_sink == NULL) || (level >= LOG_LEVEL_COUNT) || (level > g_level)) return;

    written = snprintf(line, sizeof(line), "[%5lu.%03lu] %c %s: ", (unsigned long)(nowMs / MS_PER_SECOND),
                       (unsigned long)(nowMs % MS_PER_SECOND), g_levelLetters[level], tag);
    if (written < 0) return;

    length = (size_t)written;
    if (length < (sizeof(line) - LINE_END_SIZE))
    {
        va_start(arguments, format);
        written = vsnprintf(&line[length], sizeof(line) - length, format, arguments);
        va_end(arguments);
        if (written < 0) return;

        length += (size_t)written;
    }

    // A line that did not fit is cut so that there is still room for its ending
    if (length > (sizeof(line) - LINE_END_SIZE))
    {
        length = sizeof(line) - LINE_END_SIZE;
    }

    line[length]      = '\n';
    line[length + 1U] = '\0';

    g_sink(line, length + 1U);
}
