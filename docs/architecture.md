# Architecture

## Layers

| Folder | Holds |
|---|---|
| `firmware/app` | What this firmware does: its tasks, boot sequence and console commands |
| `firmware/services` | Reusable building blocks with no hardware in them |
| `firmware/osal` | Tasks, time, mutexes and semaphores behind `os.h` |
| `firmware/bsp` | Drivers behind board-independent headers, one folder per board |
| `firmware/util` | Small helpers with no dependencies |
| `firmware/config` | Feature switches, task sizes, kernel configuration |

Dependencies point one way: the application uses services, the OS layer and the board interface. Services use the
OS layer. Only a board folder includes vendor driver headers, and only the OS layer calls the kernel.

The Makefile compiles each layer with its own include paths, so application and service code cannot include a
vendor header.

Drivers use the vendor HAL by default, and the lighter LL functions where an interrupt handler has to stay short.
A peripheral is driven by one or the other, never both.

## Boot

`main` brings up the clocks, creates the startup task and starts the scheduler. The startup task runs at the
highest priority and brings the system up in stages (drivers, console, application), then ends itself. A stage
that fails stops the firmware with a fault that names it.

## Tasks

Every task is a row in `app/task_table.c`, with its priority and stack size in `config/task_config.h`. All task
memory is static. The `tasks` console command shows how much of each stack has never been used.

## Console

The UART driver buffers both directions and has no kernel dependency. The console task feeds received bytes to
the line editor, and a finished line to the command table. Log lines from any task share the terminal; one that
arrives while a command is being typed is printed above the prompt.

## Memory

There is no heap: kernel objects are static and the C library's allocator always fails. Task stacks are checked
for overflow by the kernel. The main stack sits at the bottom of RAM, so an overflow faults instead of
overwriting data.

## Faults

CPU faults, failed kernel assertions, stack overflows and failed startup stages all end in `system_fault()`. It
turns the fault LED on and prints the reason on the console. It then halts for the debugger, or
resets when `FAULT_RESET_ENABLE` is set in `config/config.h`.

## Adding things

- **Console command:** a handler and a table row in `app/commands.c`.
- **Task:** an id in `app/task_table.h`, sizes in `config/task_config.h`, a row in `app/task_table.c`, and a start
  call in the right stage of `app/startup.c`.
- **Driver:** a header in `bsp/include`, the implementation in the board folder, its source file in `board.mk`.
- **Board:** a copy of an existing board folder, built with `BOARD=<folder>`.
