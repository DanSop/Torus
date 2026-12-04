/// @file
/// @brief Implements the formatting and the level filtering of log lines

// Own header
#include "Srv_Log.h"

// Project configuration and OS layer
#include "Cfg_App.h"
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

static const char *const g_levelNames[SRV_LOG_LEVEL_COUNT] = {
    [SRV_LOG_LEVEL_ERROR] = "error",
    [SRV_LOG_LEVEL_WARN]  = "warn",
    [SRV_LOG_LEVEL_INFO]  = "info",
    [SRV_LOG_LEVEL_DEBUG] = "debug",
};

static const char g_levelLetters[SRV_LOG_LEVEL_COUNT] = {
    [SRV_LOG_LEVEL_ERROR] = 'E',
    [SRV_LOG_LEVEL_WARN]  = 'W',
    [SRV_LOG_LEVEL_INFO]  = 'I',
    [SRV_LOG_LEVEL_DEBUG] = 'D',
};

static Srv_Log_Sink_t g_sink;
static Srv_Log_Level_t g_level = SRV_LOG_LEVEL_INFO;

// ---- Public functions ----

void Srv_Log_Init(Srv_Log_Sink_t sink)
{
    g_sink = sink;
}

void Srv_Log_SetLevel(Srv_Log_Level_t level)
{
    if (level >= SRV_LOG_LEVEL_COUNT) return;

    g_level = level;
}

Srv_Log_Level_t Srv_Log_GetLevel(void)
{
    return g_level;
}

const char *Srv_Log_LevelName(Srv_Log_Level_t level)
{
    if (level >= SRV_LOG_LEVEL_COUNT) return "unknown";

    return g_levelNames[level];
}

bool Srv_Log_LevelFromName(const char *name, Srv_Log_Level_t *level)
{
    for (uint32_t i = 0U; i < SRV_LOG_LEVEL_COUNT; i++)
    {
        if (strcmp(name, g_levelNames[i]) == 0)
        {
            *level = (Srv_Log_Level_t)i;
            return true;
        }
    }

    return false;
}

void Srv_Log_Write(Srv_Log_Level_t level, const char *tag, const char *format, ...)
{
    char line[CFG_LOG_LINE_SIZE];
    va_list arguments;
    uint32_t nowMs = Osal_TimeMs();
    size_t length  = 0U;
    int written    = 0;

    if ((g_sink == NULL) || (level >= SRV_LOG_LEVEL_COUNT) || (level > g_level)) return;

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
