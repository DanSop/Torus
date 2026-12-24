/// @file
/// @brief Console task: sole UART writer handling CLI input/output and draining queued log lines
///
/// Uses polled UART TX during early startup before the console task runs, then switches to interrupt-driven TX.
/// Async log lines hide and redraw any active command prompt automatically.

#ifndef APP_CONSOLE_TASK_H_
#define APP_CONSOLE_TASK_H_

// Application
#include "App_Task.h"

// Standard library
#include <stdbool.h>

/// @brief Initialize CLI/log in synchronous polled mode and print the boot banner
/// @warning Call once from main(), after Bsp_Uart_Init() and before Osal_Start()
void App_ConsoleTask_EarlyInit(void);

/// @brief Create console OSAL synchronization objects
/// @return false on kernel error
bool App_ConsoleTask_Init(void);

/// @brief Bind UART RX callback, create console task, and enable queued logging
/// @return false on kernel error
bool App_ConsoleTask_Start(void);

/// @brief Read-only console task context
const App_Task_Context_t *App_ConsoleTask_Context(void);

#endif // APP_CONSOLE_TASK_H_
