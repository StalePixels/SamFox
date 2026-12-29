#!/bin/sh
# Compares our rules with the original's code, in 6 runs at the same time.
# ORIGINAL is the player's own SAMFOX.TAP. HANDS is the hands of each seed.
: "${ORIGINAL:?set ORIGINAL to the path of SAMFOX.TAP}"
here=$(cd "$(dirname "$0")" && pwd)
"$here/build.sh" || exit 1
run="$here/../../build/test-rules/parity"
bad="$here/../../build/test-rules/bad"
rm -f "$bad"
for mode in auto 0 1 3 6 9; do
    "$run" "$ORIGINAL" "${FIRST:-1}" "${SEEDS:-10}" "${HANDS:-60}" $mode || : > "$bad" &
done
wait
[ ! -e "$bad" ]
