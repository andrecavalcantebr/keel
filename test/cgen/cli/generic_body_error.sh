#!/bin/sh
# FILE: generic_body_error.sh
# DESC: An error that only the instance's arguments show is reported in the generic (finding P)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Expected by hand: `s->a` has no known type while `T` is opaque; as an instance it is an `i32 *`, and
# `slice.from(s->a, s->n)` lacks the type. The diagnostic is the one an ordinary module gets, at the
# line of the generic, once, and nothing is left for the C compiler to say.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }
cd "$d" || exit 2

cat > gg.k <<'KEEL'
module gg type T;
import keel.slice as slice;
pub modifier st byref { T *a; size_t n; }
pub inline size_t bad(st *s) {
    slice.slice T v = slice.from(s->a, s->n);
    return slice.length(v);
}
KEEL
cat > ug.k <<'KEEL'
module ug;
import gg;
pub size_t f(gg.st i32 *s, gg.st u8 *t) { return gg.bad(s) + gg.bad(t); }
KEEL
"$cgen" --base-dir "$base" -I. --dest-dir=g -c ug.k -o ug.o > out 2>&1 && fail "accepted"
grep -c '^gg\.k:5:34: error: .*\[not-a-container-expression\]$' out > n
[ "$(cat n)" = 1 ] || { cat out; fail "not reported once at gg.k:5:34"; }
[ "$(wc -l < out)" = 1 ] || { cat out; fail "more than the one diagnostic"; }
echo ok
