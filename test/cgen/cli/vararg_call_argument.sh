#!/bin/sh
# FILE: vararg_call_argument.sh
# DESC: A C-style variadic routine (`params ::= ... [ ',' '...' ]`, spec grammar) took
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Nov, 2026
# LICENSE: GPL v3
# A C-style variadic routine (`params ::= ... [ ',' '...' ]`, spec grammar) took
# the trailing `...` as a real parameter (achados, keel_libs/str, 2026-11-30:
# `fmt_vararg`): `isl_params_of` counted it in the arity, so a call argument
# past the fixed parameters matched a fake, non-pointer `Param`, and rule 5
# (spec §4.4, item 5) "adapted" a pointer-typed identifier into `*name` — the
# emitted call dereferenced a `const char *` argument instead of passing it.
# Expected by hand: the argument is forwarded as written, `text`, never `*text`,
# and the built program runs without touching through the bad pointer.
set -u
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
fail() { echo "FAIL: vararg_call_argument — $1"; exit 1; }

cat > "$d/fmtmod.k" <<'KEEL'
module fmtmod;
import_c <stdarg.h>;
import_c <stdio.h>;
pub inline bool write_str(char *dst, size_t cap, const char *format, ...) {
    va_list args;
    va_start(args, format);
    int n = vsnprintf(dst, cap, format, args);
    va_end(args);
    return n >= 0 && (size_t)n < cap;
}
KEEL
cat > "$d/use.k" <<'KEEL'
module use;
import fmtmod;
import_c <string.h>;
import_c <assert.h>;
pub void render(char *dst, size_t cap, const char *text) {
    assert(fmtmod.write_str(dst, cap, "%s", text));
}
pub int main(void) {
    char buf[8] = {0};
    render(buf, sizeof buf, "ok");
    return strcmp(buf, "ok") == 0 ? 0 : 1;
}
KEEL

for std in c11 c2x; do
    gen="$d/gen-$std"
    "$cgen" --base-dir "$base" -I "$d" --dest-dir "$gen" -std="$std" \
        -Wall -Wextra -Werror "$d/use.k" -o "$d/run-$std" \
        || fail "$std: cgen/cc failed"
    grep -Fq 'fmtmod_write_str(dst, cap, "%s", text)' "$gen/use.c" \
        || fail "$std: the call does not forward \`text\` as written (the regression was emitting \`*text\`)"
    "$d/run-$std" || fail "$std: the built program did not return 0"
done
echo ok
