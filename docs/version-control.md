# Version control

## Versioning

Versions use SemVer (`MAJOR.MINOR.PATCH`) stored in `VERSION` (`0.x.y` until stable).

The Makefile combines `VERSION` with git state into the version string and image filenames:

| Tree state | Version string | Image basename |
|---|---|---|
| Clean tree on exact tag `v0.4.0` | `0.4.0` | `Torus-v0.4.0-<board>` |
| Clean tree on any other commit | `0.4.0-g1a2b3c4` | `Torus-v0.4.0-g1a2b3c4-<board>` |
| Uncommitted changes | `0.4.0-g1a2b3c4-dirty` | `Torus-v0.4.0-g1a2b3c4-dirty-<board>` |

- A bare `X.Y.Z` string guarantees a clean build from the matching annotated tag.
- Version macros are injected only into `Srv_Version.c` and gated by a `version.txt` stamp file, so git/version changes recompile a single object file.
- Builds outside a git checkout degrade gracefully to `unknown` for git metadata.

## Pre-commit check

Run before committing or pushing (no hosted CI is configured):

```sh
./build.sh check   # Windows: build.bat check
```

This runs `clang-format --dry-run --Werror` across all non-vendor sources and builds with `-Werror`.

## Releasing

1. Update `VERSION` and commit.
2. Tag `HEAD` with an annotated tag (annotations serve as the changelog — list with `git tag -n`):
   ```sh
   git tag -a v0.4.0 -m "Non-blocking logging and BSP fixes"
   ```
3. Build release artifacts and checksums:
   ```sh
   ./build.sh release   # Windows: build.bat release
   ```

`release` aborts if the tree is dirty or `HEAD` is not tagged `v<VERSION>`. On success, `build/` contains the `.elf`, `.bin`, `.hex`, `.map`, and `SHA256SUMS`.

## Vendor submodules

Vendor drivers, CMSIS, and FreeRTOS live as pinned git submodules under `firmware/third_party/`:

| Submodule | Path | Pinned tag |
|---|---|---|
| `FreeRTOS-Kernel` | `firmware/third_party/FreeRTOS-Kernel` | `V11.3.3` |
| `cmsis_core` | `firmware/third_party/cmsis_core` | `v5.9.0_20250520` |
| `cmsis_device_h7` | `firmware/third_party/cmsis_device_h7` | `v1.10.8` |
| `stm32h7xx_hal_driver` | `firmware/third_party/stm32h7xx_hal_driver` | `v1.11.7` |

To bump a submodule to a newer release tag:

```sh
cd firmware/third_party/<name>
git fetch --tags
git checkout <new-tag>
cd ../../..
./build.sh check   # Windows: build.bat check
git add firmware/third_party/<name>
git commit -m "Update <name> to <new-tag>"
```
