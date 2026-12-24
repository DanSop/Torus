# Torus

Torus is a reusable firmware base for Arm Cortex-M4/M7 microcontrollers built on FreeRTOS, GNU Make, and `arm-none-eabi-gcc` (C11).

All kernel objects, task stacks, and buffers are statically allocated with no heap. Layer boundaries are enforced by per-layer include paths in the Makefile, keeping vendor HAL and CMSIS headers inside `firmware/bsp/`. Out of the box it provides a two-phase startup sequence with task telemetry, an interrupt-driven UART CLI (line editing, history, tab completion), and a non-blocking queued logger sharing one serial terminal.

## Quick start

Install the toolchain listed in [docs/setup.md](docs/setup.md), then clone with submodules and build:

```sh
git clone --recurse-submodules https://github.com/DanSop/Torus.git
cd Torus
./build.sh check   # Windows: build.bat check
./build.sh flash   # Windows: build.bat flash
```

If already cloned without `--recurse-submodules`, fetch the submodules first:

```sh
git submodule update --init --recursive
```

Both `build.sh` and `build.bat` forward all arguments to `make` (for example, `./build.sh BOARD=nucleo_h743zi V=1 build` or `./build.sh clean check`):

| Command | Action |
|---|---|
| `build` | Compile and link firmware (default target) |
| `flash` | Build and program over SWD (`STM32_Programmer_CLI`) |
| `clean` | Remove `build/` |
| `format` | Format project sources with `clang-format` |
| `format-check` | Check formatting without modifying files |
| `check` | Run `format-check` then `build` (`-Werror`) |
| `release` | Verify clean tagged tree, run `check`, and write `SHA256SUMS` |

Build outputs (`.elf`, `.bin`, `.hex`, `.map`, and `compile_commands.json`) go to `build/`.

## Starting a new project

To use Torus as the base for a new project:

1. Copy the repo, set `PRODUCT` in `Makefile`, reset `VERSION`, and replace the boot banner in `firmware/app/console/App_BootScreen.c`.
2. Add or adapt a board directory under `firmware/bsp/<board>/`, swap the vendor HAL/device submodules for your MCU, and update the `flash` recipe in `Makefile` if you use a different programmer. See the porting checklist in [docs/architecture.md](docs/architecture.md).

## Submodules

Vendor code is pinned under `firmware/third_party/`:

| Submodule | Path | Pinned tag | Purpose |
|---|---|---|---|
| `FreeRTOS-Kernel` | `firmware/third_party/FreeRTOS-Kernel` | `V11.3.3` | RTOS kernel and Cortex-M ports |
| `cmsis_core` | `firmware/third_party/cmsis_core` | `v5.9.0_20250520` | Arm CMSIS-Core headers |
| `cmsis_device_h7` | `firmware/third_party/cmsis_device_h7` | `v1.10.8` | STM32H7 device headers, startup `.s`, and `system_stm32h7xx.c` |
| `stm32h7xx_hal_driver` | `firmware/third_party/stm32h7xx_hal_driver` | `v1.11.7` | STM32H7 HAL and LL peripheral drivers |

## Documentation

- [Architecture](docs/architecture.md): layers, startup sequence, interrupts, memory map, and porting checklist
- [Setup](docs/setup.md): toolchain installation, flashing, `clangd` indexing, and serial console
- [Version control](docs/version-control.md): versioning, image naming, release flow, and submodule updates
