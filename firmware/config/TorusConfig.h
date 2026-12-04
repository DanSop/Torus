/// @file
/// @brief Holds the build configuration that every module shares: the feature switches and the project-wide
/// constants
///
/// Each switch is 0 or 1 and is tested with #if. A misspelt switch therefore produces a -Wundef warning and is not
/// silently treated as off. A build can override a switch with -D, for example -DLOG_DEBUG_ENABLE=0

#ifndef TORUS_CONFIG_H_
#define TORUS_CONFIG_H_

#ifndef LOG_DEBUG_ENABLE
#define LOG_DEBUG_ENABLE 1 ///< Setting this to 0 removes every LOG_DEBUG() call from the build
#endif

#define LOG_LINE_SIZE 160U ///< The longest log line in bytes. Longer lines are cut

#define CLI_PROMPT        "torus> "
#define CLI_LINE_SIZE     128U ///< The longest command line in bytes, including the terminator
#define CLI_HISTORY_DEPTH 8U   ///< The number of command lines that are remembered for the up and down keys
#define CLI_ARGS_MAX      8U   ///< The largest number of words in one command line, including the command name
#define CLI_OUTPUT_SIZE   160U ///< The longest text in bytes that one Cli_Printf() call can produce

#define HEARTBEAT_PERIOD_MS 1000U

#endif // TORUS_CONFIG_H_
