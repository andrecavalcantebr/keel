#!/bin/sh
# FILE: index_postfix.sh
# DESC: `v[i]` before a postfix operator designates the element (spec §4.5, rule 1)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# `v[i].a` came out as `*ptr(v, i).a`, which C refuses, and `v[i][j]` as `*ptr(v, i)[j]`, which is the element
# `v[i + j][0]`: a wrong value with no warning. Expected by hand: each result below.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/px.k" <<'KEEL'
module px;
import keel.slice as slice;
import keel.buffer as buffer;
pub typedef struct { i32 a; } P;
pub typedef const char *cstr;
pub typedef i32 (*fn)(i32);
priv i32 twice(i32 x) { return 2 * x; }
priv char second(slice.slice cstr names, size_t i) { return names[i][1]; }
pub int main(void) {
    cstr n[3] = { "ab", "cd", "ef" };
    slice.slice cstr names = { 3, n };
    if (second(names, 0) != 'b') return 1;
    i32 raw[2] = { 5, 6 };
    slice.slice i32 v = { 2, raw };
    v[1]++;
    v[0]--;
    if (raw[0] != 4 || raw[1] != 7 || -v[0] + 1 != -3) return 2;
    fn f[1] = { twice };
    slice.slice fn fs = { 1, f };
    if (fs[0](4) != 8) return 3;
    P p[2] = { { 1 }, { 2 } };
    buffer.buffer P b = { 2, 2, p };
    b[1].a = 7;
    return b[0].a + b[1].a == 8 && p[1].a == 7 ? 0 : 4;
}
KEEL
for std in c11 c2x; do
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/g-$std" -std=$std -Wall -Wextra -Werror "$d/px.k" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: cgen or cc"; }
    "$d/run-$std" || fail "$std: wrong result ($?)"
done
echo ok
