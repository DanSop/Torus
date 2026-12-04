/// @file
/// @brief Implements the startup task, which brings the firmware up in stages and then ends itself
///
/// The startup task runs at the highest priority, so the tasks that it creates only start once it has finished.
/// If a stage fails, the firmware stops. To add something to the boot sequence, add it to the appropriate stage in
/// startup.c or add a new stage

#ifndef STARTUP_H_
#define STARTUP_H_

/// @brief Entry function of the startup task. main() creates the task from the task table
void startup_task(void *argument);

#endif // STARTUP_H_
