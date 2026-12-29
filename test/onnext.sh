#!/bin/sh
# The rules as they run on the Next, against the same rules on this computer,
# which test/rules/run.sh compares with the original. Three games at a time.
# Needs SAMFOX_NEX, SAMFOX_TAP, SAMFOX_MAP, and HARNESS, the pinesy-harness folder.
: "${SAMFOX_NEX:?}" "${SAMFOX_TAP:?}" "${SAMFOX_MAP:?}" "${HARNESS:?}"
export SAMFOX_NEX SAMFOX_TAP SAMFOX_MAP
here=$(cd "$(dirname "$0")" && pwd)
out="$here/../build/onnext"
rm -rf "$out" && mkdir -p "$out"
cc -O2 -Wall -Wextra -DRULES_TEST -o "$out/replay" "$here/rules/replay.c" "$here"/../src/rules/*.c || exit 1
for ways in 1 0112 12011; do
    (SAMFOX_WAYS=$ways SAMFOX_LOG="$out/$ways.rec" PINESY_HARNESS_PROBE="$here/onnext.lua" \
        PINESY_HARNESS_RUNS="$out/runs$ways" PINESY_HARNESS_IMAGES="${PINESY_HARNESS_IMAGES:-$out}/$ways" \
        python3 "$HARNESS/run.py" "$here/scenarios/onnext.scn" > "$out/$ways.txt" 2>&1
     "$out/replay" "$SAMFOX_TAP" "$out/$ways.rec" > "$out/$ways.result" || : > "$out/bad"
     echo "$ways: $(cat "$out/$ways.result")") &
done
wait
[ ! -e "$out/bad" ]
