/// @file
/// @brief Implements the boot screen

// Own header
#include "App_BootScreen.h"

// Services
#include "Srv_Cli.h"
#include "Srv_Version.h"

// OS layer
#include "Osal.h"

// Board support
#include "Bsp_Mcu.h"

// Standard library
#include <stddef.h>

#define LOGO_LINE_COUNT (sizeof(g_logo) / sizeof(g_logo[0]))
#define HZ_PER_MHZ      1000000U

// ---- Private variables ----

static const char *const g_logo[] = {
    "  _____",
    " |_   _|__  _ __ _   _ ___",
    "   | |/ _ \\| '__| | | / __|",
    "   | | (_) | |  | |_| \\__ \\",
    "   |_|\\___/|_|   \\__,_|___/",
};

// ---- Public functions ----

void App_BootScreen_Print(void)
{
    const Srv_Version_Info_t *version = Srv_Version_Get();

    Srv_Cli_Printf("\n");
    for (size_t i = 0U; i < LOGO_LINE_COUNT; i++)
    {
        Srv_Cli_Printf("%s\n", g_logo[i]);
    }

    Srv_Cli_Printf("\n");
    Srv_Cli_Printf("  Version   %s\n", version->string);
    Srv_Cli_Printf("  Commit    %s on %s, %s\n", version->gitHash, version->gitBranch, version->commitDate);
    Srv_Cli_Printf("  Board     %s\n", version->board);
    Srv_Cli_Printf("  CPU       %lu MHz\n", (unsigned long)(Bsp_Mcu_ClockHz() / HZ_PER_MHZ));
    Srv_Cli_Printf("  Kernel    %s\n", Osal_KernelName());
    Srv_Cli_Printf("  Compiler  %s\n", version->compiler);
    Srv_Cli_Printf("  Reset     %s\n", Bsp_Mcu_ResetReason());
    Srv_Cli_Printf("\n");
}
