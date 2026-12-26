#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build Snails: ./build.sh (the firmware), ./build.sh --host (the simulator), ./build.sh --release X.Y
# fm1-base is in base/ (a git submodule); the app in app/.
set -e
cd "$(dirname "$0")"
exec python3 base/tools/build.py app "$@"
