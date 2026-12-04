/// @file
/// @brief Prints the boot screen: the Torus logo and the system information

#ifndef APP_BOOT_SCREEN_H_
#define APP_BOOT_SCREEN_H_

/// @brief Prints the logo and the system information to the terminal
/// @warning Call this function after the command line has been set up, because it prints through the command line
void App_BootScreen_Print(void);

#endif // APP_BOOT_SCREEN_H_
