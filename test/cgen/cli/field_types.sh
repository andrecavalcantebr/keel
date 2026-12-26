#!/bin/sh
# FILE: field_types.sh
# DESC: The types of the fields of a struct: qualified, by pointer, and a typedef marked byref
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# `lib.P *p` left the C without `lib_P` (backend §4.3.2, rule 2: the .type.h declares it ahead), `const lib.P f`
# came out untranslated, and `typedef X name byref;` kept the word `byref`. Expected by hand: the declarations
# below, once each, the .type.h of what C cannot declare ahead, and a program that runs under both profiles.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/lib.k" <<'KEEL'
module lib;
pub typedef struct { i32 a; } P;
pub typedef u32 Id;
pub tags Kind [A, B];
KEEL
cat > "$d/ft.k" <<'KEEL'
module ft;
import lib as lib;
import keel.buffer as buffer;
import keel.slice as slice;
pub typedef const lib.P fixed;
pub typedef buffer.buffer i32 stack byref;
pub typedef struct {
    lib.P *p, *q;
    const lib.P *r;
    buffer.buffer i32 *b;
} ptrs;
pub typedef struct { const lib.P one; const slice.slice i32 v; } vals;
pub int main(void) {
    lib.P x = { 3 };
    i32 raw[2] = { 4, 5 };
    buffer.buffer i32 b = { 2, 2, raw };
    ptrs p = { &x, &x, &x, &b };
    vals v = { { 6 }, { 2, raw } };
    fixed f = { 7 };
    return p.p->a + p.q->a + p.r->a + p.b[1] == 14 && v.one.a + v.v[0] + f.a == 17 ? 0 : 1;
}
KEEL
cat > "$d/fs.k" <<'KEEL'
module fs;
import lib as lib;
pub typedef struct { lib.Id *i; lib.Kind *k; } scalars;
KEEL
for std in c11 c2x; do
    g="$d/gen-$std"
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g" -std=$std -Wall -Wextra -Werror "$d/ft.k" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: ft"; }
    "$d/run-$std" || fail "$std: wrong result"
    [ "$(grep -cx 'typedef struct lib_P lib_P;' "$g/ft.type.h")" = 1 ] || fail "$std: lib_P is not declared ahead once"
    [ "$(grep -cx 'typedef struct keel_buffer_i32 keel_buffer_i32;' "$g/ft.type.h")" -le 1 ] || fail "$std: keel_buffer_i32 twice"
    grep -q byref "$g/ft.type.h" && fail "$std: the word byref reached the C"
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g" -std=$std -Wall -Wextra -Werror -c "$d/fs.k" -o "$d/fs.o" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: fs"; }
    grep -qx '#include "lib.type.h"' "$g/fs.type.h" || fail "$std: a scalar by pointer needs its .type.h"
done
echo ok
