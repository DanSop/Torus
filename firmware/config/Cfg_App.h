/// @file
/// @brief Project-wide feature switches and sizing constants
///
/// Feature switches are 0 or 1 and tested with #if so typos fail under -Wundef

#ifndef CFG_APP_H_
#define CFG_APP_H_

#define CFG_LOG_DEBUG_ENABLE  1 ///< 0 compiles out SRV_LOG_DEBUG() calls
#define CFG_LOG_COLOR_ENABLE  1
#define CFG_DEBUG_TASK_ENABLE 1

#define CFG_LOG_LINE_SIZE   160U ///< Bytes; longer lines are truncated
#define CFG_LOG_QUEUE_DEPTH 16U

#define CFG_CLI_LINE_SIZE     128U ///< Bytes, including NUL terminator
#define CFG_CLI_HISTORY_DEPTH 8U
#define CFG_CLI_ARGS_MAX      8U   ///< Tokens, including command name
#define CFG_CLI_OUTPUT_SIZE   160U ///< Bytes per Srv_Cli_Printf() call

#define CFG_HEARTBEAT_PERIOD_MS 1000U
#define CFG_DEBUG_PERIOD_MS     5000U

#endif // CFG_APP_H_
