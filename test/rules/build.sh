#!/bin/sh
# Builds the parity test into build/test-rules/.
set -e
cd "$(dirname "$0")/../.."
mkdir -p build/test-rules
${CC:-cc} -O2 -Wall -Wextra -DRULES_TEST -o build/test-rules/parity test/rules/parity.c test/rules/z80.c src/rules/*.c
