# Version control

How versions are numbered, how an image is traced back to its source, and how releases and vendor code are
handled.

## Version number

The version is `MAJOR.MINOR.PATCH` and lives in one place, the `VERSION` file at the repository root.

- **Minor** goes up with every feature. This is the number that moves most.
- **Patch** goes up for a fix that adds nothing.
- **Major** stays at 0 until the firmware is declared stable, then goes up on incompatible changes.

The change that adds a feature also bumps `VERSION`.

## Version string

The build reads `VERSION` and asks git where the source stands. Together they give the string the firmware prints
in its boot banner and in the `version` command:

| Built from | Version string |
|---|---|
| A clean tree on the tag `v0.4.0` | `0.4.0` |
| Any other commit | `0.4.0+g1a2b3c4` |
| A tree with uncommitted changes | `0.4.0+g1a2b3c4.dirty` |

Only a clean tree sitting exactly on its tag carries the plain number, so an image that says `0.4.0` is that
release and nothing else. The `version` command also shows the branch, the commit date, the build type and the
compiler.

## Image names

Images are written to `out/<type>/` under a name built from the same information:

```
torus-<board>-v<version>[-g<hash>][-dirty][-debug].<elf|bin|hex|map>
```

| Build | Name |
|---|---|
| Release build of the tag `v0.4.0` | `torus-<board>-v0.4.0.bin` |
| Release build of another commit | `torus-<board>-v0.4.0-g1a2b3c4.bin` |
| Debug build with local changes | `torus-<board>-v0.4.0-g1a2b3c4-dirty-debug.bin` |

Each build replaces the previous images in its folder.

## Checks

`build check` is the gate before a commit is shared. It stops at the first failure:

1. Formatting matches `.clang-format`
2. The debug build compiles with warnings as errors
3. The release build compiles with warnings as errors

There is no hosted CI; this command is the pipeline.

## Releases

1. Make sure `VERSION` holds the new number and everything is committed.
2. Tag the commit with a line saying what the version adds:

   ```sh
   git tag -a v0.4.0 -m "Console command history and completion"
   ```

3. Build the release:

   ```sh
   ./build.sh release        # Windows: build.bat release
   ```

   It runs `check`, refuses to continue when the tree is dirty or HEAD is not tagged `v<VERSION>`, and writes
   `SHA256SUMS` next to the images in `out/release/`.

4. Push the commit and the tag.

`git tag -n` lists every release with its line, which takes the place of a changelog file.

## Vendor code

Vendor code is not copied into the repository. Each vendor project is a git submodule under `third_party/`, pinned
to a release tag. A submodule is fixed to one exact commit, so vendor code only changes when the pin is moved on
purpose. `git submodule status` shows the pinned versions.

To move one to a newer release:

```sh
cd third_party/<name>
git fetch --tags
git checkout <new tag>
cd ../..
./build.sh check
git add third_party/<name>
git commit -m "Update <name> to <new tag>"
```

The update is one commit, so it can be reviewed on its own and reverted if it causes trouble.
