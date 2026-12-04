#!/usr/bin/env bash
#
# Builds the Torus firmware. Run "./build.sh help" for the commands.

set -euo pipefail
cd "$(dirname "$0")"

COMMAND="${1:-build}"

make -j"$(nproc)" "$COMMAND"
