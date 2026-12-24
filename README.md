# Torus

Torus is a reusable firmware base for **Arm Cortex-M4/M7** microcontrollers, built on FreeRTOS, GNU Make, and `arm-none-eabi-gcc` (C11).

- **Static-only**: zero dynamic allocation (`configSUPPORT_DYNAMIC_ALLOCATION=0`, no linker heap, `_sbrk` disabled).
- **Enforced layering**: per-layer include paths keep vendor HAL/CMSIS headers confined to `firmware/bsp/`.
- **Console & non-blocking logging**: interrupt-driven UART CLI (line editing, history, tab completion) sharing one terminal with a non-blocking queued logger.
- **Reference board**: `nucleo_h743zi` (STM32H743ZI, Cortex-M7). All board- and vendor-specific code is isolated under `firmware/bsp/<board>/`.

## Installation & quick start

1. Install the required toolchain (`arm-none-eabi-gcc`, GNU Make, Git, `STM32_Programmer_CLI`, `clang-format`) — see [docs/setup.md](docs/setup.md) for Windows and Linux commands.
2. Clone the repository with its submodules:

```sh
git clone --recurse-submodules https://github.com/DanSop/Torus.git
cd Torus
```

If already cloned without `--recurse-submodules`, fetch them with:

```sh
git submodule update --init --recursive
```

3. Build, check formatting, and flash the reference board:

```sh
./build.sh check   # Windows: build.bat check
./build.sh flash   # Windows: build.bat flash
```

### Build commands

Both `build.sh` and `build.bat` forward all arguments to `make` (e.g., `./build.sh BOARD=nucleo_h743zi V=1 build`, `./build.sh clean check`):

| Command | Action |
|---|---|
| `build` | Compile and link firmware (default target) |
| `flash` | Build and program via SWD (`STM32_Programmer_CLI`) |
| `clean` | Remove `build/` |
| `format` | Format project sources with `clang-format` |
| `format-check` | Verify formatting without modifying files |
| `check` | Run `format-check` then `build` (`-Werror`) |
| `release` | Verify clean tagged tree, run `check`, and write `SHA256SUMS` |

Outputs (`.elf`, `.bin`, `.hex`, `.map`, `compile_commands.json`) are written to `build/`.

### Starting a new project from Torus

To reuse Torus as the base for another Cortex-M4/M7 project:
1. Copy the repository, set `PRODUCT` in `Makefile`, reset `VERSION`, and update the boot banner in `firmware/app/console/App_BootScreen.c`.
2. Add or adapt a board folder under `firmware/bsp/<board>/`, swap the vendor HAL/device submodules for your target MCU, and update the `flash` command in `Makefile` if not using `STM32_Programmer_CLI` (see the porting checklist in [docs/architecture.md](docs/architecture.md)).

## Submodules

Vendor dependencies are pinned under `firmware/third_party/`:

| Submodule | Path | Pinned tag | Purpose |
|---|---|---|---|
| `FreeRTOS-Kernel` | `firmware/third_party/FreeRTOS-Kernel` | `V11.3.3` | RTOS kernel and Cortex-M ports |
| `cmsis_core` | `firmware/third_party/cmsis_core` | `v5.9.0_20250520` | Arm CMSIS-Core headers |
| `cmsis_device_h7` | `firmware/third_party/cmsis_device_h7` | `v1.10.8` | STM32H7 device headers, startup `.s`, and `system_stm32h7xx.c` |
| `stm32h7xx_hal_driver` | `firmware/third_party/stm32h7xx_hal_driver` | `v1.11.7` | STM32H7 HAL and LL peripheral drivers |

## Repository layout

| Path | Contents |
|---|---|
| `firmware/` | Firmware source, config, BSPs, and pinned `third_party/` submodules |
| `docs/` | Architecture, toolchain setup, and release/versioning docs |

## Documentation

- [Architecture](docs/architecture.md) — layer boundaries, boot sequence, interrupt/tick ownership, memory map, and porting checklist
- [Setup](docs/setup.md) — toolchain installation, flashing, `clangd` integration, and serial console
- [Version control](docs/version-control.md) — versioning, image naming, release workflow, and submodule pinning
