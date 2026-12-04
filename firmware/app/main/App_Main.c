/// @file
/// @brief Entry point of the firmware. It brings up the microcontroller and the terminal, creates the startup task
/// and starts the scheduler

// Application
#include "App_ConsoleTask.h"
#include "App_SystemStartup.h"

// Services
#include "Srv_Log.h"

// OS layer
#include "Osal.h"

// Board support
#include "Bsp_Mcu.h"
#include "Bsp_Uart.h"

#define LOG_TAG "main"

// ---- Public functions ----

int main(void)
{
    if (!Bsp_Mcu_Init())
    {
        Bsp_Mcu_Halt();
    }

    Osal_Init(Bsp_Mcu_Halt, Bsp_Mcu_ClockHz());

    if (!Bsp_Uart_Init())
    {
        Bsp_Mcu_Halt();
    }

    // The terminal works from here on, so the boot screen and the log lines of the startup are visible
    App_ConsoleTask_EarlyInit();

    // The startup task initialises and starts every other task once the scheduler is running
    if (!App_SystemStartup_Create())
    {
        SRV_LOG_ERROR(LOG_TAG, "the startup task could not be created");
        Bsp_Mcu_Halt();
    }

    SRV_LOG_INFO(LOG_TAG, "starting the scheduler");
    Osal_Start();
}
