# Architecture

How the firmware is structured, and where new code goes.

## Layers

```mermaid
flowchart TD
    app["Application"]
    services["Services"]
    osal["OS layer"]
    bsp["Board support"]
    util["Utilities"]
    vendor["Vendor drivers"]
    kernel["RTOS kernel"]

    app --> services
    app --> osal
    app --> bsp
    services --> osal
    bsp --> util
    bsp --> vendor
    osal --> kernel
```

| Layer | Folder | Holds | May use |
|---|---|---|---|
| Application | `firmware/app` | What this firmware does: its tasks, its boot sequence, its console commands | Services, OS layer, board interface, utilities |
| Services | `firmware/services` | Reusable building blocks with no hardware in them | OS layer, utilities |
| OS layer | `firmware/osal` | Tasks, time, mutexes and semaphores behind one header, `os.h` | The kernel |
| Board support | `firmware/bsp` | Drivers behind board-independent headers; one folder per board | Utilities, vendor drivers |
| Utilities | `firmware/util` | Small helpers with no dependencies | Nothing |
| Configuration | `firmware/config` | Feature switches, task sizes, kernel configuration | Nothing |

The split between the application and the services is reuse: a service would be the same in another product,
application code would not. The command line engine is a service; the commands this firmware offers are
application code.

Two rules keep the layers apart:

- **Vendor driver headers are included only inside a board folder.** Everything else reaches hardware through
  the headers in `firmware/bsp/include`.
- **Kernel calls are made only inside the OS layer.** Everything else uses `os.h`. Kernel types do reach other
  code, but only as storage: a task or a mutex is a block of memory the caller owns and hands to the OS layer.

The build enforces the first rule. Each layer is its own build target with its own include paths, so application
and service code cannot see the vendor headers; including one is a compile error.

### Vendor HAL and LL

The vendor HAL is the default. A driver uses the lighter LL functions instead when the HAL would get in the way of
a short interrupt handler. One peripheral is driven by one or the other, never both, because the HAL keeps state
that LL calls would bypass.

## Boot

1. The vendor startup code prepares memory and calls `main`.
2. `main` does only what must happen before the scheduler runs: it brings up the clocks, creates the startup task
   and starts the scheduler.
3. The startup task runs at the highest priority and brings the system up stage by stage.
4. After the last stage it ends itself, and the tasks it created take over.

```mermaid
stateDiagram-v2
    [*] --> Drivers
    Drivers --> Console: ok
    Console --> Application: ok
    Application --> Complete: ok
    Complete --> [*]: the task ends itself
    Drivers --> Failed: error
    Console --> Failed: error
    Application --> Failed: error
    Failed --> [*]: fault naming the stage
```

Because the startup task outranks everything it creates, nothing else runs until startup is complete. A new
subsystem goes into the stage it belongs to, or gets a stage of its own.

## Tasks

Every task is defined in one table, `app/task_table.c`. Priorities and stack sizes come from
`config/task_config.h`, so the system is sized in one file. All task memory is static.

The `tasks` console command lists each task with the smallest amount of stack it has ever had left, which is the
figure to check before changing a size.

## Console

```mermaid
flowchart LR
    rxIsr["UART interrupt"] --> rx["Receive buffer"]
    rx --> task["Console task"]
    task --> editor["Line editor"]
    editor --> cli["Command lookup"]
    cli --> handler["Command handler"]
    handler --> write["Console output"]
    log["Log, from any task"] --> write
    write --> tx["Transmit buffer"]
    tx --> txIsr["UART interrupt"]
```

- The UART driver has no kernel dependency. It buffers both directions and calls a callback from its interrupt
  when bytes have arrived; the console task sleeps until then.
- The line editor turns key presses into an edited line, with history and completion.
- The command line splits a finished line into words and runs the matching handler from the application's
  command table.
- Log lines and command output share the terminal. A log line that arrives while a command is being typed is
  printed above the prompt, and what was typed is redrawn.

## Memory

- **There is no heap.** Every kernel object is statically allocated, the kernel is built without dynamic
  allocation, and the C library's heap hook refuses every request.
- **Task stacks** are static arrays. The kernel checks them for overflow on every context switch.
- **The main stack** serves `main` and every interrupt handler. It sits at the bottom of RAM, so an overflow
  leaves the RAM region and faults at once instead of overwriting data.

The memory regions and their sizes are in the board's linker script.

## Faults

Every unrecoverable error ends in one function, `system_fault(reason)`: a CPU fault, a failed kernel assertion, a
task stack overflow or a failed startup stage.

It masks interrupts, turns the fault LED on and writes the reason to the console by polling, so it works from any
context. A debug build then halts so the state can be inspected with a debugger. A release build resets.

## Board specifics

Everything that depends on the board is in its folder under `firmware/bsp`:

| File | Holds |
|---|---|
| `board.h` | Pins, peripherals and interrupt priorities, named by their job |
| `system.c` | Clock tree, reset and the fault handler's back end |
| `board.cmake` | CPU flags, the board's source files and the vendor sources it needs |
| Linker script | Memory regions and section placement |
| Vendor configuration header | Which vendor modules are built |

An interrupt handler that calls the kernel must not be more urgent than the kernel's syscall priority limit, set in
`config/FreeRTOSConfig.h`.

## Extending

**Add a console command.** Write a handler in `app/commands.c` and add a row to its command table.

**Add a task.** Give it an id in `app/task_table.h`, a priority and stack size in `config/task_config.h`, and a
row in `app/task_table.c`. Start it from the right stage in `app/startup.c`.

**Add a driver.** Put its board-independent header in `firmware/bsp/include` and its implementation in the board
folder, with its pins in `board.h` and its source file in `board.cmake`. Initialise it in the Drivers stage.

**Add a board.** Copy an existing board folder, adapt it, and set `TORUS_BOARD` in `CMakePresets.json` to the new
folder name. Nothing outside `firmware/bsp` changes.

**Change the kernel.** Provide another implementation of `os.h`.
