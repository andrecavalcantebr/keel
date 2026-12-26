#!/bin/sh
# FILE: generic_body.sh
# DESC: Constructions over a container inside the body of a generic, and the headers they need
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Expected by hand: each result below. `app` sorts before `keel/`, so the header of a body that
# only indexes or traverses has to include the container's verbs by itself.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }
cd "$d" || exit 2

cat > acc.k <<'K'
module acc type T;
import keel.slice as slice;
import keel.buffer as buffer;
import keel.array as array;
pub modifier st byref { T *a; size_t n; }
pub inline T first(st *s, slice.slice T v) { return v[0]; }
pub inline T each(st *s, buffer.buffer T *b) { T t = 0; foreach (T x, size_t i : b) t += x; return t; }
pub inline T step(st *s, slice.slice T v) { T t = 0; walk (T *x, slice.cursor c : v) { t += *x; } return t; }
pub inline T rest(st *s, slice.slice T v) { T t = 0; foreach (T x, size_t i : v[1..]) t += x; return t; }
pub inline T tail(st *s, slice.slice T v) { slice.slice T w = v[1..]; return w[0]; }
K
# the container is only in the body: no signature names it
cat > own.k <<'K'
module own type T;
import keel.slice as slice;
import keel.array as array;
pub modifier st byref { T *a; size_t n; }
pub inline T last(st *s) { slice.slice T v = slice.from(T, s->a, s->n); return v[s->n - 1]; }
pub inline T local(st *s) { array T z[3] = {0}; z[1] = s->a[0]; slice.slice T v = z[1..]; return v[0]; }
K
# the containers are fields of the modifier itself
cat > fld.k <<'K'
module fld type T;
import keel.slice as slice;
import keel.buffer as buffer;
pub modifier st byref { slice.slice T v; buffer.buffer T *b; }
pub inline T head(const st *s) { return s->v[0]; }
pub inline T each(const st *s) { T t = 0; foreach (T x, size_t i : s->v) t += x; walk (T *x, buffer.cursor c : s->b) { t += *x; } return t; }
K
cat > app.k <<'K'
module app;
import keel.slice as slice;
pub inline i32 head(slice.slice i32 v) { return v[0]; }
K
cat > main.k <<'K'
module main;
import app as app;
import acc as acc;
import own as own;
import fld as fld;
import keel.slice as slice;
import keel.buffer as buffer;
pub int main(void) {
    i32 raw[3] = { 4, 5, 6 };
    slice.slice i32 v = { 3, raw };
    buffer.buffer i32 b = { 3, 3, raw };
    acc.st i32 s = { raw, 3 };
    own.st i32 o = { raw, 3 };
    fld.st i32 g = { v, &b };
    if (fld.head(g) != 4 || fld.each(g) != 30) return 9;
    if (app.head(v) != 4) return 1;
    if (acc.first(s, v) != 4) return 2;
    if (acc.each(s, b) != 15) return 3;
    if (acc.step(s, v) != 15) return 4;
    if (acc.tail(s, v) != 5) return 5;
    if (acc.rest(s, v) != 11) return 8;
    if (own.last(o) != 6) return 6;
    if (own.local(o) != 4) return 7;
    return 0;
}
K
for std in c11 c2x; do
    "$cgen" --base-dir "$base" -I. --dest-dir=g-$std -std=$std -Wall -Wextra -Werror -Wno-unused-parameter main.k -o run-$std > out 2>&1 ||
        { cat out; fail "$std: cgen or cc"; }
    ./run-$std || fail "$std: wrong result ($?)"
done

# what the emitter does not cover is refused at its place in the generic, and not written as it is
cat > raw.k <<'K'
module raw type T;
pub modifier st byref { array T z[3]; }
pub inline T each(st *s) {
    T t = 0;
    foreach (T x, size_t i : s->z) t += x;
    return t;
}
K
cat > useraw.k <<'K'
module useraw;
import raw as raw;
pub void f(raw.st i32 *s) { (void)s; }
K
"$cgen" --base-dir "$base" -I. --stop-after=gen --dest-dir=g-raw useraw.k > out 2>&1 && fail "foreach over an array field was accepted"
grep -q '^raw\.k:5:5: error: .*\[implementation-limit\]$' out || { cat out; fail "the refusal does not point at the generic"; }
echo ok
