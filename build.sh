#!/usr/bin/env bash
#
# Builds the Torus firmware. Run "./build.sh help" for the commands.

set -euo pipefail
cd "$(dirname "$0")"

COMMAND="${1:-build}"
TYPE="${2:-debug}"

usage() {
    echo "Usage: ./build.sh <command> [debug|release]"
    echo
    echo "  build [type]   Configure and build the firmware (default: debug)"
    echo "  flash [type]   Build, then program the board"
    echo "  clean          Remove the build and out folders"
    echo "  format         Format the sources with clang-format"
    echo "  check          Check formatting, then build debug and release"
    echo "  release        Run check, then verify and checksum the release image"
    echo "  help           Show this text"
}

build() {
    if [[ "$1" != "debug" && "$1" != "release" ]]; then
        echo "Build type must be debug or release."
        exit 1
    fi

    cmake --preset "$1" -G "Unix Makefiles"
    cmake --build --preset "$1" --parallel "$(nproc)"
}

flash() {
    build "$1"
    cmake --build --preset "$1" --target flash
}

check() {
    cmake -DMODE=check -P cmake/format.cmake
    build debug
    build release
}

release() {
    check
    cmake -DGENERATED_DIR=build/release/generated -DOUT_DIR=out/release -P cmake/release.cmake
}

case "$COMMAND" in
    build)   build "$TYPE" ;;
    flash)   flash "$TYPE" ;;
    clean)   cmake -E rm -rf build out ;;
    format)  cmake -DMODE=fix -P cmake/format.cmake ;;
    check)   check ;;
    release) release ;;
    help)    usage ;;
    *)
        echo "Unknown command: $COMMAND"
        usage
        exit 1
        ;;
esac
