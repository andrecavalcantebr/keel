#!/bin/sh
# FILE: output.sh
# DESC: Hand-written oracle for tool/output.c (revision 03, Q11): a leftover `.keel.<pid>.tmp` of
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Hand-written oracle for tool/output.c (revision 03, Q11): a leftover `.keel.<pid>.tmp` of a crash
# no longer fails the next write; a planted symlink still does, and is never followed.
set -u
cd "$(dirname "$0")/../../../.." || exit 2
SRC="tools/cgen/gen-k/tool/output.c tools/cgen/src/tool/memory.c"
BIN=$(mktemp); trap 'rm -f "$BIN"' EXIT
gcc -std=c2x -D_POSIX_C_SOURCE=200809L -I tools/cgen/src -I tools/cgen/gen -I tools/cgen/gen-k -I tools/cgen/gen-k/engine -I tools/cgen/gen-k/tool -Wall -Wextra \
    -fsanitize=address,undefined -fno-sanitize-recover=all -g -O0 \
    $SRC test/cgen/unit/tool/output_main.c -o "$BIN" || { echo "FAIL: compile error"; exit 1; }
out=$("$BIN" 2>&1); code=$?
if [ "$code" != 0 ]; then echo "FAIL: exit $code"; echo "$out"; exit 1; fi
echo "$out" | tail -1
