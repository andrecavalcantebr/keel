#!/bin/sh
# FILE: sibling_modifier_field.sh
# DESC: A generic module may declare several modifiers (spec §4.3)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# A generic module may declare several modifiers (spec §4.3). A field of one that
# holds another of the SAME module (`box { index origin; ... }`) was emitted as the
# enclosing instance itself (`two_box_2 origin;`, an incomplete type), and its
# `.type.h` did not include the sibling's (achados, keel_libs/tensor,
# 2026-12-10, `grid_two_modifiers`). Expected by hand:
#   - the field's type is the sibling instance, same dimensions: `two_index_2`;
#   - by value, `two_box_2.type.h` includes `two_index_2.type.h`;
#   - by pointer, it only forward-declares `typedef struct two_index_2 two_index_2;`;
#   - the program built from them runs and returns 0 under both profiles.
set -u
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
fail() { echo "FAIL: sibling_modifier_field — $1"; exit 1; }

cat > "$d/two.k" <<'KEEL'
module two dim N;
pub modifier index { size_t axis[N]; }
pub modifier box { index origin; size_t extent[N]; }
pub modifier link { index *at; size_t rank[N]; }
pub inline void set_axis(index *x, size_t i, size_t v) { x->axis[i] = v; }
pub inline void set_origin(box *b, size_t i, size_t v) { b->origin.axis[i] = v; }
pub inline size_t origin_axis(box *b, size_t i) { return b->origin.axis[i]; }
pub inline size_t rank_of(link *l, size_t i) { return l->rank[i]; }
KEEL
cat > "$d/use_two.k" <<'KEEL'
module use_two;
import two as grid types;
pub int main(void) {
    index(2) at = {0};
    box(2) region = {0};
    link(2) l = {0};
    grid.set_axis(at, 1, 7);
    grid.set_origin(region, 0, 5);
    return grid.origin_axis(region, 0) == 5 && grid.rank_of(l, 1) == 0 ? 0 : 1;
}
KEEL

for std in c11 c2x; do
    gen="$d/gen-$std"
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$gen" -std="$std" \
        -Wall -Wextra -Werror "$d/use_two.k" -o "$d/run-$std" > "$d/out" 2>&1 \
        || { grep -v 'info:' "$d/out"; fail "$std: cgen/cc failed"; }
    grep -Fq 'two_index_2 origin;' "$gen/two_box_2.type.h" || fail "$std: box.origin is not a two_index_2"
    grep -Fq '#include "two_index_2.type.h"' "$gen/two_box_2.type.h" || fail "$std: box does not include the sibling by value"
    grep -Fq 'typedef struct two_index_2 two_index_2;' "$gen/two_link_2.type.h" || fail "$std: link does not forward-declare the sibling"
    grep -Fq '#include "two_index_2.type.h"' "$gen/two_link_2.type.h" && fail "$std: link includes a sibling it holds by pointer"
    "$d/run-$std" || fail "$std: the built program did not return 0"
done
echo ok
