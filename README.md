# Torus

Embedded firmware for an STM32H7 development board. It is a layered FreeRTOS application with a serial console,
built with CMake and the Arm GNU Toolchain.

## Getting started

Install the tools listed in [docs/setup.md](docs/setup.md), then:

```sh
git clone --recurse-submodules <repository url>
cd Torus
./build.sh build          # Windows: build.bat build
./build.sh flash
```

`build.bat` on Windows and `build.sh` on Linux take the same commands:

| Command | What it does |
|---|---|
| `build [debug\|release]` | Configure and build. The default is `debug` |
| `flash [debug\|release]` | Build, then program the board |
| `clean` | Remove the `build` and `out` folders |
| `format` | Format the sources |
| `check` | Check formatting, then build debug and release |
| `release` | Run `check`, then verify and checksum the release image |

Images are written to `out/<type>/`.

## Repository

| Folder | Holds |
|---|---|
| `firmware/` | The firmware source |
| `third_party/` | Vendor code, as git submodules |
| `cmake/` | Toolchain file and build helper scripts |
| `docs/` | Documentation |

## Documentation

- [Architecture](docs/architecture.md): how the firmware is structured and how to extend it
- [Setup](docs/setup.md): installing the tools, building, flashing and opening the console
- [Version control](docs/version-control.md): version numbers, image names, tags and vendor code
