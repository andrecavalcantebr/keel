#!/bin/sh
# FILE: same_module_container.sh
# DESC: A type and a container of it by value in one module (finding H; backend §4.3.2, rule 2)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# The .type.h of the instance held the #include of the module's .type.h, which includes it back: the C did
# not know the type. By pointer the instance only declares the aggregate ahead. Expected by hand: the
# declaration with the aggregate's own word and tag, no #include of the module in the instance's .type.h,
# and a program that runs under both profiles. A `typedef` of a scalar has no declaration ahead: the instance
# repeats it, down the chain of the module's own names, and it is the same type.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/st.k" <<'KEEL'
module st;
import keel.buffer as buffer;
import keel.slice as slice;
pub typedef struct { i32 a; } P, *PP;
pub typedef union { i32 a; f32 f; } U;
pub typedef struct Val Val;
struct Val { i32 tag; slice.slice Val items; };
pub typedef struct { buffer.buffer P toks; slice.slice const P view; slice.slice U us; } Tree;
pub i32 sum(slice.slice Val v) {
    i32 t = 0;
    foreach (Val *p, size_t i : v) t += p->tag + (i32)i;
    return t;
}
pub i32 first(Tree *t) {
    buffer.buffer P b = t->toks;
    return buffer.get(b, 0).a;
}
KEEL
cat > "$d/far.k" <<'KEEL'
module far;
import st as st;
import keel.slice as slice;
pub int main(void) {
    st.P p[2] = { { 3 }, { 4 } };
    slice.slice const st.P v = { 2, p };
    st.Tree t = { .toks = { 2, 2, p } };
    st.Val leaf[2] = { { .tag = 5 }, { .tag = 6 } };
    slice.slice st.Val vs = { 2, leaf };
    return slice.get(v, 1).a == 4 && st.first(&t) == 3 && st.sum(vs) == 12 ? 0 : 1;
}
KEEL
cat > "$d/ids.k" <<'KEEL'
module ids;
import keel.slice as slice;
pub typedef u32 Id;
pub typedef Id Key;
pub typedef const char *Str;
pub typedef struct { slice.slice Id items; slice.slice Key keys; slice.slice const Str names; } T;
pub int main(void) {
    Id a[2] = { 3, 4 };
    Str s[1] = { "x" };
    T t = { .items = { 2, a }, .keys = { 1, a }, .names = { 1, s } };
    return t.items[1] + t.keys[0] == 7 && t.names[0][0] == 'x' ? 0 : 1;
}
KEEL
for std in c11 c2x; do
    g="$d/gen-$std"
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g" -std=$std -Wall -Wextra -Werror -c "$d/st.k" -o "$d/st-$std.o" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: st"; }
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g" -std=$std -Wall -Wextra -Werror "$d/far.k" "$d/st-$std.o" -o "$d/run-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: far"; }
    "$d/run-$std" || fail "$std: wrong result"
    grep -qx 'typedef struct st_P st_P;' "$g/keel/keel_buffer_st_P.type.h" || fail "$std: st_P is not declared ahead"
    grep -qx 'typedef struct st_P st_P;' "$g/keel/keel_slice_const_st_P.type.h" || fail "$std: st_P is not declared ahead behind const"
    grep -qx 'typedef union st_U st_U;' "$g/keel/keel_slice_st_U.type.h" || fail "$std: st_U is not declared ahead as a union"
    grep -qx 'typedef struct st_Val st_Val;' "$g/keel/keel_slice_st_Val.type.h" || fail "$std: st_Val is not declared ahead"
    grep -l '#include "st.type.h"' "$g"/keel/keel_buffer_*.type.h "$g"/keel/keel_slice_*.type.h && fail "$std: an instance includes the module back"
    grep -q '#include "st.type.h"' "$g/keel/keel_buffer_st_P.h" || fail "$std: the .h does not complete st_P"
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$g" -std=$std -Wall -Wextra -Werror "$d/ids.k" -o "$d/ids-$std" > "$d/out" 2>&1 ||
        { cat "$d/out"; fail "$std: ids"; }
    "$d/ids-$std" || fail "$std: ids: wrong result"
    grep -qx 'typedef u32 ids_Id;' "$g/keel/keel_slice_ids_Id.type.h" || fail "$std: ids_Id is not repeated"
    grep -qx 'typedef u32 ids_Key;' "$g/keel/keel_slice_ids_Key.type.h" || fail "$std: ids_Key is not repeated"
    grep -l '#include "ids.type.h"' "$g"/keel/keel_slice_*.type.h && fail "$std: an instance includes ids back"
done
echo ok
