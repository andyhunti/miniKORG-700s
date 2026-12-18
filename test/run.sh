#!/bin/sh
# Build and run the desktop gate tests. Needs a C++17 compiler; no Teensy or Arduino tools.
#   test/run.sh                    test the sketch in this checkout
#   test/run.sh path/to/other.ino  test another version of the sketch
set -e
here=$(cd "$(dirname "$0")" && pwd)
sketch=${1:-$here/../Firmware/miniKORG-700sMIDI_CV/miniKORG-700sMIDI_CV.ino}
sketch=$(cd "$(dirname "$sketch")" && pwd)/$(basename "$sketch")
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT

# Declare the sketch's functions up front, as the Arduino builder does.
tr -d '\r' < "$sketch" | sed -n -E 's/^([A-Za-z_][A-Za-z0-9_]* +[A-Za-z_][A-Za-z0-9_]*\([^)]*\)) *\{.*/\1;/p' > "$out/prototypes.h"

${CXX:-c++} -std=c++17 -Wall -I"$here/stubs" -I"$here" -I"$out" -DSKETCH="\"$sketch\"" "$here/gate_test.cpp" -o "$out/gate_test"
"$out/gate_test"
