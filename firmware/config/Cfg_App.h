/// @file
/// @brief Project-wide feature switches and sizing constants
///
/// Feature switches are 0 or 1 and tested with #if so typos fail under -Wundef.

#ifndef CFG_APP_H_
#define CFG_APP_H_

#define CFG_LOG_DEBUG_ENABLE  1 ///< 0 strips SRV_LOG_DEBUG() calls at compile time
#define CFG_LOG_COLOR_ENABLE  1 ///< 0 disables ANSI level colors in log output
#define CFG_DEBUG_TASK_ENABLE 1 ///< 0 omits the debug task from the build

#define CFG_LOG_LINE_SIZE   160U ///< Max log line length in bytes (longer lines truncate)
#define CFG_LOG_QUEUE_DEPTH 16U  ///< Queued log line capacity

#define CFG_CLI_LINE_SIZE     128U ///< Max input line buffer in bytes, including NUL
#define CFG_CLI_HISTORY_DEPTH 8U   ///< Command history ring depth
#define CFG_CLI_ARGS_MAX      8U   ///< Max tokens per command line, including command name
#define CFG_CLI_OUTPUT_SIZE   160U ///< Max formatted output per Srv_Cli_Printf() call in bytes

#define CFG_HEARTBEAT_PERIOD_MS 1000U
#define CFG_DEBUG_PERIOD_MS     5000U

#endif // CFG_APP_H_
