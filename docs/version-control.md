# Version control

## Version number

The version has the form `MAJOR.MINOR.PATCH` and it is kept in the `VERSION` file.

- **Minor** is increased with every feature. It is increased in the same change that adds the feature.
- **Patch** is increased for a fix that does not add a feature.
- **Major** stays at 0 until the firmware is declared stable.

## Version string

The build combines the `VERSION` file with the state of the git repository. The firmware prints the resulting
version string in its boot banner and in the `version` command. The image files are also named after it.

| Built from | Version string | Image name |
|---|---|---|
| A clean tree on the tag `v0.4.0` | `0.4.0` | `torus-<board>-v0.4.0` |
| Any other commit | `0.4.0+g1a2b3c4` | `torus-<board>-v0.4.0-g1a2b3c4` |
| A tree with uncommitted changes | `0.4.0+g1a2b3c4.dirty` | `torus-<board>-v0.4.0-g1a2b3c4-dirty` |

The plain version number is only used for a clean tree that is on its tag. This means that an image that reports
`0.4.0` is exactly that release.

## Checks

`build check` verifies the formatting and then builds the firmware with warnings treated as errors. Run it before
a commit is shared. There is no hosted CI for this project.

## Releases

A release is made by tagging the commit and then running the `release` command:

```sh
git tag -a v0.4.0 -m "Console command history and completion"
./build.sh release        # Windows: build.bat release
```

The `release` command stops if the tree has uncommitted changes or if the commit is not tagged `v<VERSION>`.
Otherwise it runs `check` and writes a `SHA256SUMS` file next to the images in `build/`. The tag messages are used
in place of a changelog and `git tag -n` lists them.

## Vendor code

The vendor code is kept in git submodules under `third_party/`. Each submodule is pinned to a release tag. This
means that the vendor code only changes when the pin is moved on purpose. A submodule is moved to a newer release
with the following commands:

```sh
cd third_party/<name>
git fetch --tags
git checkout <new tag>
cd ../..
./build.sh check          # Windows: build.bat check
git add third_party/<name>
git commit -m "Update <name> to <new tag>"
```
