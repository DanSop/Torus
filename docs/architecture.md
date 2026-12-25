# Architecture

## Layers

The Makefile enforces layer boundaries with per-layer `INCLUDES`. Code outside `firmware/bsp/` has no include path to vendor HAL or CMSIS headers.

| Layer | Path | Scope | Allowed dependencies |
|---|---|---|---|
| Application | `firmware/app` | Product tasks, startup state machine, CLI commands | `services`, `osal`, `bsp/include`, `util`, `config` |
| Services | `firmware/services` | Hardware-independent modules (CLI, line editor, logger, version) | `osal`, `util`, `config` |
| OSAL | `firmware/osal` | Static RTOS wrapper (`Osal.h`) backed by FreeRTOS | `config`, FreeRTOS headers |
| BSP | `firmware/bsp` | Board-independent headers (`include/`) and per-board code (`<board>/`) | `util`, `config`, vendor HAL/CMSIS |
| Utilities | `firmware/util` | Zero-dependency helpers (SPSC ring buffer) | Standard library |
| Config | `firmware/config` | Feature switches (`Cfg_App.h`), task sizing (`Cfg_Tasks.h`), kernel config (`FreeRTOSConfig.h`) | None |

`Osal.h` includes `Osal_Port.h` so callers can allocate static kernel control blocks (`StaticTask_t`, `StaticSemaphore_t`, etc.) without a heap. FreeRTOS headers are therefore visible to `app/` and `services/`, but calling the kernel directly outside `firmware/osal/` is disallowed by convention.

## Startup

1. `Reset_Handler` -> `SystemInit()` -> `main()` (`App_Main.c`).
2. `Bsp_Mcu_Init()` configures power supply, 400 MHz clock tree, I-Cache, `TIM6` HAL tick, and NVIC priorities.
3. `Osal_Init()` registers `Bsp_Mcu_Halt` and the CPU clock, and `Bsp_Uart_Init()` brings up the console UART.
4. `App_ConsoleTask_EarlyInit()` wires the CLI and logger in synchronous polled-UART mode and prints the boot banner.
5. `App_SystemStartup_Create()` creates the `startup` task (`CFG_TASK_STARTUP_PRIORITY`, highest application priority) and `Osal_Start()` launches the scheduler.
6. Inside `startup`:
   - `App_TaskRegistry_InitAll()` calls each task's `Init()` in table order (allocating local OS objects only; no cross-task calls).
   - `App_TaskRegistry_StartAll()` calls each task's `Start()` in table order (creating tasks and binding drivers; `App_ConsoleTask_Start()` switches logging to queued mode).
   - On success, `startup` exits via `Osal_TaskExit()`.
   - On failure, `startup` drains queued log lines over polled UART, waits 100 ms, and halts via `Bsp_Mcu_Halt()`.

Running `InitAll()` and `StartAll()` from a task rather than before `Osal_Start()` keeps `BASEPRI` unmasked so HAL driver timeouts using `HAL_GetTick()` work normally during peripheral bring-up.

## Tasks, console, and logging

Every task, stack, semaphore, mutex, queue, timer, and event group is statically allocated (`configSUPPORT_DYNAMIC_ALLOCATION=0`, `_sbrk()` fails with `ENOMEM`). Task priorities and stack sizes live in `firmware/config/Cfg_Tasks.h`, and tasks are registered in `firmware/app/startup/App_TaskRegistry.c`. Each application task owns an `App_Task_Context_t` tracking lifecycle state, run count, error count, and last-active timestamp; the `tasks` CLI command prints these alongside FreeRTOS state and stack high-water marks.

Logging is non-blocking. `Srv_Log_Write()` reserves a slot from a fixed ring (`CFG_LOG_QUEUE_DEPTH`) inside a brief critical section, captures the timestamp there to keep line order monotonic, formats straight into the slot (avoiding a line buffer on the caller's stack), and signals `App_ConsoleTask`. When the queue is full, new lines are dropped and counted in `Srv_Log_DroppedCount()` (shown by `log`).

Once `App_ConsoleTask` starts, it is the sole writer to the UART. It drains RX bytes and queued log lines in an interleaved loop, hiding and redrawing any active CLI input line around async log output without needing a mutex.

## Interrupts and faults

- NVIC uses 4 preemption bits (`configPRIO_BITS = 4U`, 0 subpriority bits on `nucleo_h743zi`; adjust `configPRIO_BITS` for MCUs with fewer priority bits).
- FreeRTOS owns `SysTick`, `SVC`, and `PendSV`. On `nucleo_h743zi`, the vendor HAL 1 ms tick runs on `TIM6` (priority `15`) via `Bsp_HalTick.c`, which also overrides `HAL_SuspendTick()` and `HAL_ResumeTick()` so HAL never touches `SysTick`.
- `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` is `5`. ISRs at priorities `0..4` are never masked by FreeRTOS and must not call OSAL; ISRs at `5..15` may call `*FromIsr` APIs (console UART is priority `6`).
- `NMI`, `HardFault`, `MemManage`, `BusFault`, `UsageFault`, failed `configASSERT()`, and `vApplicationStackOverflowHook()` all call `Bsp_Mcu_Halt()`, which masks interrupts, turns on the fault LED, and spins.

## Memory layout (`nucleo_h743zi`)

Defined in `firmware/bsp/nucleo_h743zi/config/stm32h743zi_flash.ld`. Each build writes a `.map` file to `build/`.

| Region | Start | End | Size | Usage |
|---|---|---|---|---|
| Flash | `0x08000000` | `0x081FFFFF` | 2 MB | `.isr_vector`, `.text`, `.rodata`, `.data` load image |
| DTCM | `0x20000000` | `0x2001FFFF` | 128 KB | Unused by default |
| AXI SRAM (`RAM`) | `0x24000000` | `0x2407FFFF` | 512 KB | `.stack` (4 KB), `.data`, `.bss` |
| SRAM1 to SRAM3 (`RAM_D2`) | `0x30000000` | `0x30047FFF` | 288 KB | Unused by default |
| SRAM4 (`RAM_D3`) | `0x38000000` | `0x3800FFFF` | 64 KB | Unused by default |

The main/ISR stack (`.stack`) is placed at the bottom of `RAM` (`0x24000000` to `0x24000FFF`) so an MSP overflow faults immediately into unmapped memory instead of overwriting `.data` or `.bss`. There is no heap section. I-Cache is enabled; D-Cache is left disabled until MPU regions are configured for DMA buffers.

## Boards and porting

Included board: `firmware/bsp/nucleo_h743zi` (STM32H743ZI / NUCLEO-H743ZI2).

| File | Responsibility |
|---|---|
| `config/Bsp_Board.mk` | `CPU_FLAGS`, FreeRTOS port path, linker script, board/HAL/CMSIS sources and defines |
| `config/Bsp_Board.h` | Pinout, peripheral instances, clock source macros, and IRQ priority constants |
| `config/stm32h7xx_hal_conf.h` | Enabled HAL modules and board oscillator frequencies |
| `config/<mcu>_flash.ld` | Memory regions and section placement |
| `core/Bsp_Mcu.c` | Power supply, PLL/bus clocks, cache, reset reason, and `Bsp_Mcu_Halt()` |
| `core/Bsp_Interrupts.c` | NVIC priority/enable table and vector dispatchers |
| `core/Bsp_HalTick.c` | Dedicated timer (`TIM6`) for HAL tick plus suspend/resume overrides |
| `core/Bsp_Syscalls.c` | Failing newlib stubs (`_sbrk`, `_write`, etc.) |
| `drivers/` | Board implementations of `firmware/bsp/include/*.h` |

To port to another board:

1. Copy `firmware/bsp/nucleo_h743zi` to `firmware/bsp/<board>` and add the target MCU's vendor HAL/CMSIS submodules under `firmware/third_party/`.
2. Update `Bsp_Board.mk` (`CPU_FLAGS`, `KERNEL_PORT_DIR`, `LINKER_SCRIPT`, `BOARD_DEFINES`, `VENDOR_SOURCES`) and change the `flash` recipe in `Makefile` if using another programmer.
3. Update `Bsp_Board.h`, `Bsp_Mcu.c`, `Bsp_HalTick.c`, and the linker script (verify that putting `.stack` at the bottom of `RAM` borders unmapped address space on the new MCU).
4. Check `firmware/config/FreeRTOSConfig.h` against the target core (`configPRIO_BITS` if not 4 bits; `configUSE_PORT_OPTIMISED_TASK_SELECTION` on Cortex-M0/M0+; TrustZone/FPU/MPU settings on Cortex-M33).
5. Build with `./build.sh BOARD=<board> check`.
