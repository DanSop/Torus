# Architecture

## Layers

| Folder | Contents |
|---|---|
| `firmware/app` | The code for what this firmware does. This includes its tasks, its boot sequence and its console commands. |
| `firmware/services` | Reusable building blocks that do not contain any hardware-specific code. |
| `firmware/osal` | The operating system layer. It provides tasks, time, mutexes and semaphores through `os.h`. |
| `firmware/bsp` | The drivers. They are used through board-independent headers and each board has its own folder. |
| `firmware/util` | Small helper modules that do not depend on anything else. |
| `firmware/config` | The feature switches, the task sizes and the kernel configuration. |

The dependencies only point in one direction. The application uses the services, the OS layer and the board
interface. The services use the OS layer. Vendor driver headers are only included inside a board folder and the
kernel is only called from inside the OS layer.

The Makefile compiles each layer with its own include paths. Because of this the application code and the service
code cannot include a vendor header.

The drivers use the vendor HAL by default. They use the lighter LL functions in places where an interrupt handler
has to stay short. A peripheral is always driven by either the HAL or the LL functions and never by both.

## Boot

`main` brings up the clocks, creates the startup task and starts the scheduler. The startup task runs at the
highest priority and brings the system up in three stages: drivers, console and application. When the last stage
is complete the startup task ends itself. If a stage fails then the firmware stops with a fault that names the
stage.

## Tasks

Every task is one row in `app/task_table.c`. The priority and the stack size of each task are set in
`config/task_config.h`. All of the task memory is static. The `tasks` console command shows how much of each stack
has never been used.

## Console

The UART driver buffers both directions and it does not depend on the kernel. The console task passes the received
bytes to the line editor. When a line is finished it is passed to the command table. Log lines from any task are
written to the same terminal. If a log line arrives while a command is being typed then it is printed above the
prompt.

## Memory

There is no heap. All kernel objects are static and the allocator of the C library always fails. The kernel checks
the task stacks for overflow. The main stack is placed at the bottom of RAM. This means that an overflow of the
main stack causes a fault and does not overwrite data.

## Faults

CPU faults, failed kernel assertions, stack overflows and failed startup stages all end in `system_fault()`. This
function turns the fault LED on and prints the reason on the console. After that it halts so that a debugger can be
attached. It resets instead when `FAULT_RESET_ENABLE` is set in `config/config.h`.

## Adding things

- **Console command:** Add a handler and a table row in `app/commands.c`.
- **Task:** Add an id in `app/task_table.h`, add its sizes in `config/task_config.h` and add a row in
  `app/task_table.c`. Then start the task from the correct stage in `app/startup.c`.
- **Driver:** Add a header in `bsp/include` and add the implementation in the board folder. Then add the source
  file to `board.mk`.
- **Board:** Copy an existing board folder and build with `BOARD=<folder>`.
