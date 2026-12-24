# Version control

## Versioning

Versions follow SemVer (`MAJOR.MINOR.PATCH`) in `VERSION` (`0.x.y` until stable).

The Makefile combines `VERSION` with git state to produce the version string and image filenames:

| Tree state | Version string | Image basename |
|---|---|---|
| Clean tree on exact tag `v0.4.0` | `0.4.0` | `Torus-v0.4.0-<board>` |
| Clean tree on any other commit | `0.4.0-g1a2b3c4` | `Torus-v0.4.0-g1a2b3c4-<board>` |
| Uncommitted changes | `0.4.0-g1a2b3c4-dirty` | `Torus-v0.4.0-g1a2b3c4-dirty-<board>` |

A bare `X.Y.Z` string guarantees a clean build from the matching annotated tag. Version defines are injected only into `Srv_Version.c` behind a `version.txt` stamp file, so git/version changes recompile a single file. Builds outside a git checkout fall back to `unknown` for git fields.

## Pre-commit check

Run before committing or pushing (no hosted CI is configured):

```sh
./build.sh check   # Windows: build.bat check
```

This runs `clang-format --dry-run --Werror` on all non-vendor sources and builds with `-Werror`.

## Releasing

1. Update `VERSION` and commit.
2. Tag `HEAD` with an annotated tag (tag annotations serve as the changelog; list with `git tag -n`):
   ```sh
   git tag -a v0.4.0 -m "Non-blocking logging and BSP fixes"
   ```
3. Build release outputs and checksums:
   ```sh
   ./build.sh release   # Windows: build.bat release
   ```

`release` fails if the working tree is dirty or `HEAD` is not tagged `v<VERSION>`. On success, `build/` holds the `.elf`, `.bin`, `.hex`, `.map`, and `SHA256SUMS`.

## Updating vendor submodules

Vendor libraries are pinned to release tags under `firmware/third_party/` (see the table in [README.md](../README.md)). To bump a submodule:

```sh
cd firmware/third_party/<name>
git fetch --tags
git checkout <new-tag>
cd ../../..
./build.sh check   # Windows: build.bat check
git add firmware/third_party/<name>
git commit -m "Update <name> to <new-tag>"
```
