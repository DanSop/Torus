# Setup

How to get from a fresh machine to firmware running on the board.

## Tools

| Tool | Version used | Needed for |
|---|---|---|
| Arm GNU Toolchain (`arm-none-eabi-gcc`) | 14.2 | Building |
| CMake | 3.22 or newer | Building |
| GNU Make | 4.x | Building |
| Git | any recent | Cloning with submodules; the version string |
| STM32CubeProgrammer (`STM32_Programmer_CLI`) | any recent | `flash` |
| clang-format | 23 | `format`, `check`, `release`. Other versions may format a few lines differently |

All of them must be on `PATH`.

### Windows

With [scoop](https://scoop.sh):

```
scoop install git cmake make
scoop install extras/gcc-arm-none-eabi
```

clang-format is part of LLVM (`scoop install llvm`) or, smaller, a Python package (`uv tool install clang-format`
or `pipx install clang-format`).

STM32CubeProgrammer comes from st.com. After installing it, add its `bin` folder to `PATH`, by default
`C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin`.

### Linux

Fedora:

```sh
sudo dnf install git cmake make clang-tools-extra arm-none-eabi-gcc-cs arm-none-eabi-newlib
```

Debian or Ubuntu:

```sh
sudo apt install git cmake make clang-format gcc-arm-none-eabi libnewlib-arm-none-eabi
```

STM32CubeProgrammer comes from st.com. Add its `bin` folder to `PATH`, and install the udev rules it ships with so
the ST-LINK is usable without root.

## Get the source

```sh
git clone --recurse-submodules <repository url>
```

In a clone made without `--recurse-submodules`, fetch the vendor code afterwards:

```sh
git submodule update --init
```

## Build

```sh
./build.sh build            # Windows: build.bat build
./build.sh build release
```

The first build configures CMake into `build/<type>/`. The images land in `out/<type>/`, and the link step prints
how much flash and RAM the image uses.

`build/<type>/compile_commands.json` is there for editors and language servers.

## Flash

Connect the board's ST-LINK USB port (CN1), then:

```sh
./build.sh flash            # Windows: build.bat flash
```

This builds if needed, programs the `.elf` over SWD, verifies it and resets the board. The green LED then blinks
once a second.

## Console

The ST-LINK also provides a serial port. Open it at **115200 baud, 8 data bits, no parity, 1 stop bit**, with a
terminal that sends plain key codes (PuTTY, Tera Term, minicom, picocom, `screen`).

- Windows: the port shows up in Device Manager as "STMicroelectronics STLink Virtual COM Port (COMx)"
- Linux: usually `/dev/ttyACM0`, for example `picocom -b 115200 /dev/ttyACM0`

Press the black reset button to see the boot banner. `help` lists the commands.

## Board notes

The firmware is written for the NUCLEO-H743ZI and NUCLEO-H743ZI2 in their default solder-bridge configuration:

- The 8 MHz clock comes from the ST-LINK (MCO) into the HSE input
- USART3 on PD8/PD9 is routed to the ST-LINK virtual COM port
- Green LED LD1 on PB0 is the heartbeat, red LED LD3 on PB14 is the fault indicator

These settings are in the board folder under `firmware/bsp`.
