#!/bin/sh
# FILE: run_one.sh
# DESC: Run_one.sh RES NAME TEST: runs one test of the suite and leaves its report in RES.out and
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# run_one.sh RES NAME TEST: runs one test of the suite and leaves its report in RES.out and its exit code in
# RES.rc, so that run.sh can run many at once and still print them in order.
res=$1; name=$2; t=$3
out=$(sh "$t" 2>&1); rc=$?
last=$(printf '%s\n' "$out" | tail -1)
{
    if [ $rc -eq 0 ]; then
        printf 'ok     %-16s %s\n' "$name" "$last"
    else
        printf 'FAIL   %-16s\n' "$name"; printf '%s\n' "$out" | tail -15 | sed 's/^/       /'
    fi
} > "$res.out"
echo $rc > "$res.rc"
