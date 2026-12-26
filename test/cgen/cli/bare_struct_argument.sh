#!/bin/sh
# FILE: bare_struct_argument.sh
# DESC: The bare name of a `struct` with no `typedef`, as the argument of a modifier (finding R)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Expected by hand: the result below, and the instance holding `struct bs_Val *ptr` (backend §4.3.2,
# rule 9). C only knows the tag of such a type, and the instance has to write it.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/od.k" <<'KEEL'
module od;
pub struct Far { i32 v; };
KEEL
cat > "$d/bs.k" <<'KEEL'
module bs;
import keel.slice as slice;
import keel.buffer as buffer;
import od;
pub struct Ok { i32 v; struct Ok *next; };
pub struct Val { i32 v; slice.slice Val items; };
pub typedef struct { slice.slice Ok kids; struct od.Far *f; } T;
pub i32 f(struct Ok *x) { struct Ok y = *x; slice.slice Ok s = { 1, &y }; buffer.buffer const Ok b = { 1, 1, x }; return s[0].v + b[0].v; }
pub i32 g(struct od.Far x) { slice.slice od.Far s = { 1, &x }; return s[0].v; }
pub int main(void) {
    struct Ok o = { 2, 0 }; struct od.Far q = { 3 }; T t = { { 1, &o }, &q };
    struct Val leaf = { 4, { 0, 0 } }, root = { 1, { 1, &leaf } };
    i32 sum = 0;
    foreach (const struct Val *p, size_t i : root.items) sum += p->v;
    return f(&o) + g(q) + t.kids[0].v + sum == 13 ? 0 : 1;
}
KEEL
for std in c11 c2x; do
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/g-$std" -std=$std -Wall -Wextra -Werror "$d/bs.k" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: cgen or cc"; }
    "$d/run-$std" || fail "$std: wrong result ($?)"
    grep -q 'struct bs_Val \*ptr;' "$d/g-$std/keel/keel_slice_bs_Val.type.h" || fail "$std: the instance does not name the tag"
done
echo ok
