# Torus

Torus is a base for embedded firmware projects for various research and test applications. It provides a layered FreeRTOS application with a serial
console and it is built with GNU Make and the Arm GNU Toolchain.

The code that depends on a board is kept in one folder therefore the same base can be used for other hardware if desired. The
board it supports are shown in the bsp section.

## Getting started

Install the tools listed in [docs/setup.md](docs/setup.md), then:

```sh
git clone --recurse-submodules <repository url>
cd Torus
./build.sh build          # Windows: build.bat build
./build.sh flash
```

`build.bat` on Windows and `build.sh` on Linux take the same commands:

| Command | Resulting Output |
|---|---|
| `build` | Build the firmware |
| `flash` | Build and then program the board |
| `clean` | Remove the `build` folder |
| `format` | Format the files using clang |
| `check` | Check formatting and then build with warnings as errors |
| `release` | Run `check` and then checksum the image of a tagged commit |

Images are written to the `build` folder.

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
