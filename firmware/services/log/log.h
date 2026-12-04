/// @file
/// @brief Levelled, timestamped log lines, sent to whatever sink the application registers
///
/// A line looks like `[   12.345] I startup: console ready`: seconds since start, level letter, tag, message.
/// Any task may log. Interrupt handlers may not

#ifndef LOG_H_
#define LOG_H_

// Project configuration
#include "config.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>

/// @brief Severity of a line, most severe first
typedef enum log_level
{
    LOG_LEVEL_ERROR,
    LOG_LEVEL_WARN,
    LOG_LEVEL_INFO,
    LOG_LEVEL_DEBUG,
    LOG_LEVEL_COUNT,
} log_level_t;

/// @brief Receives each finished line, ending in a newline and a terminator
typedef void (*log_sink_t)(const char *line, size_t length);

/// @brief Sets where lines go. Lines logged before this call are dropped
void log_init(log_sink_t sink);

/// @brief Sets the least severe level that is still printed
void log_set_level(log_level_t level);

/// @brief The least severe level that is printed
log_level_t log_get_level(void);

/// @brief Lower-case name of a level, as the `log` command takes it
const char *log_level_name(log_level_t level);

/// @brief Finds a level by its name
/// @param[out] level Written only when the function returns true
/// @return false when no level has that name
bool log_level_from_name(const char *name, log_level_t *level);

/// @brief Formats and sends one line. Use the LOG_ macros instead of calling this directly
/// @param[in] tag Short name of the module that logs
/// @param[in] format printf format, without a line ending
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
