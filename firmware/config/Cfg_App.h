/// @file
/// @brief Holds the build configuration that every module shares: the feature switches and the project-wide
/// constants
///
/// Each switch is 0 or 1 and is tested with #if. A misspelt switch therefore produces a -Wundef warning and is not
/// silently treated as off

#ifndef CFG_APP_H_
#define CFG_APP_H_

#define CFG_LOG_DEBUG_ENABLE  1 ///< Setting this to 0 removes every SRV_LOG_DEBUG() call from the build
#define CFG_LOG_COLOR_ENABLE  1 ///< Setting this to 0 removes the colour codes from the log lines
#define CFG_DEBUG_TASK_ENABLE 1 ///< Setting this to 0 removes the debug task from the build

#define CFG_LOG_LINE_SIZE   160U ///< The longest log line in bytes. Longer lines are cut
#define CFG_LOG_QUEUE_DEPTH 16U  ///< The number of log lines that can wait for the terminal

#define CFG_CLI_LINE_SIZE     128U ///< The longest command line in bytes, including the terminator
#define CFG_CLI_HISTORY_DEPTH 8U   ///< The number of command lines that are remembered for the up and down keys
#define CFG_CLI_ARGS_MAX      8U   ///< The largest number of words in one command line, including the command name
#define CFG_CLI_OUTPUT_SIZE   160U ///< The longest text in bytes that one Srv_Cli_Printf() call can produce

#define CFG_HEARTBEAT_PERIOD_MS 1000U
#define CFG_DEBUG_PERIOD_MS     5000U

#endif // CFG_APP_H_
