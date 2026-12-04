/// @file
/// @brief Entry point of the firmware. It brings up the microcontroller, creates the startup task and starts the
/// scheduler

// Application
#include "SysStartup.h"

// OS layer
#include "Osal.h"

// Board support
#include "Mcu.h"

// ---- Public functions ----

int main(void)
{
    if (!Mcu_Init())
    {
        Mcu_Halt();
    }

    Osal_Init(Mcu_Halt, Mcu_ClockHz());

    // The startup task initialises and starts every other task once the scheduler is running
    if (!SysStartup_Create())
    {
        Mcu_Halt();
    }

    Osal_Start();
}
