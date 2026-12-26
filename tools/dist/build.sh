#!/bin/sh
# FILE: build.sh
# DESC: Rebuilds the cgen from lib/src of the distribution
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Nov, 2026
# LICENSE: GPL v3
# Rebuilds the cgen from lib/src (the cgen's source, with its support base
# already generated, and the C that cgen generated from the modules written in keel, in gen-k/). Writes ./cgen.
#
#   ./build.sh [compiler]    (default: cc)
#
# After a change in a .k: ./kgen.sh ./cgen gen-k, and ./build.sh again; twice when the change alters the C
# the cgen writes.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
cc=${1:-cc}
srcs=$(find "$here/src" "$here/gen-k" -name '*.c' | sort)
# Provenance for `cgen --cgen-version`: the commit comes from the VERSION of the
# distribution (no git here); the date and the compiler are those of this rebuild.
commit=$(sed -n 's/^commit //p' "$here/../../VERSION" 2>/dev/null || true)
date=$(date -u +%Y-%m-%dT%H:%M:%SZ)
ccid=$("$cc" --version 2>/dev/null | head -n1 | sed 's/"//g')
# shellcheck disable=SC2086
"$cc" -std=c2x -D_POSIX_C_SOURCE=200809L -O2 -DNDEBUG -I "$here/src" -I "$here/gen-k" -I "$here/gen-k/engine" -I "$here/gen-k/tool" \
  -DCGEN_BUILD_COMMIT="\"${commit:-unknown}\"" -DCGEN_BUILD_DATE="\"$date\"" \
  -DCGEN_BUILD_CC="\"${ccid:-unknown}\"" $srcs -lm -o cgen
echo "ok: ./cgen"
