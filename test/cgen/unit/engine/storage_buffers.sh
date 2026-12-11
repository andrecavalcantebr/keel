#!/bin/sh
set -eu
BIN=$(mktemp)
trap 'rm -f "$BIN"' EXIT
gcc -std=c2x -D_POSIX_C_SOURCE=200809L -I tools/cgen/src -I tools/cgen/gen -I tools/cgen/gen-k -I tools/cgen/gen-k/engine -I tools/cgen/gen-k/tool -Wall -Wextra \
    -fsanitize=address,undefined -fno-sanitize-recover=all -g \
    test/cgen/unit/engine/storage_buffers_main.c \
    $(find tools/cgen/src/engine tools/cgen/gen-k/engine -name '*.c') -o "$BIN"
"$BIN"
