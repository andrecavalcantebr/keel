#!/bin/sh
# FILE: traverse_path.sh
# DESC: `foreach` and `walk` over a container that is not a variable (finding K; spec §4.7)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Expected by hand: each result below. The container is a field by any path, an element, a view, a
# call, or an object of a type that is no modifier; it is evaluated once.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/nt.k" <<'KEEL'
module nt;
pub typedef struct { i32 *p; size_t n; } bag;
pub inline size_t length(const bag *b) { return b->n; }
pub inline i32 get(const bag *b, size_t i) { return b->p[i]; }
pub inline i32 *ptr(bag *b, size_t i) { return b->p + i; }
pub inline size_t first(const bag *b) { (void)b; return 0; }
pub inline size_t limit(const bag *b) { return b->n; }
pub typedef struct { size_t i; } cur;
pub inline cur begin(const bag *b) { (void)b; cur c = { 0 }; return c; }
pub inline bool has_next(const bag *b, const cur *c) { return c->i < b->n; }
pub inline i32 *next(const bag *b, cur *c) { return b->p + c->i++; }
pub inline i32 own(bag *b) { i32 t = 0; foreach (i32 e, size_t i : b) { t += e * (i32)i; } walk (i32 *e, cur c : b) t += *e; return t; }
KEEL
cat > "$d/tp.k" <<'KEEL'
module tp;
import keel.slice as slice;
import keel.buffer as buffer;
import keel.range types;
import keel.array;
import nt;
pub typedef buffer.buffer i32 ints;
pub typedef struct { slice.slice i32 v; buffer.buffer i32 b; buffer.buffer i32 *pb; range r; nt.bag g; ints named; } h;
pub typedef struct { h in; h *p; array slice.slice i32 sub[2]; } hh;

priv i32 calls = 0;
priv slice.slice i32 part(h *x) { calls++; return x->v[1..]; }
priv range span(void) { calls++; return 4..6; }
priv buffer.buffer i32 *held(h *x) { calls++; return x->pb; }

priv i32 fields(const hh *x) {
    i32 t = 0;
    foreach (i32 e, size_t i : x->in.v) { t += e * (i32)i; }              /* 2 + 6 */
    foreach (i32 e, size_t i : x->p->b) t += e + (i32)i;                  /* 6 + 3 */
    foreach (const i32 *e, size_t i : x->p->pb)
    {
        t += *e * (i32)i;                                                 /* 8 */
    }
    foreach (size_t i : x->in.g) { t += (i32)i; }                         /* 3 */
    foreach (auto i : x->in.r) t += (i32)i;                               /* 4 + 5 */
    walk (i32 *p, slice.cursor c : x->in.v) { t += *p; }                  /* 6 */
    walk (i32 *p, buffer.cursor c : x->p->pb)
    {
        t += *p;                                                          /* 6 */
    }
    return t;                                                             /* 49 */
}

priv i32 views(h *x, hh *y) {
    i32 t = 0;
    array i32 a[4] = { 1, 1, 1, 9 };
    foreach (i32 e, size_t i : x->v[1..]) { t += e * (i32)i; }            /* 3 */
    foreach (i32 *e, size_t i : x->b[..<2]) { t += *e; }                  /* 3 */
    foreach (i32 e, size_t i : a[2..]) t += e + (i32)i;                   /* 1 + 9 + 1 */
    walk (i32 *p, slice.cursor c : y->sub[1]) t += *p;                    /* 3 */
    foreach (i32 e, size_t i : part(x)) { t += e * (i32)i; }              /* 3 */
    foreach (i32 e, size_t i : held(x)) { t += e * (i32)i; }              /* 2 + 6 */
    walk (i32 *p, slice.cursor c : part(x)) { t += *p; }                  /* 5 */
    foreach (size_t i : span()) { t += (i32)i; }                          /* 4 + 5 */
    return t;                                                             /* 45 */
}

typedef struct { const slice.slice i32 k; const buffer.buffer i32 *b; } fixed;
priv slice.slice i32 file_s;
/* a header over several lines, a body that starts on its last one, and `const` containers */
priv i32 written_apart(const fixed *x) {
    i32 t = 0;
    foreach (i32 e,
             size_t i
             : x->k[0..2]
            ) { foreach (i32 q, size_t j : x->k[i..]) {
            if (q == 3) break;
            t += e * q;                                                   /* 1 + 2, 4 */
        }
    }
    foreach (i32 e, size_t i : /* the file's */ file_s /* here */) { t += 100 * e; }
    foreach (const i32 *e, size_t i : *x->b) t += 1000 * *e;              /* 6000 */
    foreach (size_t i : 0..slice.length(x->k[1..])) t += (i32)i;          /* 1 */
    return t;                                                             /* 6608 */
}

priv i32 other_types(h *x) {
    i32 t = 0;
    nt.bag b = x->g;
    foreach (i32 e, size_t i : x->g) { t += e * (i32)i; }                 /* 8 */
    foreach (i32 *e, size_t i : b) { t += *e * (i32)i; }                  /* 8 */
    foreach (size_t i : &b) { t += (i32)i; }                              /* 3 */
    walk (i32 *e, nt.cur c : x->g) { t += *e; }                           /* 6 */
    foreach (i32 *e, size_t i : x->named) { t += *e + (i32)i; }           /* 6 + 3 */
    return t + nt.own(&b);                                                /* 34 + 14 */
}

pub int main(void) {
    i32 raw[3] = { 1, 2, 3 };
    buffer.buffer i32 far = { 3, 3, raw };
    h one = { { 3, raw }, { 3, 3, raw }, &far, { 4, 6 }, { raw, 3 }, { 3, 3, raw } };
    hh two = { one, &one, { { 1, raw }, { 2, raw } } };
    i32 r = fields(&two);
    if (r != 49) return 1;
    r = views(&one, &two);
    if (r != 45) return 2;
    if (calls != 4) return 3;
    r = other_types(&one);
    if (r != 48) return 4;
    fixed f = { { 3, raw }, &far };
    file_s = one.v;
    if (written_apart(&f) != 6608) return 5;
    return 0;
}
KEEL
for std in c11 c2x; do
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/g-$std" -std=$std -Wall -Wextra -Werror "$d/tp.k" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: cgen or cc"; }
    "$d/run-$std" || fail "$std: wrong result ($?)"
done
echo ok
