#!/bin/sh
# FILE: keel_word_as_name.sh
# DESC: A keel word as a file-scope name, followed by a declaration whose visibility word has the
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Nov, 2026
# LICENSE: GPL v3
# A keel word as a file-scope name, followed by a declaration whose visibility word has the same
# spelling (achados 2026-11-25, A1): `emit_decls_decl_edits` pushed the visibility edit for the keyword
# position, and the renaming loop pushed a second `EDIT_RENAME` at that same offset (the parser
# leaves a named island there too, since the spelling matches a declared symbol). The subtraction in
# `emit_lines_copy_edited` underflowed and read past the source, caught only by accident at `LINE_CAP`.
# Expected by hand: the warning stays (keel-name-shadowed; the word is still legal as a name), but the
# module compiles, with the symbol renamed like any other — `owner_pub`, `owner_value` — and nothing
# else. The control (no homonymous declaration using the word as a construction) keeps working.
cd "$(dirname "$0")/../.." && cd .. || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
K=$PWD/base
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
fail=0
bad() { echo "FAIL: $1"; fail=1; }

check() {
    name=$1; src=$2; grep_for=$3
    printf '%s' "$src" > "$tmp/owner.k"
    out=$("$BIN" -I "$tmp" --base-dir "$K" --stop-after=gen --dest-dir "$tmp/gen_$name" "$tmp/owner.k" 2>&1); rc=$?
    [ $rc -eq 0 ] || { bad "$name: rc=$rc [$out]"; return; }
    case $out in
        *keel-name-shadowed*) : ;;
        *) bad "$name: lost the keel-name-shadowed warning [$out]" ;;
    esac
    grep -q "$grep_for" "$tmp/gen_$name/owner.h" || bad "$name: owner.h does not hold '$grep_for'"
    cc -std=c2x -D_POSIX_C_SOURCE=200809L -fsyntax-only -Wall -Werror -I "$tmp/gen_$name" "$tmp/gen_$name/owner.c" 2>"$tmp/cc_$name" \
        || bad "$name: the C does not compile [$(head -3 "$tmp/cc_$name")]"
}

check typedef   'module owner;
typedef i32 pub;
pub inline i32 value(void) { return 17; }
' 'static inline i32 owner_value(void) { return 17; }'

check variable  'module owner;
i32 pub = 1;
pub inline i32 value(void) { return 17; }
' 'static inline i32 owner_value(void) { return 17; }'

# control: the same homonymous declaration, but no function reuses the word as a construction
printf '%s' 'module owner;
typedef i32 pub;
inline i32 value(void) { return 17; }
' > "$tmp/owner.k"
out=$("$BIN" -I "$tmp" --base-dir "$K" --stop-after=gen --dest-dir "$tmp/gen_control" "$tmp/owner.k" 2>&1); rc=$?
[ $rc -eq 0 ] || bad "control: rc=$rc [$out]"

# The contextual keyword can still name an ordinary function call.
printf '%s' 'module owner;
import keel.tagged as tagged types;
pub tags Choice [YES, NO];
static int match(int n) { return n == 7; }
pub int main(void) {
    tagged Choice void choice = {0};
    tagged.mark(choice, NO);
    if (match(7)) tagged.mark(choice, YES);
    match (choice) {
        YES: return 0;
        NO: return 1;
    }
    return 2;
}
' > "$tmp/owner.k"
for profile in c11 c23; do
    gen=$tmp/gen_match_$profile
    if ! out=$("$BIN" -std="$profile" -I "$tmp" --base-dir "$K" --stop-after=gen --main owner --dest-dir "$gen" "$tmp/owner.k" 2>&1); then
        bad "$profile match: generation failed [$out]"
        continue
    fi
    case $out in
        *keel-name-shadowed*) : ;;
        *) bad "$profile match: lost the keel-name-shadowed warning [$out]" ;;
    esac
    case $out in
        *static-without-visibility*) : ;;
        *) bad "$profile match: missing static-without-visibility warning [$out]" ;;
    esac
    grep -Fq 'if (owner_match(7))' "$gen/owner.c" || bad "$profile match: call was not mangled"
    grep -Fq 'switch (' "$gen/owner.c" || bad "$profile match: construction was not lowered"
    std=$profile
    [ "$profile" != c23 ] || std=c2x
    if cc -std="$std" -Wall -Werror -I "$gen" "$gen/owner.c" "$gen/main_owner.c" -o "$tmp/match_$profile"; then
        "$tmp/match_$profile" || bad "$profile match: program returned $?"
    else
        bad "$profile match: the generated C did not compile and link"
    fi
done

[ $fail -eq 0 ] && echo ok
exit $fail
