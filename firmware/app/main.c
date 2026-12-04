/// @file
/// @brief Entry point of the firmware. It brings up the board, creates the startup task and starts the scheduler

// Application
#include "task_table.h"

// OS layer
#include "os.h"

// Board support
#include "system.h"

// ---- Public functions ----

int main(void)
{
    if (!system_init())
    {
        system_fault();
    }

    os_init(system_fault, system_clock_hz());

    // The startup task brings up everything else once the scheduler is running
    if (!task_table_start(TASK_STARTUP))
    {
        system_fault();
    }

    os_start();
}
