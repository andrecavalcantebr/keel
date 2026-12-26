#!/bin/sh
# FILE: dist_bootstrap.sh
# DESC: The bootstrap from lib/src of the distribution (cgen-tool-spec §8)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# The three steps, in a tree as `make dist` lays it out, outside the repository: the C compiler alone builds a
# cgen from gen-k/; that cgen translates the .k of lib/src; and, with no .k changed, what it writes is the
# gen-k/ of the distribution, byte for byte.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }
make -s dist-src DIST="$d" DIST_CGEN="$cgen" > "$d/out" 2>&1 || { cat "$d/out"; fail "dist-src"; }
cd "$d/lib/src" || exit 2
# the PATH has no cgen of its own to lend a hand
PATH=/usr/bin:/bin sh ./build.sh > "$d/out" 2>&1 || { tail -5 "$d/out"; fail "step 1: build.sh"; }
sh ./kgen.sh ./cgen "$d/again" > "$d/out" 2>&1 || { tail -5 "$d/out"; fail "step 2: the rebuilt cgen refuses a module"; }
diff -rq gen-k "$d/again" > "$d/out" || { head -5 "$d/out"; fail "step 2 does not write the distributed gen-k/ again"; }
echo ok
