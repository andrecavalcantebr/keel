#!/bin/sh
# FILE: memory.sh
# DESC: Unit test of the tool memory counters
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
set -eu
BIN=$(mktemp); ERR=$(mktemp)
trap 'rm -f "$BIN" "$ERR"' EXIT
gcc -std=c2x -D_POSIX_C_SOURCE=200809L -I tools/cgen/src -I tools/cgen/gen -I tools/cgen/gen-k -I tools/cgen/gen-k/engine -I tools/cgen/gen-k/tool -Wall -Wextra \
    -fsanitize=address,undefined -fno-sanitize-recover=all -g \
    test/cgen/unit/tool/memory_main.c tools/cgen/src/tool/memory.c -o "$BIN"
"$BIN" 2>"$ERR"
grep -q 'configured limit 256 bytes.*CGEN_ARENA_CAPACITY.*\[implementation-limit\]' "$ERR"
