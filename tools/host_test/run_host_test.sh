#!/bin/sh
# Compiles the real gesture.cpp for a PC and replays recordings through it.
# Usage:  tools/host_test/run_host_test.sh <folder with gesture.cpp and gesture.h, i.e. src/gesture> <data folder>
# Needs g++ (Linux, macOS, or WSL on Windows).
set -e
SRC="$1"; DATA="$2"
HERE="$(cd "$(dirname "$0")" && pwd)"
g++ -std=c++17 -Wall -Wextra -O1 -I"$HERE/stubs" -I"$SRC" -DREPLAY_BUILD \
    "$HERE/replay.cpp" "$SRC/gesture.cpp" -o /tmp/replay_gestures
/tmp/replay_gestures "$DATA"/*.csv
