/// @file
/// @brief Build configuration every module shares: feature switches and project-wide constants
///
/// Each switch is 0 or 1 and is tested with #if, so a misspelt switch is a -Wundef warning instead of being
/// silently off. A build overrides a switch with -D, for example -DLOG_DEBUG_ENABLE=0

#ifndef CONFIG_H_
#define CONFIG_H_

#ifndef FAULT_RESET_ENABLE
#define FAULT_RESET_ENABLE 0 ///< 1 resets after a fatal error; 0 halts so a debugger can inspect it
#endif

#ifndef LOG_DEBUG_ENABLE
#define LOG_DEBUG_ENABLE 1 ///< 0 compiles every LOG_DEBUG() call out
#endif

#define LOG_LINE_SIZE 160U ///< Longest log line in bytes, longer ones are cut

#define CLI_PROMPT        "torus> "
#define CLI_LINE_SIZE     128U ///< Longest command line in bytes, including the terminator
#define CLI_HISTORY_DEPTH 8U   ///< Command lines remembered for the up and down keys
#define CLI_ARGS_MAX      8U   ///< Words in one command line, the command name included
#define CLI_OUTPUT_SIZE   160U ///< Longest text one cli_printf() call can produce, in bytes

#define HEARTBEAT_PERIOD_MS 1000U

#endif // CONFIG_H_
