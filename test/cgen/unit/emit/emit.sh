#!/bin/sh
# FILE: emit.sh
# DESC: Oracle of engine/emit/nodes.k (M3, tools/agents/tasks/T7-emit.md): expected
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
# Oracle of engine/emit/nodes.k (M3, tools/agents/tasks/T7-emit.md): expected
# values written by hand from cgen design §8.3 and golden/<p>/keel.*. Not
# model-generated. Run from the repository root (test/cgen/run.sh does).
set -u
SRC=tools/cgen/gen-k/engine/emit/emit_nodes.c
TESTMAIN=test/cgen/unit/emit/emit_main.c
DEPS=""
for f in $(find tools/cgen/src/engine tools/cgen/gen-k/engine -name '*.c' | sort); do
    case " $SRC " in *" $f "*) continue ;; esac
    DEPS="$DEPS $f"
done
BIN=$(mktemp); trap 'rm -f "$BIN"' EXIT
gcc -std=c2x -D_POSIX_C_SOURCE=200809L -I tools/cgen/src -I tools/cgen/gen -I tools/cgen/gen-k -I tools/cgen/gen-k/engine -I tools/cgen/gen-k/tool -Wall -Wextra \
    -fsanitize=address,undefined -fno-sanitize-recover=all -g -O0 \
    "$SRC" $DEPS "$TESTMAIN" -o "$BIN" || { echo "FAIL: compile error"; exit 1; }
ASAN_OPTIONS=detect_leaks=0 timeout 10 "$BIN" || { echo "FAIL: timed out or crashed (exit $?)"; exit 1; }
