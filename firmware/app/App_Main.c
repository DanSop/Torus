/// @file
/// @brief Entry point of the firmware. It brings up the microcontroller, creates the startup task and starts the
/// scheduler

// Application
#include "App_SystemStartup.h"

// OS layer
#include "Osal.h"

// Board support
#include "Bsp_Mcu.h"

// ---- Public functions ----

int main(void)
{
    if (!Bsp_Mcu_Init())
    {
        Bsp_Mcu_Halt();
    }

    Osal_Init(Bsp_Mcu_Halt, Bsp_Mcu_ClockHz());

    // The startup task initialises and starts every other task once the scheduler is running
    if (!App_SystemStartup_Create())
    {
        Bsp_Mcu_Halt();
    }

    Osal_Start();
}
