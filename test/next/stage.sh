#!/bin/sh
# stage.sh NAME "STEPS" SECONDS TIME ...: runs the NEX with the steps of stage.lua, and saves
# a picture at each TIME in build/test/NAME/.
# ESCAPE_HARNESS is the folder of pinesy-harness, ESCAPE_BUILD the build: release (the default) or debug.
: "${ESCAPE_HARNESS:?the folder of pinesy-harness}"
root=$(cd "$(dirname "$0")/../.." && pwd); build=${ESCAPE_BUILD:-release}; name=$1; steps=$2; seconds=$3; shift 3
mkdir -p "$root/build/test/$name"; scn="$root/build/test/$name.scn"
# the harness takes no name with a space, so NextZXOS gives the tape its name
cp "$root/original/The Great Escape.tap" "$root/build/test/tape.tap"
cat > "$scn" <<EOF
put $root/build/$build/TheGreatEscape.nex /escape/TheGreatEscape.nex
put $root/build/test/tape.tap /escape/tape.tap
autostart .cd "/escape"
autostart MOVE "tape.tap" TO "The Great Escape.tap"
autostart .nexload TheGreatEscape.nex
no-network
mame -nothrottle
snap $*
seconds $seconds
timeout ${ESCAPE_TIMEOUT:-55}
EOF
ESCAPE_MAP="$root/build/$build/tmp/TheGreatEscape.map" ESCAPE_STAGE="$steps" PINESY_HARNESS_PROBE="$root/test/next/stage.lua" \
PINESY_HARNESS_RUNS="${PINESY_HARNESS_RUNS:-$root/build/test/runs}" \
    python3 "$ESCAPE_HARNESS/run.py" "$scn" > "$root/build/test/$name.log" 2>&1
grep '^exit\|FAIL\|rror' "$root/build/test/$name.log"
run="${PINESY_HARNESS_RUNS:-$root/build/test/runs}/$name/latest"
grep 'harness: stage\|harness: log\|LUA' "$run/mame.log" | sed 's/harness: //' > "$root/build/test/$name.txt"
cp "$run"/snap/snap-*.png "$root/build/test/$name/" 2>/dev/null
