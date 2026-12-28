#!/bin/sh
# replay.sh [SECONDS]: plays a list of moves on the Next, then with the same rules on the computer, and compares.
root=$(cd "$(dirname "$0")/../.." && pwd)
"$root/test/next/stage.sh" replay "17 replay 50; 18 start" "${1:-60}" 30
python3 -B "$root/tools/map/memory.py" "$root/build/test/game.bin" &&
cc -O1 -w -std=gnu99 -fpack-struct=1 -o "$root/build/test/replay-host" "$root/test/next/replay.c" "$root"/src/rules/*.c &&
    "$root/build/test/replay-host" "$root/build/test/game.bin" "$root/build/test/replay.txt"
