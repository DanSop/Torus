/// @file
/// @brief Startup banner (logo, version, git commit, clock, kernel, reset cause)

#ifndef APP_BOOT_SCREEN_H_
#define APP_BOOT_SCREEN_H_

/// @brief Print boot banner via Srv_Cli_Printf() (call after Srv_Cli_Init())
void App_BootScreen_Print(void);

#endif // APP_BOOT_SCREEN_H_
