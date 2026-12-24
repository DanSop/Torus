#!/usr/bin/env bash
#
# Torus build wrapper; forwards all arguments to make ("./build.sh help" lists targets).

set -euo pipefail
cd "$(dirname "$0")"

make -j"$(nproc)" "$@"
