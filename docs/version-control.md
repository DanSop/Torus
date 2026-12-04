# Version control

## Version number

The version is `MAJOR.MINOR.PATCH`, kept in the `VERSION` file.

- **Minor** goes up with every feature, in the same change that adds it.
- **Patch** goes up for a fix that adds nothing.
- **Major** stays at 0 until the firmware is declared stable.

## Version string

The build combines `VERSION` with the git state. The firmware prints the result in its boot banner and in the
`version` command, and the image files are named after it.

| Built from | Version string | Image name |
|---|---|---|
| A clean tree on the tag `v0.4.0` | `0.4.0` | `torus-<board>-v0.4.0` |
| Any other commit | `0.4.0+g1a2b3c4` | `torus-<board>-v0.4.0-g1a2b3c4` |
| Uncommitted changes | `0.4.0+g1a2b3c4.dirty` | `torus-<board>-v0.4.0-g1a2b3c4-dirty` |

A debug build adds `-debug` to the image name. Only a clean tree on its tag carries the plain number, so an image
that says `0.4.0` is that release and nothing else.

## Checks

`build check` verifies the formatting and builds debug and release with warnings as errors. Run it before sharing
a commit. There is no hosted CI.

## Releases

```sh
git tag -a v0.4.0 -m "Console command history and completion"
./build.sh release
```

`release` refuses a dirty tree or a commit that is not tagged `v<VERSION>`, runs `check`, and writes `SHA256SUMS`
next to the images in `out/release/`. The tag messages take the place of a changelog: `git tag -n` lists them.

## Vendor code

Vendor code lives in git submodules under `third_party/`, each pinned to a release tag, so it only changes when
the pin is moved on purpose. To move one:

```sh
cd third_party/<name>
git fetch --tags
git checkout <new tag>
cd ../..
./build.sh check
git add third_party/<name>
git commit -m "Update <name> to <new tag>"
```
