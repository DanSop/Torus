# Architecture

## Layering & dependency rules

The Makefile enforces layer boundaries via per-layer `INCLUDES`. Code outside `firmware/bsp/` has no include path to vendor HAL or CMSIS headers.

| Layer | Path | Scope | Allowed dependencies |
|---|---|---|---|
| Application | `firmware/app` | Product tasks, startup state machine, CLI commands | `services`, `osal`, `bsp/include`, `util`, `config` |
| Services | `firmware/services` | Hardware-independent modules (CLI, line editor, logger, version) | `osal`, `util`, `config` |
| OSAL | `firmware/osal` | Static RTOS wrapper (`Osal.h`) backed by FreeRTOS | `config`, FreeRTOS headers |
| BSP | `firmware/bsp` | Board-independent interfaces (`include/`) and per-board implementations (`<board>/`) | `util`, `config`, vendor HAL/CMSIS |
| Utilities | `firmware/util` | Zero-dependency primitives (SPSC ring buffer) | Standard library only |
| Config | `firmware/config` | Feature switches (`Cfg_App.h`), task sizing (`Cfg_Tasks.h`), kernel config (`FreeRTOSConfig.h`) | — |

> Note: `Osal.h` includes `Osal_Port.h` so callers can statically allocate kernel control blocks (`StaticTask_t`, `StaticSemaphore_t`, etc.) without a heap. Kernel headers are therefore visible to `app/` and `services/`, but direct kernel calls outside `osal/` are forbidden by convention.

## Boot & startup sequence

1. `Reset_Handler` → `SystemInit()` → `main()` (`App_Main.c`).
2. `Bsp_Mcu_Init()` configures power supply, 400 MHz clock tree, I-Cache, `TIM6` HAL tick, and NVIC priorities.
3. `Osal_Init()` registers `Bsp_Mcu_Halt` and the CPU clock; `Bsp_Uart_Init()` brings up the console UART.
4. `App_ConsoleTask_EarlyInit()` wires the CLI and logger in synchronous polled-UART mode and prints the boot screen.
5. `App_SystemStartup_Create()` creates the `startup` task (`CFG_TASK_STARTUP_PRIORITY`, highest application priority) and `Osal_Start()` starts the scheduler.
6. Inside `startup`:
   - `App_TaskRegistry_InitAll()` runs every task's `Init()` (allocating OS objects; no cross-task calls).
   - `App_TaskRegistry_StartAll()` runs every task's `Start()` (creating tasks and connecting drivers; `App_ConsoleTask_Start()` switches logging to queued mode).
   - On completion, `startup` deletes itself via `Osal_TaskExit()`.
   - On failure, `startup` drains queued logs synchronously over polled UART, waits 100 ms, and halts via `Bsp_Mcu_Halt()`.

Running `InitAll()` / `StartAll()` from a task (rather than before `Osal_Start()`) ensures `BASEPRI` is unmasked so HAL driver timeouts using `HAL_GetTick()` work normally during peripheral bring-up.

## Tasks, console, & logging

- **Static allocation**: All tasks, stacks, semaphores, mutexes, queues, timers, and event groups are statically allocated. Priorities and stack sizes live in `firmware/config/Cfg_Tasks.h`; tasks are registered in `firmware/app/startup/App_TaskRegistry.c`.
- **Telemetry**: Each application task owns an `App_Task_Context_t` (lifecycle state, run count, error count, last-active timestamp). The `tasks` CLI command reports these alongside FreeRTOS kernel state and stack high-water marks.
- **Non-blocking logging**: `Srv_Log_Write()` reserves a slot from a fixed queue (`CFG_LOG_QUEUE_DEPTH`) inside a brief critical section, timestamps it monotonically, formats directly into the slot (avoiding a line buffer on the caller's stack), and signals `App_ConsoleTask`. Full queues drop new lines and increment `Srv_Log_DroppedCount()` (shown by `log`).
- **Single-writer terminal**: Once `App_ConsoleTask` starts, it is the sole writer to the UART. It drains received bytes and queued log lines in an interleaved loop, hiding/redrawing the active edit line around async log output without needing a console mutex.

## Interrupts, ticks, & faults

- **Priority grouping**: 4 preemption bits (`configPRIO_BITS = 4U`, 0 subpriority bits on the reference board; adjust `configPRIO_BITS` if targeting an MCU with 3 NVIC priority bits).
- **Ticks**: FreeRTOS owns `SysTick`, `SVC`, and `PendSV`. On `nucleo_h743zi`, the vendor HAL 1 ms tick is offloaded to `TIM6` (priority `15`) via `Bsp_HalTick.c`, including `HAL_SuspendTick()` / `HAL_ResumeTick()` overrides so the HAL never touches `SysTick`.
- **Syscall boundary**: `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY = 5`. ISRs at priorities `0–4` are never masked by FreeRTOS and must not call OSAL; ISRs at `5–15` may call `*FromIsr` APIs (console UART is priority `6`).
- **Fault handling**: `NMI`, `HardFault`, `MemManage`, `BusFault`, `UsageFault`, failed `configASSERT()`, and `vApplicationStackOverflowHook()` all funnel into `Bsp_Mcu_Halt()` (disables IRQs, lights the fault LED, spins).

## Memory layout (`nucleo_h743zi`)

Defined in `firmware/bsp/nucleo_h743zi/config/stm32h743zi_flash.ld`. Each build writes a `.map` file to `build/`.

| Region | Start | End | Size | Usage |
|---|---|---|---|---|
| Flash | `0x08000000` | `0x081FFFFF` | 2 MB | `.isr_vector`, `.text`, `.rodata`, `.data` load image |
| DTCM | `0x20000000` | `0x2001FFFF` | 128 KB | Unused by default |
| AXI SRAM (`RAM`) | `0x24000000` | `0x2407FFFF` | 512 KB | `.stack` (4 KB), `.data`, `.bss` |
| SRAM1–SRAM3 (`RAM_D2`) | `0x30000000` | `0x30047FFF` | 288 KB | Unused by default |
| SRAM4 (`RAM_D3`) | `0x38000000` | `0x3800FFFF` | 64 KB | Unused by default |

Design notes:
- `.stack` (MSP for `main()` and ISRs) sits at the **bottom** of `RAM` (`0x24000000`–`0x24000FFF`) so an overflow faults immediately on unmapped address space rather than silently overwriting `.data`/`.bss`.
- There is no heap section; `_sbrk()` returns `ENOMEM`.
- I-Cache is enabled; D-Cache is intentionally left disabled until MPU regions are configured for DMA buffers.

## Boards & porting checklist

Supported board: `firmware/bsp/nucleo_h743zi` (STM32H743ZI / NUCLEO-H743ZI2).

| File | Responsibility |
|---|---|
| `config/Bsp_Board.mk` | `CPU_FLAGS`, FreeRTOS port path, linker script, board/HAL/CMSIS sources and defines |
| `config/Bsp_Board.h` | Pinout, peripheral instances, clock source macros, and IRQ priority constants |
| `config/stm32h7xx_hal_conf.h` | Enabled HAL modules and board oscillator frequencies |
| `config/<mcu>_flash.ld` | Memory regions and section placement |
| `core/Bsp_Mcu.c` | Power supply, PLL/bus clocks, cache, reset reason, and `Bsp_Mcu_Halt()` |
| `core/Bsp_Interrupts.c` | NVIC priority/enable table and vector dispatchers |
| `core/Bsp_HalTick.c` | Dedicated hardware timer (`TIM6`) for HAL tick + suspend/resume overrides |
| `core/Bsp_Syscalls.c` | Failing newlib stubs (`_sbrk`, `_write`, etc.) |
| `drivers/` | Board implementations of `firmware/bsp/include/*.h` |

To add a board:
1. Copy `firmware/bsp/nucleo_h743zi` to `firmware/bsp/<board>` and add the target MCU's vendor HAL/CMSIS submodules under `firmware/third_party/` if needed.
2. Update `Bsp_Board.mk` (`CPU_FLAGS`, `KERNEL_PORT_DIR`, `LINKER_SCRIPT`, `BOARD_DEFINES`, `VENDOR_SOURCES`) and adjust the `flash` target in `Makefile` if using a different programmer.
3. Update `Bsp_Board.h`, `Bsp_Mcu.c`, `Bsp_HalTick.c`, and `<mcu>_flash.ld` (verify that placing `.stack` at the bottom of `RAM` lands below an unmapped gap on the target MCU).
4. Verify `firmware/config/FreeRTOSConfig.h` for the target core (`configPRIO_BITS` on MCUs with fewer than 4 NVIC priority bits; `configUSE_PORT_OPTIMISED_TASK_SELECTION` on Cortex-M0/M0+; TrustZone/FPU/MPU defines on Cortex-M33).
5. Build with `./build.sh BOARD=<board> check`.
