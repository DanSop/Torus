// Application
#include "task_table.h"

// OS layer
#include "os.h"

// Board support
#include "system.h"

int main(void)
{
    if (!system_init())
    {
        system_fault("clock setup failed");
    }

    os_init(system_fault, system_clock_hz());

    // Everything else is brought up by the startup task, once the scheduler runs
    if (!task_table_start(TASK_STARTUP))
    {
        system_fault("startup task was not created");
    }

    os_start();
}
