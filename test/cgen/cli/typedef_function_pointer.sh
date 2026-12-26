#!/bin/sh
# FILE: typedef_function_pointer.sh
# DESC: The name of a `typedef` of a function pointer is the one after the `*`
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# With one unnamed parameter of a keel type, `typedef i32 (*fn)(i32);` declared `i32`. Expected by hand: the lines below.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

cat > "$d/tf.k" <<'KEEL'
module tf;
pub typedef struct { i32 a; } P;
pub typedef i32 (*f1)(i32);
pub typedef int (*f2)(int);
pub typedef void (*f3)(P *, i32);
pub typedef P (*f4)(P);
pub i32 call(f1 f, i32 x) { return f(x); }
KEEL
"$cgen" --base-dir "$base" -I "$d" --dest-dir "$d/g" -Wall -Wextra -Werror -c "$d/tf.k" -o "$d/tf.o" > "$d/out" 2>&1 || { cat "$d/out"; fail "cgen or cc"; }
[ -s "$d/out" ] && { cat "$d/out"; fail "unexpected diagnostics"; }
grep '(\*' "$d/g/tf.type.h" > "$d/got"
cat > "$d/want" <<'C'
typedef i32 (*tf_f1)(i32);
typedef int (*tf_f2)(int);
typedef void (*tf_f3)(tf_P *, i32);
typedef tf_P (*tf_f4)(tf_P);
C
diff "$d/want" "$d/got" || fail "the typedefs differ"
echo ok
