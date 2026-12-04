# Setup

## Tools

All of these must be on `PATH`.

| Tool | Version used | Needed for |
|---|---|---|
| Arm GNU Toolchain (`arm-none-eabi-gcc`) | 14.2 | Building |
| GNU Make | 4.x | Building |
| Git | any recent | Submodules and the version string |
| STM32CubeProgrammer (`STM32_Programmer_CLI`) | any recent | `flash` |
| clang-format | 23 | `format` and `check` |

Windows, with [scoop](https://scoop.sh):

```
scoop install git make
scoop install extras/gcc-arm-none-eabi
```

`build.bat` uses the Unix tools that ship with Git for Windows, so Git must be a normal Git for Windows install.

Fedora:

```sh
sudo dnf install git make clang-tools-extra arm-none-eabi-gcc-cs arm-none-eabi-newlib
```

Debian or Ubuntu:

```sh
sudo apt install git make clang-format gcc-arm-none-eabi libnewlib-arm-none-eabi
```

STM32CubeProgrammer comes from st.com; add its `bin` folder to `PATH`. On Windows, clang-format comes with LLVM or
as the Python package `clang-format`.

## Build

```sh
git clone --recurse-submodules <repository url>
cd Torus
./build.sh build            # Windows: build.bat build
```

The images are written to the `build` folder, with the object files below it. `./build.sh help` lists the other commands.

## Flash

Connect the board's ST-LINK USB port and run `./build.sh flash`. It programs the image over SWD, verifies it and
resets the board. The green LED then blinks once a second.

## Console

The ST-LINK also provides a serial port: **115200 baud, 8 data bits, no parity, 1 stop bit**. On Windows it is a
COM port named "STLink Virtual COM Port"; on Linux it is usually `/dev/ttyACM0`. Press reset to see the boot
banner, and type `help` for the commands.
