/// @file
/// @brief Non-blocking slot-queued logger implementation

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
#include <strings.h>

#define MS_PER_SECOND 1000U
#define LINE_END_SIZE 2U // '\n' + '\0'

#if CFG_LOG_COLOR_ENABLE
#define COLOR_RED    "\x1b[31m"
#define COLOR_YELLOW "\x1b[33m"
#define COLOR_GREEN  "\x1b[32m"
#define COLOR_CYAN   "\x1b[36m"
#define COLOR_RESET  "\x1b[0m"
#else
#define COLOR_RED    ""
#define COLOR_YELLOW ""
#define COLOR_GREEN  ""
#define COLOR_CYAN   ""
#define COLOR_RESET  ""
#endif

typedef struct LogSlot
{
    char line[CFG_LOG_LINE_SIZE];
    size_t length;
    bool isReady; // Committed by producer; accessed under critical section
} LogSlot_t;

// ---- Private variables ----

static const char *const g_levelNames[SRV_LOG_LEVEL_COUNT] = {
    [SRV_LOG_LEVEL_ERROR] = "error",
    [SRV_LOG_LEVEL_WARN]  = "warn",
    [SRV_LOG_LEVEL_INFO]  = "info",
    [SRV_LOG_LEVEL_DEBUG] = "debug",
};

static const char *const g_levelLabels[SRV_LOG_LEVEL_COUNT] = {
    [SRV_LOG_LEVEL_ERROR] = "ERROR",
    [SRV_LOG_LEVEL_WARN]  = "WARN",
    [SRV_LOG_LEVEL_INFO]  = "INFO",
    [SRV_LOG_LEVEL_DEBUG] = "DEBUG",
};

static const char *const g_levelColors[SRV_LOG_LEVEL_COUNT] = {
    [SRV_LOG_LEVEL_ERROR] = COLOR_RED,
    [SRV_LOG_LEVEL_WARN]  = COLOR_YELLOW,
    [SRV_LOG_LEVEL_INFO]  = COLOR_GREEN,
    [SRV_LOG_LEVEL_DEBUG] = COLOR_CYAN,
};

static Srv_Log_Sink_t g_sink;
static Srv_Log_Notify_t g_notify; // NULL while in synchronous startup mode
static Srv_Log_Level_t g_level = SRV_LOG_LEVEL_INFO;

// Multi-producer, single-consumer slot ring; indices and counters protected by critical section
static LogSlot_t g_slots[CFG_LOG_QUEUE_DEPTH];
static size_t g_writeIndex;
static size_t g_readIndex;
static size_t g_usedCount;
static uint32_t g_droppedCount;

// ---- Private functions ----

// Reserve next slot and capture timestamp atomically; returns NULL and increments drop count if full
static LogSlot_t *ReserveSlot(uint32_t *timeMs)
{
    LogSlot_t *slot = NULL;
    uint32_t state  = Osal_CriticalEnter();

    // Timestamp inside the critical section keeps slot order monotonic
    *timeMs = Osal_TimeMs();

    if (g_usedCount < CFG_LOG_QUEUE_DEPTH)
    {
        slot         = &g_slots[g_writeIndex];
        g_writeIndex = (g_writeIndex + 1U) % CFG_LOG_QUEUE_DEPTH;
        g_usedCount++;
    }
    else
    {
        g_droppedCount++;
    }

    Osal_CriticalExit(state);

    return slot;
}

static void SetReady(LogSlot_t *slot)
{
    uint32_t state = Osal_CriticalEnter();

    slot->isReady = true;
    Osal_CriticalExit(state);
}

static bool IsReady(const LogSlot_t *slot)
{
    uint32_t state = Osal_CriticalEnter();
    bool isReady   = slot->isReady;

    Osal_CriticalExit(state);

    return isReady;
}

static void ReleaseSlot(LogSlot_t *slot)
{
    uint32_t state = Osal_CriticalEnter();

    slot->isReady = false;
    g_readIndex   = (g_readIndex + 1U) % CFG_LOG_QUEUE_DEPTH;
    g_usedCount--;
    Osal_CriticalExit(state);
}

// ---- Public functions ----

void Srv_Log_Init(Srv_Log_Sink_t sink)
{
    g_sink = sink;
}

void Srv_Log_StartQueue(Srv_Log_Notify_t notify)
{
    g_notify = notify;
}

bool Srv_Log_SendNext(void)
{
    LogSlot_t *slot = &g_slots[g_readIndex];

    // Head-of-line blocks until ready so output stays strictly ordered by reservation/timestamp
    if (!IsReady(slot)) return false;

    g_sink(slot->line, slot->length);
    ReleaseSlot(slot);

    return true;
}

uint32_t Srv_Log_DroppedCount(void)
{
    return g_droppedCount;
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
        if (strcasecmp(name, g_levelNames[i]) == 0)
        {
            *level = (Srv_Log_Level_t)i;
            return true;
        }
    }

    return false;
}

void Srv_Log_Write(Srv_Log_Level_t level, const char *tag, const char *format, ...)
{
    LogSlot_t *slot = NULL;
    va_list arguments;
    uint32_t timeMs = 0U;
    size_t length   = 0U;
    int written     = 0;

    if ((g_sink == NULL) || (level >= SRV_LOG_LEVEL_COUNT) || (level > g_level)) return;

    slot = ReserveSlot(&timeMs);
    if (slot == NULL) return;

    written =
        snprintf(slot->line, sizeof(slot->line), "[%5lu.%03lu] %s%-5s%s %s: ", (unsigned long)(timeMs / MS_PER_SECOND),
                 (unsigned long)(timeMs % MS_PER_SECOND), g_levelColors[level], g_levelLabels[level], COLOR_RESET, tag);
    if (written > 0)
    {
        length = (size_t)written;
    }

    if (length < (sizeof(slot->line) - LINE_END_SIZE))
    {
        va_start(arguments, format);
        written = vsnprintf(&slot->line[length], sizeof(slot->line) - length, format, arguments);
        va_end(arguments);

        // Reserved slot must always be committed; ignore formatting errors and emit header only
        if (written > 0)
        {
            length += (size_t)written;
        }
    }

    // Truncate while preserving space for '\n' and '\0'
    if (length > (sizeof(slot->line) - LINE_END_SIZE))
    {
        length = sizeof(slot->line) - LINE_END_SIZE;
    }

    slot->line[length]      = '\n';
    slot->line[length + 1U] = '\0';
    slot->length            = length + 1U;
    SetReady(slot);

    if (g_notify != NULL)
    {
        g_notify();
    }
    else
    {
        Srv_Log_SendNext();
    }
}
