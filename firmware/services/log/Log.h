/// @file
/// @brief Provides log lines with a level and a timestamp. The lines are sent to the sink that the application
/// registers
///
/// A line has the form `[   12.345] I startup: console ready`. It contains the seconds since start, the level
/// letter, the tag and the message. Any task may log. Interrupt handlers must not log

#ifndef LOG_H_
#define LOG_H_

// Project configuration
#include "TorusConfig.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Defines the severity of a line, with the most severe level first
typedef enum Log_Level
{
    LOG_LEVEL_ERROR,
    LOG_LEVEL_WARN,
    LOG_LEVEL_INFO,
    LOG_LEVEL_DEBUG,
    LOG_LEVEL_COUNT,
} Log_Level_t;

/// @brief Function that receives each finished line. The line ends with a newline and a terminator
typedef void (*Log_Sink_t)(const char *line, size_t length);

/// @brief Sets the sink that receives the lines. Lines that are logged before this call are dropped
void Log_Init(Log_Sink_t sink);

/// @brief Sets the least severe level that is still printed
void Log_SetLevel(Log_Level_t level);

/// @brief Returns the least severe level that is printed
Log_Level_t Log_GetLevel(void);

/// @brief Returns the lower-case name of a level, as the `log` command accepts it
const char *Log_LevelName(Log_Level_t level);

/// @brief Finds a level by its name
/// @param[out] level Receives the level. It is only written when the function returns true
/// @return false if no level has that name
bool Log_LevelFromName(const char *name, Log_Level_t *level);

/// @brief Formats and sends one line. Use the LOG_ macros instead of calling this directly
/// @param[in] tag The short name of the module that logs
/// @param[in] format The printf format string, without a line ending
void Log_Write(Log_Level_t level, const char *tag, const char *format, ...) __attribute__((format(printf, 3, 4)));

#define LOG_ERROR(tag, ...) Log_Write(LOG_LEVEL_ERROR, (tag), __VA_ARGS__)
#define LOG_WARN(tag, ...)  Log_Write(LOG_LEVEL_WARN, (tag), __VA_ARGS__)
#define LOG_INFO(tag, ...)  Log_Write(LOG_LEVEL_INFO, (tag), __VA_ARGS__)

#if LOG_DEBUG_ENABLE
#define LOG_DEBUG(tag, ...) Log_Write(LOG_LEVEL_DEBUG, (tag), __VA_ARGS__)
#else
#define LOG_DEBUG(tag, ...)
#endif

#endif // LOG_H_
