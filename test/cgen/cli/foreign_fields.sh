#!/bin/sh
# FILE: foreign_fields.sh
# DESC: Fields and inline bodies that name another module's type (backend §4.3.2, rules 2 and 3)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# The .type.h of an instance cited the type of a field of its modifier without including or declaring it, and
# an instance named only by such a field was not generated. A `pub inline` body that reads through a pointer
# to another module's aggregate needs its .type.h too. Expected by hand: by value the #include, by pointer the
# declaration ahead, and a program that gives 42 under both profiles.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/geo.k" <<'KEEL'
module geo;
pub typedef struct { i32 x; } P;
pub typedef u32 Id;
pub tags kind [A, B];
KEEL
# one field a line: each modifier has only that one, so a header another field brings does not hide a fault
i=0; uses=""; fields=""
while IFS= read -r f; do
    i=$((i + 1))
    cat > "$d/f$i.k" <<KEEL
module f$i type T;
import keel.arena as arena;
import keel.range as range;
import keel.slice as slice;
import keel.buffer as buffer;
import keel.outcome as outcome;
import geo as geo;
pub modifier st byref { T *a; $f }
pub inline size_t len(const st *s) { return s->a ? 1 : 0; }
KEEL
    uses="$uses
import f$i as f$i;"
    fields="$fields f$i.st i32 m$i;"
done <<'FIELDS'
arena.arena *o;
arena.arena o;
range.range r;
range.range *r;
slice.slice T v;
slice.slice T *v;
slice.slice u8 v;
buffer.buffer u8 *v;
buffer.buffer geo.P *v;
outcome.outcome T r;
geo.P p;
geo.P *p, *q;
const geo.P *p;
geo.P v[4];
geo.Id i;
geo.Id *i;
geo.kind k;
geo.kind *k;
array T v[4], w[2, 3];
array geo.P v[4];
array slice.slice T v[4];
FIELDS
printf 'module all;%s\npub typedef struct {%s } S;\npub size_t f(const S *s) { return f1.len(s->m1); }\n' "$uses" "$fields" > "$d/all.k"

cat > "$d/own.k" <<'KEEL'
module own type T;
import geo as geo;
pub modifier hold byref { T *a; geo.P *g; }
pub inline i32 far(const hold *r) { return r->g->x + (i32)*r->a; }
KEEL
cat > "$d/inl.k" <<'KEEL'
module inl;
import geo as geo;
pub typedef struct { geo.P *g; } S;
pub inline i32 field(const S *s) { return s->g->x; }
pub inline i32 param(const geo.P *p) { return p->x; }
pub inline i32 local(const void *v) { const geo.P *p = v; return p->x; }
KEEL
# the argument reaches its binder past the module's `dim` and `tags`
cat > "$d/dm.k" <<'KEEL'
module dm dim N type T;
pub modifier s byref { T v[N]; }
pub inline size_t len(const s *x) { return x ? N : 0; }
KEEL
cat > "$d/tm.k" <<'KEEL'
module tm tags K type T;
pub modifier s byref { T v; K k; }
pub inline size_t len(const s *x) { return x ? 1 : 0; }
KEEL
cat > "$d/args.k" <<'KEEL'
module args;
import geo as geo;
import dm as dm;
import tm as tm;
pub typedef struct { dm.s(4) geo.P a; tm.s geo.kind geo.P b; } S;
pub size_t f(const S *s) { return dm.len(s->a) + tm.len(s->b); }
KEEL
cat > "$d/run.k" <<'KEEL'
module run;
import geo as geo;
import own as own;
import inl as inl;
pub int main(void) {
    geo.P p = { 10 };
    i32 two = 2;
    own.hold i32 r = { &two, &p };
    inl.S s = { &p };
    return own.far(r) + inl.field(&s) + inl.param(&p) + inl.local(&p) == 42 ? 0 : 1;
}
KEEL
for std in c11 c2x; do
    g="$d/gen-$std"
    i=0
    while [ $i -lt 21 ]; do   # each one alone: `uN` reaches only `fN`
        i=$((i + 1))
        printf 'module u%s;\nimport f%s as f;\npub typedef struct { f.st i32 v; } S;\npub size_t n(const S *s) { return f.len(s->v); }\n' $i $i > "$d/u$i.k"
        "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g-$i" -std=$std -Wall -Wextra -Werror -c "$d/u$i.k" -o "$d/u.o" > "$d/out" 2>&1 ||
            { cat "$d/out"; fail "$std: $(grep '^pub modifier' "$d/f$i.k")"; }
    done
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g" -std=$std -Wall -Wextra -Werror -c "$d/all.k" -o "$d/all.o" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: all of them together"; }
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g" -std=$std -Wall -Wextra -Werror -c "$d/args.k" -o "$d/args.o" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: an argument after dim or tags"; }
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g" -std=$std -Wall -Wextra -Werror "$d/run.k" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: run"; }
    "$d/run-$std" || fail "$std: wrong result"
    grep -qx 'typedef struct keel_arena keel_arena;' "$g/f1_st_i32.type.h" || fail "$std: a pointer to an arena is not declared ahead"
    grep -qx '#include "keel/keel_arena.type.h"' "$g/f2_st_i32.type.h" || fail "$std: an arena by value is not included"
    grep -qx 'typedef struct geo_P geo_P;' "$g/f12_st_i32.type.h" || fail "$std: a pointer to geo_P is not declared ahead"
    grep -qx 'typedef u32 geo_Id;' "$g/f16_st_i32.type.h" || fail "$std: a pointer to geo_Id does not repeat it"
done
echo ok
