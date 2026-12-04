# Architecture

This document describes the generic structure of the firmware for reference.

## Layers

The firmware is divided into different layers. Each layer has a defined responsibility and depends only on the layers
beneath it (for the most part, there may be exceptions where we see fit).

| Layer | Folder | Responsibility |
|---|---|---|
| Application | `firmware/app` | Implements the applications of the product that have OS and hardware-dependent components. |
| Services | `firmware/services` | Implements reusable hardware-independent components. |
| OS abstraction | `firmware/osal` | Provides tasks, task notifications, timing, mutexes, semaphores, queues, software timers and event flags through a single interface, `Osal.h`. |
| Board support | `firmware/bsp` | Provides the hardware drivers behind board-independent interfaces. Each supported board has its own folder. |
| Utilities | `firmware/util` | Contains small helper modules that have no dependencies. |
| Configuration | `firmware/config` | Contains the feature switches, the task sizing and the kernel configuration. |

The application depends on the services, the OS abstraction and the board support interfaces. The services depend
only on the OS abstraction. Vendor driver headers are included only within a board folder and the kernel is
called only from within the OS abstraction.

The build enforces this separation. Each layer is compiled with its own set of include paths so application and
service code cannot include a vendor header.

## Tasks

All tasks are statically allocated and defined in one task table in `firmware/app/startup/App_TaskRegistry.c`. The priority and
the stack size of every task are set together in `firmware/config/Cfg_Tasks.h`, so the whole system is sized in
one place. The kernel is configured in `firmware/config/FreeRTOSConfig.h`.

## Memory

The memory layout is defined in the linker script of each board. Each build also writes a map file next to the
image in the `build` folder, which lists the address and the size of every symbol. The tables below show the layout
for the NUCLEO-H743ZI.

| Region | Start | End | Size |
|---|---|---|---|
| Flash | `0x08000000` | `0x081FFFFF` | 2 MB |
| DTCM | `0x20000000` | `0x2001FFFF` | 128 KB |
| AXI SRAM | `0x24000000` | `0x2407FFFF` | 512 KB |
| SRAM1 to SRAM3 | `0x30000000` | `0x30047FFF` | 288 KB |
| SRAM4 | `0x38000000` | `0x3800FFFF` | 64 KB |

The firmware image is placed in flash in the following order:

| Address | Section |
|---|---|
| `0x08000000` | `.isr_vector` |
| Follows | `.text` |
| Follows | `.rodata` |
| Follows | `.data` load image |

The AXI SRAM is filled in the following order:

| Address | Section |
|---|---|
| `0x24000000` to `0x24000FFF` | `.stack` |
| `0x24001000` | `.data` |
| Follows | `.bss` |


## Boards

All board-specific code is located in one folder per board under `firmware/bsp`. The rest of the firmware uses a
board only through the interfaces in `firmware/bsp/include`.

| File | Contents |
|---|---|
| `Bsp_Board.h` | The pins, the peripherals and the interrupt priorities of the board. |
| `Bsp_Board.mk` | The CPU flags, the source files of the board and the vendor files that it requires. |
| `Bsp_Mcu.c` | The clock configuration and the system reset. |
| `Bsp_Interrupts.c` | The interrupt handlers and the interrupt priorities of the board. |
| Linker script | The memory regions and the placement of the sections. |
| `stm32h7xx_hal_conf.h` | The configuration of the vendor HAL. |

The supported board is the ST NUCLEO-H743ZI, in the folder `firmware/bsp/nucleo_h743zi`. Its linker script is
`stm32h743zi_flash.ld`. To add a board, copy an existing board folder, adapt it and build with `BOARD=<folder>`.
