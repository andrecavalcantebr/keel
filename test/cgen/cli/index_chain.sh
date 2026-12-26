#!/bin/sh
# FILE: index_chain.sh
# DESC: An index over an element, over a call and over a C array of containers (findings P and T; spec §4.5)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Expected by hand: each result below. Every bracket of a path is translated by the type of what comes
# before it: `ptr` of a container, or C's own index over an array of containers.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/ic.k" <<'KEEL'
module ic;
import keel.slice as slice;
import keel.buffer as buffer;
pub typedef struct { i32 a; slice.slice i32 v; } P;
pub typedef struct { slice.slice i32 sub[2]; array slice.slice i32 arr[2]; slice.slice P ps; } h;
priv child slice.slice i32 rest(parent slice.slice i32 v) { return v[1..]; }
priv h *same(h *x) { return x; }
priv i32 elements(buffer.buffer slice.slice i32 *bb, slice.slice slice.slice slice.slice i32 deep) {
    i32 t = bb[0][1];                                      /* 2 */
    bb[1][0] += 10;                                        /* 14 */
    t += bb[bb[0][0]][0];                                  /* bb[1][0] = 14 */
    t += deep[0][1][0];                                    /* 14 */
    slice.slice i32 v = bb[0][1..3];
    return t + v[1];                                       /* 3 */
}
priv i32 fields(h *x) {
    i32 t = x->ps[1].v[2] + x->ps[0].a;                    /* 3 + 7 */
    t += same(x)->ps[1].a;                                 /* 8 */
    t += x->arr[1][0];                                     /* 14 */
    return t;                                              /* 32 */
}
priv i32 c_arrays(h *x) {
    i32 raw[3] = { 1, 2, 3 };
    slice.slice i32 loc[2] = { { 1, raw }, { 2, raw } };
    slice.slice i32 one = loc[1];
    slice.slice i32 grid[1][2] = { { { 3, raw }, { 3, raw } } };
    i32 t = (i32)slice.length(one) + (i32)slice.length(loc[1]) + (i32)slice.length(x->sub[1]);   /* 2 + 2 + 2 */
    t += loc[1][1] + x->sub[1][1] + grid[0][1][2];         /* 2 + 5 + 3 */
    foreach (i32 e, size_t i : loc[1]) t += e;             /* 3 */
    return t;                                              /* 19 */
}
pub int main(void) {
    i32 raw[3] = { 1, 2, 3 };
    i32 far[2] = { 4, 5 };
    slice.slice i32 two[2] = { { 3, raw }, { 2, far } };
    buffer.buffer slice.slice i32 bb = { 2, 2, two };
    slice.slice slice.slice i32 mid = { 2, two };
    slice.slice slice.slice slice.slice i32 deep = { 1, &mid };
    P ps[2] = { { 7, { 1, raw } }, { 8, { 3, raw } } };
    h x = { { { 1, raw }, { 2, far } }, { { 1, raw }, { 2, far } }, { 2, ps } };
    if (elements(&bb, deep) != 33) return 1;
    if (fields(&x) != 32) return 2;
    if (c_arrays(&x) != 19) return 3;
    if (rest(bb[0])[1] != 3 || slice.from(i32, raw, 3)[2] != 3) return 4;
    return 0;
}
KEEL
for std in c11 c2x; do
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/g-$std" -std=$std -Wall -Wextra -Werror "$d/ic.k" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: cgen or cc"; }
    "$d/run-$std" || fail "$std: wrong result ($?)"
done
echo ok
