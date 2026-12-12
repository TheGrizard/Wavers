#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build Wavers: ./build.sh (the firmware), ./build.sh --host (the simulator), ./build.sh --release X.Y
# fm1-base is in base/ (a git submodule, as After Images and Expectation Reality have it); the app in app/.
set -e
cd "$(dirname "$0")"
export X0X_FONTSET="${X0X_FONTSET:-terminus}"
exec python3 base/tools/build.py app "$@"
