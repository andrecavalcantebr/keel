#!/bin/sh
# FILE: unknown_argument_qualified.sh
# DESC: `unknown-argument-type` through a qualified or nested modifier, in every place a type is written (finding J)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Only `buffer CLex *b` was diagnosed; `buffer.buffer CLex *b`, a field and a `typedef` left broken C.
# Expected by hand: one error per use, at the C type, and none where every argument is a keel type.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }

echo 'struct CTag { int a; }; typedef struct { int a; } CLex;' > "$d/cl.h"
cat > "$d/lib.k" <<'KEEL'
module lib;
pub typedef struct { i32 a; } P;
KEEL
cat > "$d/bad.k" <<'KEEL'
module bad;
import keel.buffer as buffer types;
import keel.slice as slice;
import lib as lib;
import_c "cl.h";
pub typedef struct { buffer.buffer CLex toks; } S;
pub typedef slice.slice CLex view;
pub typedef struct { buffer CLex toks; } S2;
pub int f(buffer.buffer CLex *b) { return 0; }
priv slice.slice CLex global;
pub int g(void) { slice.slice const CLex v = {0}; return 0; }
pub int h(slice.slice buffer.buffer CLex x) { return 0; }
pub int k(slice.slice lib.Nope x) { return 0; }
KEEL
"$cgen" --base-dir "$base" -I "$d" --stop-after=gen --dest-dir "$d/g" "$d/bad.k" > "$d/out" 2>&1 && fail "bad.k was accepted"
grep 'unknown-argument-type' "$d/out" | sed 's/^.*bad\.k:\([0-9]*:[0-9]*\): .*/\1/' | sort -t: -n > "$d/got"
printf '6:36\n7:25\n8:29\n9:25\n10:18\n11:37\n12:37\n13:23\n' > "$d/want"
diff "$d/want" "$d/got" || { cat "$d/out"; fail "the positions differ"; }
cat > "$d/good.k" <<'KEEL'
module good;
import keel.buffer as buffer types;
import keel.slice as slice;
import lib as lib;
import_c "cl.h";
pub typedef slice.slice lib.P view;
pub typedef struct { slice.slice buffer.buffer lib.P b; buffer i32 c; } S;
pub size_t f(slice.slice const lib.P y) { return slice.length(y); }
KEEL
"$cgen" --base-dir "$base" -I "$d" --stop-after=gen --dest-dir "$d/g" "$d/good.k" > "$d/out" 2>&1 || { cat "$d/out"; fail "good.k was refused"; }
echo ok
