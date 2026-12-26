#!/bin/sh
# FILE: walk_module_cursor.sh
# DESC: The cursor binder against the `begin` of a module that specializes the verbs (finding M)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Only the `begin` of the instance was read. Expected by hand: `cursor-type-mismatch` at the binder's type, and
# no diagnostic for the module's own cursor or for another name of the instance's.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

gen() {
    cat > "$d/$1.k" <<KEEL
module $1;
import keel.slice as slice;
pub typedef $2 cur;
pub typedef slice.slice i32 list;
pub inline cur begin(list s) { (void)s; return (cur){0}; }
pub inline bool has_next(list s, cur *c) { return c->i < s.len; }
pub inline i32 *next(list s, cur *c) { return &s.ptr[c->i++]; }
pub i32 f(list l) { i32 t = 0; walk (i32 *p, $3 c : l) { t += *p; } return t; }
KEEL
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/g" -Wall -Wextra -Werror -c "$d/$1.k" -o "$d/$1.o" > "$d/out" 2>&1
}
gen wrong 'struct { size_t i; }' slice.cursor && fail "the instance's cursor was accepted"
grep -q 'wrong.k:8:46: error: the cursor binder is `slice.cursor`, and `begin` produces `cur` \[cursor-type-mismatch\]' "$d/out" ||
    { cat "$d/out"; fail "wrong diagnostic"; }
gen own 'struct { size_t i; }' cur || { cat "$d/out"; fail "the module's cursor was refused"; }
gen same slice.cursor cur || { cat "$d/out"; fail "an alias of the instance's cursor was refused"; }
gen same2 slice.cursor slice.cursor || { cat "$d/out"; fail "the type the alias names was refused"; }
echo ok
