#!/bin/sh
# FILE: field_function_pointer.sh
# DESC: The parameters of a pointer to function, in a field and in a `typedef`, are translated (finding Q)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Expected by hand: each result below. A type that only shows up in a parameter list needs no
# definition ahead of it, so an instance over a type of the module itself is accepted there.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/geo.k" <<'KEEL'
module geo;
pub typedef struct { i32 x; } P;
pub tags axis [X, Y];
KEEL
cat > "$d/gen.k" <<'KEEL'
module gen type T;
import geo as geo;
import keel.slice as slice;
pub modifier st byref { T *a; T (*pick)(const geo.P *p, T other); T (*add)(slice.slice T, i32 k); }
pub inline T total(const st *s, size_t n) { return s->add(slice.from(T, s->a, n), 1); }
pub inline T call(const st *s, const geo.P *p) { return s->pick(p, s->a[0]); }
KEEL
cat > "$d/fp.k" <<'KEEL'
module fp;
import geo as geo;
import gen as gen;
import keel.slice as slice;
import keel.buffer as buffer;
pub typedef u32 (*cb)(geo.P *p, const geo.P *q);
pub typedef struct own { i32 v; } own;
pub typedef struct {
    u32 (*f)(geo.P *p);
    i32 (*g)(geo.P by_value, slice.slice i32 v, buffer.buffer i32 *b);
    i32 (*h)(i32 (*inner)(geo.P *p), geo.axis a);
    size_t (*k)(slice.slice own v, own *o);
    i32 last;
} S;
priv u32 one(geo.P *p) { return (u32)p->x; }
priv i32 one_i(geo.P *p) { return p->x; }
priv u32 both(geo.P *p, const geo.P *q) { return (u32)(p->x + q->x); }
priv i32 sum(geo.P p, slice.slice i32 v, buffer.buffer i32 *b) { return p.x + v[0] + b[1]; }
priv i32 through(i32 (*inner)(geo.P *p), geo.axis a) { geo.P p = { 9 }; return inner(&p) + (a == geo.axis.Y ? 1 : 0); }
priv size_t many(slice.slice own v, own *o) { return slice.length(v) + (size_t)o->v; }
priv i32 pick(const geo.P *p, i32 other) { return p->x * other; }
priv i32 add(slice.slice i32 v, i32 k) { return v[0] + v[1] + k; }
pub int main(void) {
    i32 raw[2] = { 4, 5 };
    own o[2] = { { 1 }, { 2 } };
    geo.P p = { 3 };
    S s = { one, sum, through, many, 0 };
    cb c = both;
    slice.slice i32 v = { 2, raw };
    slice.slice own w = { 2, o };
    buffer.buffer i32 b = { 2, 2, raw };
    gen.st i32 g = { raw, pick, add };
    if (s.f(&p) != 3 || c(&p, &p) != 6) return 1;
    if (s.g(p, v, &b) != 12) return 2;
    if (s.h(one_i, geo.axis.Y) != 10) return 3;
    if (s.k(w, &o[1]) != 4) return 4;
    if (gen.call(g, &p) != 12) return 5;
    if (gen.total(g, 2) != 10) return 6;
    return 0;
}
KEEL
for std in c11 c2x; do
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/g-$std" -std=$std -Wall -Wextra -Werror "$d/fp.k" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: cgen or cc"; }
    "$d/run-$std" || fail "$std: wrong result ($?)"
done
echo ok
