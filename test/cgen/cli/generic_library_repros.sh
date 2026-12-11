#!/bin/sh
# FILE: generic_library_repros.sh
# DESC: Keel_libs regressions: a selected scalar, a typedef argument, and shaped declarations
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Nov, 2026
# LICENSE: GPL v3
# keel_libs regressions: a selected scalar, a typedef argument, and shaped declarations.
set -eu
cd "$(dirname "$0")/../../.." || exit 2
bin=${CGEN_BIN:-$PWD/tools/cgen/cgen}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/sorter.k" <<'KEEL'
module sorter type T;
import keel.slice as slice;
pub modifier sort { u8 reserved; }
pub inline void swap(type T, slice.slice T values) {
    T *p = slice.ptr(values);
    T saved = p[0];
    p[0] = p[1];
    p[1] = saved;
}
KEEL
cat > "$tmp/view.k" <<'KEEL'
module view;
import keel.slice as slice;
import keel.buffer as buffer;
import keel.outcome as outcome types;
pub typedef slice.slice const char view;
pub typedef buffer.buffer char textbuf;
pub inline outcome slice.slice const char read(const char *p, size_t n) {
    outcome slice.slice const char r = {0};
    return outcome.win(r, (view){n, p});
}
pub inline outcome buffer.buffer char create(char *p, size_t n) {
    outcome buffer.buffer char r = {0};
    return outcome.win(r, (textbuf){n, 0, p});
}
pub inline outcome view read_alias(const char *p, size_t n) {
    return read(p, n);
}
KEEL
cat > "$tmp/generic.k" <<'KEEL'
module generic type T;
pub modifier box { T *ptr; }
priv extent struct rows [len, cap] {
    array T *values;
    size_t len, cap;
};
pub inline box make(T *p) { return (box){p}; }
pub inline bool ok(box b) {
    struct rows r = {b.ptr, 1, 1};
    return &r.values[0] == b.ptr;
}
KEEL
cat > "$tmp/borrowed.k" <<'KEEL'
module borrowed type T;
pub modifier borrowed { const T *ptr; }
pub inline borrowed make(const T *ptr) { return (borrowed){ptr}; }
pub inline T read(borrowed r) { return *r.ptr; }
KEEL
cat > "$tmp/shaped.k" <<'KEEL'
module shaped dim C;
pub modifier measure { f64 sum; }
pub inline measure from(array const f64 values[size_t n]) {
    measure result = {0};
    for (size_t i = 0; i < n; i++) result.sum += values[i];
    return result;
}
pub inline f64 total(measure m) { return m.sum; }
pub inline measure from_rows(array const f64 values[size_t n][C]) {
    measure result = {0};
    for (size_t i = 0; i < n; i++)
        for (size_t j = 0; j < C; j++) result.sum += values[i][j];
    return result;
}
KEEL
cat > "$tmp/use.k" <<'KEEL'
module use;
import sorter;
import view types;
import generic types;
import borrowed types;
import shaped types;
import keel.slice as slice;
import keel.outcome as outcome types;
pub int main(void) {
    i32 a[2] = {2, 1};
    slice.slice i32 v = {2, a};
    sorter.swap(i32, v);
    view text = {0};
    box view b = generic.make(&text);
    array f64 values[2] = {1, 2};
    measure(3) result = shaped.from(values);
    array f64 rows[2][3] = {{1, 2, 3}, {4, 5, 6}};
    measure(3) matrix = shaped.from_rows(rows);
    outcome view read = view.read("abc", 3);
    view nested = outcome.value(view.read("abc", 3));
    view alias = outcome.value(view.read_alias("abc", 3));
    borrowed view ref_view = borrowed.make(&alias);
    view copied = borrowed.read(ref_view);
    char storage[8] = {0};
    outcome textbuf made = view.create(storage, 8);
    return a[0] == 1 && generic.ok(b) && shaped.total(result) == 3 &&
           shaped.total(matrix) == 21 && outcome.ok(read) && outcome.ok(made) &&
           nested.len == 3 && copied.len == 3 ? 0 : 1;
}
KEEL
for std in c11 c2x; do
    "$bin" --base-dir "$PWD/base" -I "$tmp" --dest-dir "$tmp/gen-$std" -std="$std" \
        -Wall -Wextra -Werror "$tmp/use.k" -o "$tmp/run-$std"
    grep -Fq "generic_box_keel_slice_const_char_rows_values_ptr(&r, 0)" \
        "$tmp/gen-$std/generic_box_keel_slice_const_char.h"
    grep -Fq 'const f64 values[][3], size_t keel__n' "$tmp/gen-$std/shaped_measure_3.h"
    "$tmp/run-$std"
done
echo ok
