/// @file
/// @brief Firmware entry point: MCU/UART bring-up, early console, startup task, and scheduler launch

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

    // Synchronous polled console active from here for boot screen and early startup logs
    App_ConsoleTask_EarlyInit();

    // Deferred InitAll()/StartAll() runs inside the startup task once the scheduler unmasks IRQs
    if (!App_SystemStartup_Create())
    {
        SRV_LOG_ERROR(LOG_TAG, "the startup task could not be created");
        Bsp_Mcu_Halt();
    }

    SRV_LOG_INFO(LOG_TAG, "starting the scheduler");
    Osal_Start();
}
