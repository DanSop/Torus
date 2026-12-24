# Setup

## Toolchain

All tools below must be on `PATH`:

| Tool | Version | Notes |
|---|---|---|
| `arm-none-eabi-gcc` | 14.2+ | Arm GNU Toolchain (`gcc`, `objcopy`) |
| GNU Make | 4.x | Build driver |
| Git | Recent | Submodules and build version metadata |
| `STM32_Programmer_CLI` | Recent | Included with STM32CubeProgrammer; add its `bin/` directory to `PATH` |
| `clang-format` | 15+ (repo uses 23) | Use the same major version across machines to avoid formatting diffs |

### Windows

```powershell
scoop install git make
scoop install extras/gcc-arm-none-eabi
```

`build.bat` prepends Git for Windows' `usr/bin` to `PATH` so Make has a POSIX shell and standard coreutils (`cmp`, `sed`, `sha256sum`, `rm`). `clang-format` can be installed via LLVM or `pip install clang-format`.

### Linux

Fedora:

```sh
sudo dnf install git make clang-tools-extra arm-none-eabi-gcc-cs arm-none-eabi-newlib
```

Debian / Ubuntu:

```sh
sudo apt install git make clang-format gcc-arm-none-eabi libnewlib-arm-none-eabi
```

## Cloning & building

```sh
git clone --recurse-submodules https://github.com/DanSop/Torus.git
cd Torus
./build.sh check                    # Windows: build.bat check
./build.sh BOARD=nucleo_h743zi V=1  # Override board or show full commands
```

If already cloned without `--recurse-submodules`, initialize the submodules before building:

```sh
git submodule update --init --recursive
```

- Images (`.elf`, `.bin`, `.hex`, `.map`) are written to `build/`.
- `build/compile_commands.json` is generated automatically for `clangd` / IDE indexing.
- Run `./build.sh help` (`build.bat help`) for all targets.

## Flashing

Connect the ST-LINK USB port and run:

```sh
./build.sh flash   # Windows: build.bat flash
```

This invokes `STM32_Programmer_CLI -c port=SWD mode=UR -w <image>.elf -v -rst`. Connect-under-reset (`mode=UR`) requires `NRST` to be wired on custom boards.

## Serial console

Connect a VT100/ANSI terminal (e.g., `tio`, `picocom`, `minicom`, PuTTY, Tera Term) to the ST-LINK VCP at **115200 8N1**. Type `help` for available commands.
