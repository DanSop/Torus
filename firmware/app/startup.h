/// @file
/// @brief Implements the startup task, which initialises and creates every application task and then ends itself
///
/// main() creates the startup task before it starts the scheduler. The startup task runs at a higher priority than
/// every application task, so no application task runs until all of them have been initialised and created. If a
/// task cannot be initialised or created, the firmware stops

#ifndef STARTUP_H_
#define STARTUP_H_

// Standard library
#include <stdbool.h>

/// @brief Creates the startup task
/// @return false if the kernel rejected the task
/// @warning Call this function once, before the scheduler is started
bool startup_create(void);

#endif // STARTUP_H_
