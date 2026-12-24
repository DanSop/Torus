/// @file
/// @brief Provides log lines with a level and a timestamp. The lines are sent to the sink that the application
/// registers
///
/// A line has the form `[   12.345] INFO  startup: console ready`. It contains the seconds since start, the level,
/// the tag and the message. The level is printed in colour when CFG_LOG_COLOR_ENABLE is set.
///
/// Logging never waits for the output. The line is formatted straight into a queue, and one task takes the lines out
/// with Srv_Log_SendNext(). A line that finds the queue full is dropped and counted. Any task may log. Interrupt
/// handlers must not log

#ifndef SRV_LOG_H_
#define SRV_LOG_H_

// Project configuration
#include "Cfg_App.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// @brief Defines the severity of a line, with the most severe level first
typedef enum Srv_Log_Level
{
    SRV_LOG_LEVEL_ERROR,
    SRV_LOG_LEVEL_WARN,
    SRV_LOG_LEVEL_INFO,
    SRV_LOG_LEVEL_DEBUG,
    SRV_LOG_LEVEL_COUNT,
} Srv_Log_Level_t;

/// @brief Function that receives each finished line. The line ends with a newline and a terminator
typedef void (*Srv_Log_Sink_t)(const char *line, size_t length);

/// @brief Function that is called after a line has been queued, to wake the task that calls Srv_Log_SendNext()
/// @warning The function runs in the task that logs, so it must not block
typedef void (*Srv_Log_Notify_t)(void);

/// @brief Sets the sink that receives the lines. Lines that are logged before this call are dropped
/// @note Until Srv_Log_StartQueue() is called, each line is sent to the sink at once by the code that logs it. This
/// is meant for the startup, when only one thread of execution logs
void Srv_Log_Init(Srv_Log_Sink_t sink);

/// @brief Leaves the lines in the queue from now on, so that logging no longer waits for the sink
void Srv_Log_StartQueue(Srv_Log_Notify_t notify);

/// @brief Sends the oldest queued line to the sink
/// @return false if no line was ready
/// @warning Only one task may call this function
bool Srv_Log_SendNext(void);

/// @brief Returns the number of lines that were dropped because the queue was full
uint32_t Srv_Log_DroppedCount(void);

/// @brief Sets the least severe level that is still printed
void Srv_Log_SetLevel(Srv_Log_Level_t level);

/// @brief Returns the least severe level that is printed
Srv_Log_Level_t Srv_Log_GetLevel(void);

/// @brief Returns the lower-case name of a level, as the `log` command accepts it
const char *Srv_Log_LevelName(Srv_Log_Level_t level);

/// @brief Finds a level by its name, without regard to upper and lower case
/// @param[out] level Receives the level. It is only written when the function returns true
/// @return false if no level has that name
bool Srv_Log_LevelFromName(const char *name, Srv_Log_Level_t *level);

/// @brief Formats and sends one line. Use the SRV_LOG_ macros instead of calling this directly
/// @param[in] tag The short name of the module that logs
/// @param[in] format The printf format string, without a line ending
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
