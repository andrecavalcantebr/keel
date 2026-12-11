#!/bin/sh
# FILE: get_set_element_copy.sh
# DESC: `element-copy-in-get-set` (spec §5.3) is about the value a `get` returns or a
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# `element-copy-in-get-set` (spec §5.3) is about the value a `get` returns or a
# `set` stores, when that value is an instance of a modifier. The check read the
# FIRST type argument of the receiver as that element, which is right for
# `buffer T` and `slice T` and wrong for `map K V` (achados, keel_libs/coll,
# 2026-12-10, `map_get_strview`): with `K` a modifier (`strview`) and `V = i32`
# the call was refused, naming the key, although the verb returns `outcome V`.
# Expected by hand:
#   - `get(kv *m, K key)` returning `V = i32`, with `K` a modifier: accepted;
#   - `set(kv *m, K key, V v)` with `V = i32`, `K` a modifier: accepted;
#   - `V` itself a modifier (`get` returns it, `set` stores it): still refused,
#     naming `V` and not `K`.
set -u
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
fail() { echo "FAIL: get_set_element_copy — $1"; exit 1; }

cat > "$d/kv.k" <<'KEEL'
module kv type K, V;
pub modifier kv byref { K key; V value; }
pub inline V get(kv *m, K key) { (void)key; return m->value; }
pub inline void set(kv *m, K key, V value) { m->key = key; m->value = value; }
KEEL
cat > "$d/ok.k" <<'KEEL'
module ok;
import keel.slice as slice types;
import kv as kv;
typedef slice const char text;
pub int main(void) {
    kv.kv text i32 e = {0};
    text key = {0};
    kv.set(e, key, 7);
    return kv.get(e, key) == 7 ? 0 : 1;
}
KEEL
cat > "$d/bad.k" <<'KEEL'
module bad;
import keel.slice as slice types;
import kv as kv;
typedef slice const char text;
pub int main(void) {
    kv.kv i32 text e = {0};
    text value = {0};
    kv.set(e, 1, value);
    text got = kv.get(e, 1);
    return got.len == 0 ? 0 : 1;
}
KEEL

for std in c11 c2x; do
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/gen-$std" -std="$std" \
        -Wall -Wextra -Werror "$d/ok.k" -o "$d/run-$std" > "$d/ok.out" 2>&1 \
        || { cat "$d/ok.out"; fail "$std: a modifier key with a plain value was refused"; }
    "$d/run-$std" || fail "$std: the built program did not return 0"
done
"$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/gen-bad" --stop-after=gen "$d/bad.k" > "$d/bad.out" 2>&1
[ "$(grep -c 'element-copy-in-get-set' "$d/bad.out")" = 2 ] \
    || { cat "$d/bad.out"; fail "a modifier VALUE must still be refused by both get and set"; }
grep -q 'bad.k:8.*element-copy-in-get-set' "$d/bad.out" || fail "set is not refused at its line"
grep -q 'bad.k:9.*element-copy-in-get-set' "$d/bad.out" || fail "get is not refused at its line"
echo ok
