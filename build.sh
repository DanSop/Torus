#!/usr/bin/env bash
#
# Builds the Torus firmware. Run "./build.sh help" for the commands. All arguments are passed on to make.

set -euo pipefail
cd "$(dirname "$0")"

make -j"$(nproc)" "$@"
