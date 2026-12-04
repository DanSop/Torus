# Torus

Torus is a base for embedded firmware projects. It provides a layered FreeRTOS application with a serial
console, and it is built with GNU Make and the Arm GNU Toolchain.

The code that depends on a board is kept in one folder, so the same base can be used for other hardware. The
board it supports today is the ST NUCLEO-H743ZI.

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
| `build [debug\|release]` | Build the firmware. The default is `debug` |
| `flash [debug\|release]` | Build, then program the board |
| `clean` | Remove the `build` and `out` folders |
| `format` | Format the sources |
| `check` | Check formatting, then build debug and release |
| `release` | Run `check`, then checksum the release image of a tagged commit |

Images are written to `out/<type>/`.

## Repository

| Folder | Holds |
|---|---|
| `firmware/` | The firmware source |
| `third_party/` | Vendor code, as git submodules |
| `docs/` | Documentation |

## Documentation

- [Architecture](docs/architecture.md): how the firmware is structured and how to extend it
- [Setup](docs/setup.md): installing the tools, building, flashing and opening the console
- [Version control](docs/version-control.md): version numbers, image names, tags and vendor code
