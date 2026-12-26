#!/bin/sh
# FILE: use_scale.sh
# DESC: Generation time of a module with many uses of another module (finding N)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Every emitted line classified every use of its function, and the classification reads the whole
# module: 1 500 calls took 15 s in the debug build. A use is asked first whether it reaches the line.
# Expected by hand: 1 500 calls, one a line, under 5 s (0.8 s here), and the call split over two lines still
# rewritten on both (its `&` is on the second).
cd "$(dirname "$0")/../../.." || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
K=$PWD/base
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
fail=0
bad() { echo "FAIL: $1"; fail=1; }

{ printf 'module uses;\nimport keel.buffer as buffer;\npub size_t f(void) {\n    buffer.buffer i32 v = {0};\n    size_t n = 0;\n'
  awk 'BEGIN { for (i = 0; i < 1500; i++) print "    n += buffer.length(v);"; }'
  printf '    n += buffer.length(\n        v);\n    return n;\n}\n'; } > "$tmp/uses.k"
t0=$(date +%s%N)
out=$("$BIN" -I "$tmp" --base-dir "$K" --stop-after=gen --dest-dir "$tmp/gen" "$tmp/uses.k" 2>&1); rc=$?
t1=$(date +%s%N)
[ $rc -eq 0 ] || bad "rc=$rc [$out]"
ms=$(( (t1 - t0) / 1000000 ))
[ -n "${CGEN_BIN:-}" ] || [ $ms -lt 5000 ] || bad "1 500 calls took ${ms} ms (quadratic)"
[ -z "$SHOW_MS" ] || echo "$ms ms"
[ "$(grep -c 'n += keel_buffer_i32_length(&v);' "$tmp/gen/uses.c")" -eq 1500 ] || bad "a call was not rewritten"
grep -A1 'n += keel_buffer_i32_length($' "$tmp/gen/uses.c" | grep -q '^        &v);$' || bad "the call over two lines"

[ $fail -eq 0 ] && echo ok
exit $fail
