#!/bin/sh
# FILE: paths.sh
# DESC: Hand-written oracle for tool/paths.c
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
# Hand-written oracle for tool/paths.c. Not model-generated.
set -u
SRC=tools/cgen/gen-k/tool/paths.c
TESTMAIN=test/cgen/unit/tool/paths_main.c
BIN=$(mktemp); trap 'rm -f "$BIN"' EXIT
gcc -std=c2x -D_POSIX_C_SOURCE=200809L -I tools/cgen/src -I tools/cgen/gen -I tools/cgen/gen-k -I tools/cgen/gen-k/engine -I tools/cgen/gen-k/tool -Wall -Wextra \
    -fsanitize=address,undefined -fno-sanitize-recover=all -g -O0 \
    "$SRC" "$TESTMAIN" -o "$BIN" || { echo "FAIL: compile error"; exit 1; }
timeout 10 "$BIN" || { echo "FAIL: timed out or crashed (exit $?)"; exit 1; }
