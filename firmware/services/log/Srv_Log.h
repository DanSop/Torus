/// @file
/// @brief Non-blocking, timestamped, level-filtered logger
///
/// Format: `[   12.345] INFO  tag: message` (optional ANSI level colors via CFG_LOG_COLOR_ENABLE).
/// Producers format directly into a fixed slot queue without blocking; full queues drop and increment
/// Srv_Log_DroppedCount(). One consumer drains lines via Srv_Log_SendNext(). Task context only (no ISR logging).

#ifndef SRV_LOG_H_
#define SRV_LOG_H_

// Project configuration
#include "Cfg_App.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// @brief Log severity (most severe first)
typedef enum Srv_Log_Level
{
    SRV_LOG_LEVEL_ERROR,
    SRV_LOG_LEVEL_WARN,
    SRV_LOG_LEVEL_INFO,
    SRV_LOG_LEVEL_DEBUG,
    SRV_LOG_LEVEL_COUNT,
} Srv_Log_Level_t;

/// @brief Output sink invoked with each NUL-terminated line ending in '\n'
typedef void (*Srv_Log_Sink_t)(const char *line, size_t length);

/// @brief Callback invoked after a slot is committed to wake the consumer task
/// @warning Runs in the logging task; must not block
typedef void (*Srv_Log_Notify_t)(void);

/// @brief Register output sink (lines logged beforehand are dropped)
/// @note Synchronous pass-through until Srv_Log_StartQueue() is called (for early single-threaded startup)
void Srv_Log_Init(Srv_Log_Sink_t sink);

/// @brief Switch from synchronous startup mode to non-blocking queued mode
void Srv_Log_StartQueue(Srv_Log_Notify_t notify);

/// @brief Drain the oldest ready line to the sink
/// @return false if the head slot is empty or still being formatted
/// @warning Single consumer task only
bool Srv_Log_SendNext(void);

/// @brief Total lines dropped due to a full queue
uint32_t Srv_Log_DroppedCount(void);

/// @brief Set runtime log level threshold
void Srv_Log_SetLevel(Srv_Log_Level_t level);

/// @brief Current runtime log level threshold
Srv_Log_Level_t Srv_Log_GetLevel(void);

/// @brief Lower-case name for a log level
const char *Srv_Log_LevelName(Srv_Log_Level_t level);

/// @brief Case-insensitive level name lookup
/// @param[out] level Written only on true return
/// @return false if unrecognized
bool Srv_Log_LevelFromName(const char *name, Srv_Log_Level_t *level);

/// @brief Format and enqueue one log line (prefer SRV_LOG_* macros)
/// @param[in] tag Short module tag
/// @param[in] format printf format string (trailing '\n' is appended automatically)
void Srv_Log_Write(Srv_Log_Level_t level, const char *tag, const char *format, ...)
    __attribute__((format(printf, 3, 4)));

#define SRV_LOG_ERROR(tag, ...) Srv_Log_Write(SRV_LOG_LEVEL_ERROR, (tag), __VA_ARGS__)
#define SRV_LOG_WARN(tag, ...)  Srv_Log_Write(SRV_LOG_LEVEL_WARN, (tag), __VA_ARGS__)
#define SRV_LOG_INFO(tag, ...)  Srv_Log_Write(SRV_LOG_LEVEL_INFO, (tag), __VA_ARGS__)

#if CFG_LOG_DEBUG_ENABLE
#define SRV_LOG_DEBUG(tag, ...) Srv_Log_Write(SRV_LOG_LEVEL_DEBUG, (tag), __VA_ARGS__)
#else
#define SRV_LOG_DEBUG(tag, ...) ((void)0)
#endif

#endif // SRV_LOG_H_
