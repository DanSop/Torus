# Torus

Torus is a reusable STM32 firmware base built on FreeRTOS, GNU Make, and `arm-none-eabi-gcc` (C11).

- **Static-only**: zero dynamic allocation (`configSUPPORT_DYNAMIC_ALLOCATION=0`, no linker heap, `_sbrk` disabled).
- **Enforced layering**: per-layer include paths keep ST HAL/CMSIS confined to `firmware/bsp/`.
- **Console & non-blocking logging**: interrupt-driven UART CLI (line editing, history, tab completion) sharing one terminal with a non-blocking queued logger.
- **Supported target**: `nucleo_h743zi` (STM32H743ZI, Cortex-M7). Board code is isolated under `firmware/bsp/<board>/`.

## Quick start

Install the toolchain in [docs/setup.md](docs/setup.md), then:

```sh
git clone --recurse-submodules <repository url>
cd Torus
./build.sh build   # Windows: build.bat build
./build.sh flash   # Windows: build.bat flash
```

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

Build outputs (`.elf`, `.bin`, `.hex`, `.map`, `compile_commands.json`) are written to `build/`.

## Repository layout

| Path | Contents |
|---|---|
| `firmware/` | Firmware source, config, BSPs, and pinned `third_party/` submodules |
| `docs/` | Architecture, toolchain setup, and release/versioning docs |

## Documentation

- [Architecture](docs/architecture.md) — layer boundaries, boot sequence, interrupt/tick ownership, memory map, and porting checklist
- [Setup](docs/setup.md) — toolchain installation, flashing, `clangd` integration, and serial console
- [Version control](docs/version-control.md) — versioning, image naming, release workflow, and submodule pinning
