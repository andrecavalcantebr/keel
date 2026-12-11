#!/bin/sh
# FILE: decl_scale.sh
# DESC: Many declarations in one module (achados 2026-11-25, A4): emit_shared_declared_at scanned
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Nov, 2026
# LICENSE: GPL v3
# Many declarations in one module (achados 2026-11-25, A4): emit_shared_declared_at scanned every node for
# each identifier of each emitted line, and the line loops (emit_line, emit_c) tested every node
# against every line, so 4 000 one-line functions cost 9.9 s in the debug build. Expected by hand:
# the cost grows linearly, so 4 000 functions take about four times what 1 000 take (a quadratic
# cost takes sixteen times); the ratio, not the absolute time, is the oracle, because the suite
# runs these tests in parallel and a loaded machine slows both runs alike. And the first and last
# functions come out renamed with the module prefix in owner.h.
cd "$(dirname "$0")/../.." && cd .. || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
K=$PWD/base
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
fail=0
bad() { echo "FAIL: $1"; fail=1; }

gen() {  # gen N: writes owner.k with N functions, generates it, sets ms and rc
    { printf 'module owner;\n'
      awk -v n="$1" 'BEGIN { for (i = 1; i <= n; i++) printf "pub inline i32 g%d(void) { i32 v = %d; return v + 1; }\n", i, i; }'; } > "$tmp/owner.k"
    rm -rf "$tmp/gen"
    t0=$(date +%s%N)
    out=$("$BIN" -I "$tmp" --base-dir "$K" --stop-after=gen --dest-dir "$tmp/gen" "$tmp/owner.k" 2>&1); rc=$?
    t1=$(date +%s%N)
    ms=$(( (t1 - t0) / 1000000 ))
}
gen 1000; ms1=$ms
[ $rc -eq 0 ] || bad "1000 functions: rc=$rc [$out]"
gen 4000
[ $rc -eq 0 ] || bad "4000 functions: rc=$rc [$out]"
[ -n "${CGEN_BIN:-}" ] || [ $ms -lt $(( 8 * ms1 + 300 )) ] || bad "1000 functions took ${ms1} ms and 4000 took ${ms} ms (quadratic)"
grep -q "owner_g1(void)" "$tmp/gen/owner.h" || bad "owner_g1 missing from owner.h"
grep -q "owner_g4000(void)" "$tmp/gen/owner.h" || bad "owner_g4000 missing from owner.h"

[ $fail -eq 0 ] && echo ok
exit $fail
