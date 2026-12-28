#!/bin/sh
set -eu
cd "$(dirname "$0")"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$PWD/build/jieli}"
sdk="${FM1_DOCK:-$PWD/build/sdk}"
mkdir -p build
cc -std=c99 -Isrc/core -I"$sdk/firmware/dock" tests/dock.c src/core/*.c -lm -o build/test_dock
./build/test_dock
python3 "$sdk/tools/hbmod.py" "$PWD/src/MineSynth"
cp "$sdk/build/modules/MineSynth.dock" build/MineSynth.dock
python3 "$sdk/tools/hbmod.py" --info build/MineSynth.dock
