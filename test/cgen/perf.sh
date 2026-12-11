#!/bin/sh
# FILE: perf.sh
# DESC: Performance baseline of the cgen (plan cgen-em-keel §4 Phase 0 item 5, §6.4, D6)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Performance baseline of the cgen (plan cgen-em-keel §4 Phase 0 item 5, §6.4, D6).
#
#   perf.sh --write    measure and write test/cgen/perf-baseline.txt (versioned)
#   perf.sh [--check]  measure and compare with it; prints WARN past 1.5x and still exits 0
#
# D6: no acceptance ceiling. Time and arena peak are measured against the baseline at each
# phase of the port; a deviation past 1.5x in time is an investigation, never a blocked commit.
# The arena is deterministic: any change in it needs a recorded reason (plan §6.4).
#
# What is measured, over the cases of test/cgen/gen/golden-cases.txt in both profiles:
#   gen_golden_s   median of 5 wall times of gen_golden.sh (cgen + the cc -fsyntax-only of each output)
#   cgen_only_s    median of 5 wall times of the cgen calls alone (the number the port moves)
#   arena_max      the largest arena use of one invocation, bytes (the arena only grows, so the
#                  sum of the CGEN_ARENA_STATS column is the use of that invocation)
#   arena_total    the sum over all invocations, bytes
# The times depend on the machine: the baseline records it, and a comparison across machines
# means nothing.
cd "$(dirname "$0")/../.." || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
BASE=test/cgen/perf-baseline.txt
mode=${1:---check}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT

now() { date +%s%N; }

# One pass of the cgen calls alone. Appends "<arena bytes>" per invocation to $tmp/arena.
cgen_pass() {
    while IFS='|' read -r case src main flag opts; do
        case "$case" in ''|'#'*) continue ;; esac
        case "$case" in */*) dir=$PWD/$case ;; *) dir=$PWD/golden/cases/$case ;; esac
        [ -n "$opts" ] || opts=-fopenmp
        for p in c23 c11; do
            out=$tmp/out/$(printf %s "$case" | tr / _)/$p
            first=1
            for s in $src; do
                set -- -std="$p" --base-dir "$PWD/base" --stop-after=gen $opts -I "$dir" --dest-dir "$out"
                [ "$main" = - ] || [ $first = 0 ] || set -- "$@" --main "$main"
                first=0
                CGEN_ARENA_STATS=1 "$BIN" "$@" "$dir/$s" 2>"$tmp/err" >/dev/null || break
                awk '/^ +[0-9]+ +[0-9]+ +/ { n += $1 } END { print n + 0 }' "$tmp/err" >>"$tmp/arena"
            done
        done
    done < test/cgen/gen/golden-cases.txt
}

# median of five wall times, in milliseconds, of the command given
median5() {
    for i in 1 2 3 4 5; do
        t0=$(now); "$@" >/dev/null 2>&1; t1=$(now)
        echo $(( (t1 - t0) / 1000000 ))
    done | sort -n | sed -n 3p
}

: >"$tmp/arena"
cgen_pass                      # first pass also fills the arena column
rm -rf "$tmp/out"
gen_golden_ms=$(median5 sh test/cgen/gen_golden.sh)
cgen_only_ms=$(median5 cgen_pass)
arena_max=$(sort -n "$tmp/arena" | tail -1)
# the arena column was filled by every pass; keep the total of one pass only
passes=$((1 + 5)); arena_total=$(awk -v p=$passes '{ n += $1 } END { printf "%d", n / p }' "$tmp/arena")

commit=$(git describe --always --dirty 2>/dev/null || echo unknown)
cc_ver=$(cc --version | head -1)
machine="$(uname -m), $(nproc) cpu, $(sed -n 's/^model name[^:]*: //p' /proc/cpuinfo | head -1)"

if [ "$mode" = --write ]; then
    cat >"$BASE" <<EOF
# Baseline of test/cgen/perf.sh (plan cgen-em-keel §6.4, D6). Regenerate with: test/cgen/perf.sh --write
# Time varies with the machine; compare only on the same one.
commit=$commit
date=$(date +%F)
cc=$cc_ver
machine=$machine
cases=$(grep -cv '^\(#\|$\)' test/cgen/gen/golden-cases.txt)
gen_golden_ms=$gen_golden_ms
cgen_only_ms=$cgen_only_ms
arena_max_bytes=$arena_max
arena_total_bytes=$arena_total
EOF
    echo "wrote $BASE"; cat "$BASE"; exit 0
fi

[ -f "$BASE" ] || { echo "no $BASE (run: test/cgen/perf.sh --write)"; exit 0; }
get() { sed -n "s/^$1=//p" "$BASE"; }
warn=0
cmp_time() {  # name now baseline
    ratio=$(awk -v a="$2" -v b="$3" 'BEGIN { printf "%.2f", (b > 0 ? a / b : 0) }')
    over=$(awk -v r="$ratio" 'BEGIN { print (r > 1.5) ? 1 : 0 }')
    printf '%-18s %8s ms  (baseline %s ms, %sx)%s\n' "$1" "$2" "$3" "$ratio" "$([ "$over" = 1 ] && echo '  WARN: past 1.5x')"
    [ "$over" = 1 ] && warn=1
}
cmp_time gen_golden "$gen_golden_ms" "$(get gen_golden_ms)"
cmp_time cgen_only "$cgen_only_ms" "$(get cgen_only_ms)"
for k in max total; do
    eval "v=\$arena_$k"; b=$(get arena_${k}_bytes)
    if [ "$v" = "$b" ]; then printf 'arena_%-12s %10s bytes  (same as the baseline)\n' "$k" "$v"
    else printf 'arena_%-12s %10s bytes  (baseline %s) CHANGED: needs a recorded reason (plan §6.4)\n' "$k" "$v" "$b"; warn=1; fi
done
[ $warn -eq 0 ] && echo "perf: within the baseline" || echo "perf: investigate (D6: alarm, not a gate)"
exit 0
