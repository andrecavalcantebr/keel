#!/bin/sh
# FILE: placed_body.sh
# DESC: The out-of-line body of an instance is translated, placed by `instance` or by --instance
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
#
# A `pub` body without `inline`, and a `priv` helper, use the verbs and types of other
# modules, a defer, a foreach, a range and the second modifier of their own module.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }
cd "$d" || exit 2

cat > q.k <<'K'
module q type T;
import keel.slice as slice;
import keel.buffer as buffer;

pub modifier st byref { T *a; size_t n; }

priv size_t twice(st *s) { return s->n * 2; }

pub size_t sum(st *s, slice.slice T v) { return slice.length(v) + twice(s); }

pub T total(st *s) {
    slice.slice T v = slice.from(T, s->a, s->n);
    T acc = 0;
    size_t left = 0;
    defer left = 1;
    foreach (T x, size_t i : v) acc += x;
    slice.slice T w = v[1..];
    foreach (T x, size_t i : w) acc += x;
    return acc;
}
K
cat > place.k <<'K'
module place;
import q as q;
instance q.st i32;
instance q.st i64;
K
cat > main.k <<'K'
module main;
import q as q;
import keel.slice as slice;
instance q.st u32;
pub int main(void) {
    i32 raw[3] = { 1, 2, 3 };
    q.st i32 s = { raw, 3 };
    slice.slice i32 v = { 3, raw };
    if (q.sum(s, v) != 9) return 1;
    if (q.total(s) != 11) return 2;
    u32 more[2] = { 4, 5 };
    q.st u32 t = { more, 2 };
    if (q.total(t) != 14) return 3;
    return 0;
}
K
flags="--base-dir $base -I. -Wall -Wextra -Werror -Wno-unused-but-set-variable"
run() { "$cgen" $flags "$@" > out 2>&1 || { cat out; fail "$std: $*"; }; }
for std in c11 c2x; do
    g="-std=$std --dest-dir=g-$std -Ig-$std"
    run $g -c place.k -o place.o
    run $g main.k place.o -o prog
    ./prog || fail "$std: wrong result of the placed bodies ($?)"
    # the same bodies when the invocation is the owner
    run $g -c --instance "q.st i32" -o inst.o
    run $g main.k inst.o -o prog2
    ./prog2 || fail "$std: wrong result of --instance ($?)"
done
if grep -n 'slice\.\|foreach\|defer' g-c11/place.c g-c11/main.c g-c11/q_st_i32.c; then
    fail "keel left in a placed body"
fi
echo ok
