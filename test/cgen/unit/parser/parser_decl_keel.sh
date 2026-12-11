#!/bin/sh
# FILE: parser_decl_keel.sh
# DESC: Oracle for the m2-parser-decl-keel task
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
# Oracle for the m2-parser-decl-keel task. Not model-generated.
#
# Depends on parser_declarator_scan (parser_declarator.c) and parser_scan_opaque_until
# (parser_scan.c): this task composes them.
set -u
SRC=tools/cgen/gen-k/engine/parser/parser_decls.c
TESTMAIN=test/cgen/unit/parser/parser_decl_keel_main.c
# Every engine source except the one(s) under test. A hand-written list
# is not what this oracle checks — it only mirrors the call graph, and it
# rots silently: on 2026-09-27 adding one call to an existing recognizer
# broke four of these scripts in an afternoon, each as a link error that
# reads like a test failure. `$SRC` may name more than one file, and an
# empty one (a task not yet accepted) is fine: it compiles to nothing.
DEPS=""
for f in $(find tools/cgen/src/engine tools/cgen/gen-k/engine -name '*.c' | sort); do
    case " $SRC " in *" $f "*) continue ;; esac
    DEPS="$DEPS $f"
done
BIN=$(mktemp); trap 'rm -f "$BIN"' EXIT
gcc -std=c2x -D_POSIX_C_SOURCE=200809L -I tools/cgen/src -I tools/cgen/gen -I tools/cgen/gen-k -I tools/cgen/gen-k/engine -I tools/cgen/gen-k/tool -Wall -Wextra \
    -fsanitize=address,undefined -fno-sanitize-recover=all -g -O0 \
    "$SRC" $DEPS "$TESTMAIN" -o "$BIN" || { echo "FAIL: compile error"; exit 1; }
timeout 10 "$BIN" || { echo "FAIL: timed out or crashed (exit $?)"; exit 1; }
