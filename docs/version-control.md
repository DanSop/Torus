# Version control

This document describes the version numbering scheme, the naming of the build outputs, the release procedure and
the handling of vendor code.

## Version number

The firmware version follows the `MAJOR.MINOR.PATCH` format and is stored in the `VERSION` file.

| Field | Incremented when |
|---|---|
| Major | An incompatible change is made after the firmware has been declared stable. Until then it remains 0. |
| Minor | A feature is added. The increment is part of the change that adds the feature. |
| Patch | A defect or patch is corrected without adding a feature. |

## Version string

The build combines the version number with the state of the git repository to form the version string. The
firmware reports this string in its startup banner and in the output of the `version` command. The image files are
named after it.

| Built from | Version string | Image name |
|---|---|---|
| A clean working tree on the tag `v0.4.0` | `0.4.0` | `torus-<board>-v0.4.0` |
| Any other commit | `0.4.0+g1a2b3c4` | `torus-<board>-v0.4.0-g1a2b3c4` |
| A working tree with uncommitted changes | `0.4.0+g1a2b3c4.dirty` | `torus-<board>-v0.4.0-g1a2b3c4-dirty` |

The plain version number is used only when the working tree is clean and the current commit carries the matching
tag. An image that reports `0.4.0` is therefore guaranteed to be that release.

## Checks

The `check` command verifies the source formatting and builds the firmware with warnings treated as errors. Run it
before sharing a commit. The project does not use a hosted CI service.

## Releases

To create a release build, you must tag the commit and run the `release` command:

```sh
git tag -a v0.4.0 -m "Console command history and completion"
./build.sh release # Windows: build.bat release
```

The `release` command fails if the working tree has uncommitted changes or if the current commit is not tagged
`v<VERSION>`. Otherwise it runs `check` and writes a `SHA256SUMS` file alongside the images in the `build` folder.
The tag annotations serve as the changelog and can be listed with `git tag -n`.

## Vendor code

Vendor code is included as git submodules in the `firmware/third_party` folder. Each submodule is pinned to a release tag,
so vendor code changes only when a pin is deliberately updated. To update a submodule to a newer release:

```sh
cd firmware/third_party/<name>
git fetch --tags
git checkout <new tag>
cd ../../..
./build.sh check # Windows: build.bat check
git add firmware/third_party/<name>
git commit -m "Update <name> to <new tag>"
```
