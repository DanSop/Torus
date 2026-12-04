/// @file
/// @brief Provides log lines with a level and a timestamp. The lines are sent to the sink that the application
/// registers
///
/// A line has the form `[   12.345] I startup: console ready`. It contains the seconds since start, the level
/// letter, the tag and the message. Any task may log. Interrupt handlers must not log

#ifndef LOG_H_
#define LOG_H_

// Project configuration
#include "config.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Defines the severity of a line, with the most severe level first
typedef enum log_level
{
    LOG_LEVEL_ERROR,
    LOG_LEVEL_WARN,
    LOG_LEVEL_INFO,
    LOG_LEVEL_DEBUG,
    LOG_LEVEL_COUNT,
} log_level_t;

/// @brief Function that receives each finished line. The line ends with a newline and a terminator
typedef void (*log_sink_t)(const char *line, size_t length);

/// @brief Sets the sink that receives the lines. Lines that are logged before this call are dropped
void log_init(log_sink_t sink);

/// @brief Sets the least severe level that is still printed
void log_set_level(log_level_t level);

/// @brief Returns the least severe level that is printed
log_level_t log_get_level(void);

/// @brief Returns the lower-case name of a level, as the `log` command accepts it
const char *log_level_name(log_level_t level);

/// @brief Finds a level by its name
/// @param[out] level Receives the level. It is only written when the function returns true
/// @return false if no level has that name
bool log_level_from_name(const char *name, log_level_t *level);

/// @brief Formats and sends one line. Use the LOG_ macros instead of calling this directly
/// @param[in] tag The short name of the module that logs
/// @param[in] format The printf format string, without a line ending
void log_write(log_level_t level, const char *tag, const char *format, ...) __attribute__((format(printf, 3, 4)));

#define LOG_ERROR(tag, ...) log_write(LOG_LEVEL_ERROR, (tag), __VA_ARGS__)
#define LOG_WARN(tag, ...)  log_write(LOG_LEVEL_WARN, (tag), __VA_ARGS__)
#define LOG_INFO(tag, ...)  log_write(LOG_LEVEL_INFO, (tag), __VA_ARGS__)

#if LOG_DEBUG_ENABLE
#define LOG_DEBUG(tag, ...) log_write(LOG_LEVEL_DEBUG, (tag), __VA_ARGS__)
#else
#define LOG_DEBUG(tag, ...)
#endif

#endif // LOG_H_
