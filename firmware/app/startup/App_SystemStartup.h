/// @file
/// @brief Two-phase startup task (InitAll -> StartAll -> self-delete)
///
/// Runs at CFG_TASK_STARTUP_PRIORITY (highest app priority) so no other task executes before all tasks are started.
/// Any Init/Start failure drains pending logs and halts via Bsp_Mcu_Halt().

#ifndef APP_SYSTEM_STARTUP_H_
#define APP_SYSTEM_STARTUP_H_

// Standard library
#include <stdbool.h>

/// @brief Create the startup task
/// @return false on kernel error
/// @warning Call once before Osal_Start()
bool App_SystemStartup_Create(void);

#endif // APP_SYSTEM_STARTUP_H_
