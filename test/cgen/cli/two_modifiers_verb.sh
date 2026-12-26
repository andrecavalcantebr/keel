#!/bin/sh
# FILE: two_modifiers_verb.sh
# DESC: A verb that takes two modifiers of its own module (finding L; spec §4.3)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# It was called and never written: no instance held it. Expected by hand: it is written once, in the instance of
# its first parameter (the one a call takes the instance from), whose .h holds the .type.h of the other.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/two.k" <<'KEEL'
module two type T;
pub modifier link byref { T *a; }
pub modifier idx byref { size_t i; T *b; }
pub modifier val { size_t n; }
pub inline T *point(link *l, const idx *x) { return l->a + x->i; }
pub inline val pick(idx *x, link *l) { return (val){ x->i + (l->a != NULL) }; }
pub inline idx at(link *l, val v) { idx r = { v.n, l->a }; return r; }
pub inline size_t count(val v) { return v.n; }
pub inline size_t both(link *l, idx *x) { val v = pick(x, l); idx y = at(l, v); return v.n + y.i; }
KEEL
cat > "$d/use.k" <<'KEEL'
module use;
import two as two types;
pub int main(void) {
    i32 v[3] = { 4, 5, 6 };
    link i32 l = { v };
    idx i32 x = { 2, v };
    val i32 n = two.pick(x, l);
    return *two.point(l, x) == 6 && two.count(n) == 3 && two.both(l, x) == 6 ? 0 : 1;
}
KEEL
for std in c11 c2x; do
    g="$d/gen-$std"
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g" -std=$std -Wall -Wextra -Werror "$d/use.k" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: cgen or cc"; }
    "$d/run-$std" || fail "$std: wrong result"
    [ "$(cat "$g"/two_*.h | grep -c '_point(.*{')" = 1 ] || fail "$std: point is not written once"
    grep -q 'two_link_i32_point(' "$g/two_link_i32.h" || fail "$std: point is not in the instance of its first parameter"
    grep -q 'two_idx_i32_pick(' "$g/two_idx_i32.h" || fail "$std: pick is not in the instance of its first parameter"
done
echo ok
