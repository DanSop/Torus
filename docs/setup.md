# Setup

## Tools

All of these tools must be on the `PATH`.

| Tool | Version used | Needed for |
|---|---|---|
| Arm GNU Toolchain (`arm-none-eabi-gcc`) | 14.2 | Building the firmware |
| GNU Make | 4.x | Building the firmware |
| Git | Any recent version | The submodules and the version string |
| STM32CubeProgrammer (`STM32_Programmer_CLI`) | Any recent version | The `flash` command |
| clang-format | 23 | The `format` and `check` commands |

On Windows the tools can be installed with [scoop](https://scoop.sh):

```
scoop install git make
scoop install extras/gcc-arm-none-eabi
```

`build.bat` uses the Unix tools that are included with Git for Windows. Because of this Git must be installed as a
normal Git for Windows installation.

On Fedora:

```sh
sudo dnf install git make clang-tools-extra arm-none-eabi-gcc-cs arm-none-eabi-newlib
```

On Debian or Ubuntu:

```sh
sudo apt install git make clang-format gcc-arm-none-eabi libnewlib-arm-none-eabi
```

STM32CubeProgrammer can be downloaded from st.com. Its `bin` folder must be added to the `PATH`. On Windows
clang-format is included with LLVM and it is also available as the Python package `clang-format`.

## Build

```sh
git clone --recurse-submodules <repository url>
cd Torus
./build.sh build            # Windows: build.bat build
```

The images are written to the `build` folder and the object files are placed below it. Run `./build.sh help` (or `build.bat help`) to
list the other commands.

## Flash

Connect the ST-LINK USB port of the board and run `./build.sh flash` (or `build.bat flash` on Windows). This command programs the image over SWD,
verifies it and then resets the board. After the reset the green LED blinks once every second.

## Console

The ST-LINK also provides a serial port. The settings are **115200 baud, 8 data bits, no parity and 1 stop bit**.
On Windows the port is a COM port that is named "STLink Virtual COM Port". On Linux the port is usually
`/dev/ttyACM0`. Press the reset button to see the boot banner and type `help` to list the commands.
