# Architecture

This document describes the generic structure of the firmware for reference.

## Layers

The firmware is divided into different layers. Each layer has a defined responsibility and depends only on the layers
beneath it (for the most part, there may be exceptions).

| Layer | Folder | Responsibility |
|---|---|---|
| Application | `firmware/app` | Implements the behaviour of the product: the tasks, the startup sequence and the console commands. |
| Services | `firmware/services` | Provides reusable, hardware-independent components such as the command line interface and logging. |
| OS abstraction | `firmware/osal` | Provides tasks, task notifications, timing, mutexes, semaphores, queues, software timers and event flags through a single interface, `os.h`. |
| Board support | `firmware/bsp` | Provides the hardware drivers behind board-independent interfaces. Each supported board has its own folder. |
| Utilities | `firmware/util` | Contains small helper modules that have no dependencies. |
| Configuration | `firmware/config` | Contains the feature switches, the task sizing and the kernel configuration. |

The application depends on the services, the OS abstraction and the board support interfaces. The services depend
only on the OS abstraction. Vendor driver headers are included only within a board folder and the kernel is
called only from within the OS abstraction.

The build enforces this separation. Each layer is compiled with its own set of include paths so application and
service code cannot include a vendor header.

## Tasks

Each task is defined in the task table in `firmware/app/task_table.c`. The priority and the stack size of each task
are set in `firmware/config/task_config.h`. The kernel is configured in `firmware/config/FreeRTOSConfig.h`.

| Task | Purpose |
|---|---|
| Startup | Initialises the drivers, the console and the application tasks in order and then deletes itself. |
| Console | Reads the UART and runs the command line. It also writes the log output of all tasks to the terminal. |
| Heartbeat | Toggles the heartbeat LED to show that the scheduler is running. |

## Memory

The memory layout of a board is defined in its linker script. Each build also writes a map file next to the image
in the `build` folder, which lists the address and the size of every symbol.

| Region | Contents |
|---|---|
| Flash | The vector table, the code, the constant data and the initial values of the initialised data. |
| RAM | The main stack, the initialised data and the zero-initialised data, which includes the task stacks. |

The firmware does not use a heap. All kernel objects and all task stacks are statically allocated. The main stack
is used by `main` and by the interrupt handlers. It is located at the lowest address of the RAM region so that an
overflow causes a fault and does not corrupt data.

## Boards

All board-specific code is located in one folder per board under `firmware/bsp`. The rest of the firmware uses a
board only through the interfaces in `firmware/bsp/include`.

| File | Contents |
|---|---|
| `board.h` | The pins, the peripherals and the interrupt priorities of the board. |
| `board.mk` | The CPU flags, the source files of the board and the vendor files that it requires. |
| `system.c` | The clock configuration and the system reset. |
| Linker script | The memory regions and the placement of the sections. |
| `stm32h7xx_hal_conf.h` | The configuration of the vendor HAL. |

The supported board is the ST NUCLEO-H743ZI, in the folder `firmware/bsp/nucleo_h743zi`. Its linker script is
`stm32h743zi_flash.ld`. To add a board, copy an existing board folder, adapt it and build with `BOARD=<folder>`.
