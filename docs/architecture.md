# Architecture

This document describes the structure of the firmware and how to extend it.

## Layers

The firmware is divided into layers. Each layer has a defined responsibility and depends only on the layers
beneath it.

| Layer | Folder | Responsibility |
|---|---|---|
| Application | `firmware/app` | Implements the behaviour of the product: the tasks, the startup sequence and the console commands. |
| Services | `firmware/services` | Provides reusable, hardware-independent components such as the command line interface and logging. |
| OS abstraction | `firmware/osal` | Provides tasks, timing, mutexes and semaphores through a single interface, `os.h`. |
| Board support | `firmware/bsp` | Provides the hardware drivers behind board-independent interfaces. Each supported board has its own folder. |
| Utilities | `firmware/util` | Contains small helper modules that have no dependencies. |
| Configuration | `firmware/config` | Contains the feature switches, the task sizing and the kernel configuration. |

The application depends on the services, the OS abstraction and the board support interfaces. The services depend
only on the OS abstraction. Vendor driver headers are included only within a board folder, and the kernel is
called only from within the OS abstraction.

The build enforces this separation. Each layer is compiled with its own set of include paths, so application and
service code cannot include a vendor header.

Drivers use the vendor HAL by default. Where an interrupt handler must be kept short, a driver uses the vendor LL
functions instead. A given peripheral is controlled through either the HAL or the LL functions, but not both.

## Startup

`main` configures the system clocks, creates the startup task and starts the scheduler. The startup task runs at
the highest priority and initialises the system in three stages: drivers, console and application. After the
final stage completes, the startup task deletes itself. If a stage fails, the firmware stops and reports a fault
that identifies the stage.

## Tasks

All tasks are defined in a single table in `app/task_table.c`. Task priorities and stack sizes are defined in
`config/task_config.h`. Task memory is statically allocated. The `tasks` console command reports the minimum
amount of free stack that each task has had since startup.

## Console

The UART driver buffers data in both directions and is independent of the kernel. The console task passes received
bytes to the line editor, which passes each completed line to the command interpreter. Log output from all tasks
is written to the same terminal. A log message that arrives while a command is being typed is printed above the
prompt, and the partially typed command is then redrawn.

## Memory

The firmware does not use a heap. All kernel objects are statically allocated, and the C library allocator is
configured to fail every request. The kernel checks each task stack for overflow. The main stack is located at the
lowest address of the RAM region, so a main stack overflow causes a fault rather than corrupting data.

## Fault handling

All unrecoverable errors are routed to `system_fault()`. These include processor faults, failed kernel assertions,
task stack overflows and failures during startup. The function turns on the fault LED and writes the reason to the
console. By default it then halts so that the state can be examined with a debugger. If `FAULT_RESET_ENABLE` is
set in `config/config.h`, it resets the system instead.

## Extending the firmware

| To add | Required changes |
|---|---|
| A console command | Add a handler function and a table entry in `app/commands.c`. |
| A task | Add an identifier in `app/task_table.h`, a priority and a stack size in `config/task_config.h`, and a table entry in `app/task_table.c`. Start the task from the appropriate stage in `app/startup.c`. |
| A driver | Add the interface header to `bsp/include` and the implementation to the board folder. Add the source file to `board.mk`. |
| A board | Copy an existing board folder, adapt it to the new hardware and build with `BOARD=<folder>`. |
