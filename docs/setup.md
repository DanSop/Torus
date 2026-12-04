# Setup

This document describes how to install the required tools, build the firmware, program the board and connect to
the console.

## Required tools

The following tools must be available on the `PATH`.

| Tool | Version | Purpose |
|---|---|---|
| Arm GNU Toolchain (`arm-none-eabi-gcc`) | 14.2 | Compiles and links the firmware. |
| GNU Make | 4.x | Runs the build. |
| Git | Any recent version | Retrieves the submodules and provides the version information. |
| STM32CubeProgrammer (`STM32_Programmer_CLI`) | Any recent version | Programs the board. |
| clang-format | 23 | Formats the source code. |

### Windows

The tools can be installed with [scoop](https://scoop.sh):

```
scoop install git make
scoop install extras/gcc-arm-none-eabi
```

`build.bat` relies on the Unix utilities that are distributed with Git for Windows, so a standard Git for Windows
installation is required. clang-format is distributed with LLVM and is also available as the `clang-format` Python
package.

### Linux

Fedora:

```sh
sudo dnf install git make clang-tools-extra arm-none-eabi-gcc-cs arm-none-eabi-newlib
```

Debian and Ubuntu:

```sh
sudo apt install git make clang-format gcc-arm-none-eabi libnewlib-arm-none-eabi
```

### STM32CubeProgrammer

STM32CubeProgrammer is available from st.com. After installation, add its `bin` folder to the `PATH`.

## Building

```sh
git clone --recurse-submodules <repository url>
cd Torus
./build.sh build            # Windows: build.bat build
```

The build writes the images to the `build` folder and the object files to `build/obj`. Run `./build.sh help`
(`build.bat help` on Windows) for a list of all commands.

## Programming the board

Connect the ST-LINK USB port of the board to the computer and run `./build.sh flash` (`build.bat flash` on
Windows). The command programs the image over SWD, verifies it and resets the board. The green LED then blinks
once per second.

## Console

The ST-LINK provides a virtual serial port, which the firmware uses for its console. Configure the terminal for
115200 baud, 8 data bits, no parity and 1 stop bit. On Windows the port appears as "STLink Virtual COM Port". On
Linux it is typically `/dev/ttyACM0`. Press the reset button to display the startup banner, and enter `help` for a
list of commands.
