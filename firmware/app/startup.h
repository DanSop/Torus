/// @file
/// @brief Startup task: brings the firmware up stage by stage, then ends itself
///
/// It runs at the highest priority, so the tasks it creates only start once it is done. A stage that fails stops
/// the firmware with a fault that names the stage. To add something to the boot sequence, add it to the stage
/// it belongs to in startup.c, or add a stage

#ifndef STARTUP_H_
#define STARTUP_H_

/// @brief Task entry. Created from the task table by main()
void startup_task(void *argument);

#endif // STARTUP_H_
