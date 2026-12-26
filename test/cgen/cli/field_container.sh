#!/bin/sh
# FILE: field_container.sh
# DESC: `x[i]` and `x[a..b]` over a container held in a field (finding K; spec §4.5)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Expected by hand: each result below. The container is a path of `.` and `->`, by value or by pointer.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/fc.k" <<'KEEL'
module fc;
import keel.slice as slice;
import keel.buffer as buffer;
pub typedef struct { i32 a; } P;
pub typedef struct { slice.slice i32 v; buffer.buffer P b; buffer.buffer i32 *pb; } h;
pub typedef struct { h in; h *p; } hh;
priv i32 tail(h *x) { slice.slice i32 s = x->v[1..]; return (i32)slice.length(s) * 10 + s[0]; }
priv i32 middle(h *x) { slice.slice P s = x->b[0..=1]; return (i32)slice.length(s) * 10 + s[1].a; }
pub int main(void) {
    i32 raw[3] = { 1, 2, 0 };
    P ps[2] = { { 7 }, { 8 } };
    buffer.buffer i32 far = { 3, 3, raw };
    h one = { { 3, raw }, { 2, 2, ps }, &far };
    hh two = { one, &one };
    if (one.v[1] != 2 || two.in.v[0] != 1 || two.p->b[1].a != 8 || two.p->pb[1] != 2) return 1;
    two.in.v[2] = 5;
    if (raw[2] != 5) return 2;
    if (two.in.v[two.p->v[0]] != 2) return 3;
    if (tail(&one) != 22 || middle(&one) != 28) return 4;
    return 0;
}
KEEL
for std in c11 c2x; do
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/g-$std" -std=$std -Wall -Wextra -Werror "$d/fc.k" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: cgen or cc"; }
    "$d/run-$std" || fail "$std: wrong result ($?)"
done
echo ok
