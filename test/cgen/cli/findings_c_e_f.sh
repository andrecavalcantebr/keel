#!/bin/sh
# FILE: findings_c_e_f.sh
# DESC: Findings C, E and F of 2026-12-11 (the port of the cgen to keel), cases written by hand
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# C: a variable of an anonymous struct type outside extern_c is refused WITH a position (the declarator) and a
#    hint; verbatim C belongs in `priv extern_c { }`, and naming the struct with a typedef covers it too.
# E: a C array member passed to a pointer parameter decays: `f(d->dim)`, never `f(&d->dim)`;
#    a plain struct member still takes the `&` (`f(d->one)` -> `f(&d->one)`).
# F: a field named `array` is a C name, not the marker (spec 4.5); `array int xs[4];` still marks one.
cd "$(dirname "$0")/../.." && cd .. || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
K=$PWD/base
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
fail=0
bad() { echo "FAIL: $1"; fail=1; }
gen() { "$BIN" --base-dir "$K" -I "$tmp" --stop-after=gen --dest-dir "$tmp/out" "$tmp/$1" 2>&1; }

# C
cat > "$tmp/c.k" <<'K'
module c;
static const struct { const char *word; int kind; } words[] = {{"if", 1}};
pub int first_kind(void) { return words[0].kind; }
K
out=$(gen c.k) && bad "C: an anonymous struct variable was accepted [$out]"
case $out in c.k:2:*anonymous\ struct*) ;; *) bad "C: refusal without position or name [$out]" ;; esac
cat > "$tmp/c2.k" <<'K'
module c2;
typedef struct { const char *word; int kind; } Word;
priv const Word words[] = {{"if", 1}};
pub int first_kind(void) { return words[0].kind; }
K
out=$(gen c2.k) || bad "C: the typedef form was refused [$out]"
out=$(gen c.k); case $out in *extern_c*typedef*) ;; *) bad "C: the refusal has no hint [$out]" ;; esac
cat > "$tmp/c3.k" <<'K'
module c3;
priv extern_c {
static const struct { const char *word; int kind; } words[] = {{"if", 1}};
}
pub int first_kind(void) { return words[0].kind; }
K
out=$(gen c3.k) || bad "C: the extern_c form was refused [$out]"
grep -q 'static const struct { const char \*word; int kind; } words\[\]' "$tmp/out/c3.c" || bad "C: the extern_c text did not pass verbatim"

# E
cat > "$tmp/e.k" <<'K'
module e;
typedef struct { size_t a; } Sp;
typedef struct { Sp dim[4]; Sp one; } Dd;
priv bool f(Sp *o) { return o != NULL; }
pub bool h(Dd *d) { return f(d->dim) && f(d->one); }
K
out=$(gen e.k) || bad "E: cgen [$out]"
grep -q 'e_f(d->dim)' "$tmp/out/e.c" || bad "E: the array member did not decay"
grep -q 'e_f(&d->one)' "$tmp/out/e.c" || bad "E: the plain member lost its &"
grep -q '&d->dim' "$tmp/out/e.c" && bad "E: & over an array member"

# F
cat > "$tmp/f.k" <<'K'
module f;
pub typedef struct { bool array; int n; array int xs[4]; } T;
pub int use(T *t) { return t->n + (t->array ? 1 : 0); }
K
out=$(gen f.k) || bad "F: cgen [$out]"
grep -q 'bool array; int n; int xs\[4\];' "$tmp/out/f.type.h" || bad "F: struct body wrong: $(grep 'typedef struct' "$tmp/out/f.type.h")"
[ $fail = 0 ] && echo "ok findings C, E, F"
exit $fail
