#!/bin/sh
# run.sh [SECONDS]: MAME's Spectrum plays the original, src/rules plays the same moves, and compare looks at each pass.
# ESCAPE_MAME is the command for MAME, such as "Pinesy --".
: "${ESCAPE_MAME:?the command for MAME}"
cd "$(dirname "$0")/../.." || exit 1
mkdir -p build/test/spectrum
python3 -B tools/map/memory.py build/test/game.bin || exit 1
cc -O2 -w -std=gnu99 -o build/test/compare test/rules/compare.c src/rules/*.c || exit 1
export ESCAPE_MEMORY="$PWD/build/test/game.bin" ESCAPE_STATES="$PWD/build/test/states.bin" ESCAPE_ROM="$PWD/build/test/rom.bin"
d="$PWD/build/test/spectrum"
SDL_VIDEODRIVER=dummy timeout -k 5 55 $ESCAPE_MAME spectrum -video none -sound none -nothrottle -noplugins -skip_gameinfo -seconds_to_run "${1:-150}" \
    -autoboot_delay 0 -autoboot_script "$PWD/test/rules/record.lua" -cfg_directory "$d" -nvram_directory "$d" -snapshot_directory "$d" > build/test/spectrum.log 2>&1
build/test/compare build/test/game.bin build/test/states.bin build/test/rom.bin
rm -f build/test/states.bin
