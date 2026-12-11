#!/bin/sh
# FILE: run.sh
# DESC: The cgen test suite (cgen design §10)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
# The cgen test suite (cgen design §10). Run from anywhere:
#
#   sh test/cgen/run.sh            # or: make -C tools/cgen check
#
#   unit/        tool/ pieces in isolation: roots, base resolution, long
#                options, reading the source
#   cli/         a sanitized cgen: argv partition, invocation errors, --base-dir
#   gen_golden.sh  --stop-after=gen over golden/cases against expected/ (wip while
#                the emitter does not cover a case)
#   base.sh      the base written by cgen (its modules and, by --instance, the
#                instances golden/<p>/keel holds) against golden/<p>/keel
#   bootstrap.sh the C of the modules written in keel (src/**/*.k), generated today by the
#                stage 0, against tools/cgen/bootstrap/ (cgen-em-keel §7)
#   lex_dump.sh  --stop-after=lex: fixed dumps, the reference lexer over every
#                .k of golden/ and base/, and the lexical diagnostics
#   diag.sh      the catalog table is current with keel-spec §6.2, and each
#                failure case (diag/, DIAG markers in the sources) draws exactly
#                the diagnostics its sources ask for; the last line is the
#                catalog's coverage (diag-design §7)
#   parse_dump.sh --stop-after=parse at level $PARSE_LEVEL (header, decl, inst,
#                ilha, or ilha:<kinds> for the island stages of parser design
#                §3.2). The default is plain `ilha`: every kind of island, as
#                stages 4a to 4h are all lit.
#
# Each test prints its last line; the suite fails if any test fails.
cd "$(dirname "$0")/../.." || exit 2
fail=0
run() {
    name=$1; shift
    out=$("$@" 2>&1); rc=$?
    last=$(printf '%s\n' "$out" | tail -1)
    if [ $rc -eq 0 ]; then
        printf 'ok     %-16s %s\n' "$name" "$last"
    else
        printf 'FAIL   %-16s\n' "$name"; printf '%s\n' "$out" | tail -15 | sed 's/^/       /'
        fail=1
    fi
}
# The unit and cli tests are independent of each other (each builds in its own mktemp), and each one
# recompiles the cgen with the sanitizers: they are what made the suite take minutes. They run TEST_JOBS
# at a time (default: the number of CPUs) and are printed in the same order as before.
JOBS=${TEST_JOBS:-$(nproc 2>/dev/null || echo 4)}
par() {   # par PREFIX test.sh...
    prefix=$1; shift
    res=$(mktemp -d); i=0
    for t in "$@"; do i=$((i+1)); printf '%s\0%s\0%s\0' "$res/$i" "$prefix$(basename "$t" .sh)" "$t"; done |
        xargs -0 -n 3 -P "$JOBS" sh test/cgen/run_one.sh
    i=0
    for t in "$@"; do
        i=$((i+1)); cat "$res/$i.out"
        [ "$(cat "$res/$i.rc")" = 0 ] || fail=1
    done
    rm -rf "$res"
}
# A unit test whose SRC is an empty file is waiting for its implementation
# — the oracle was written first, which is the point (the task card is
# handed to the model with the oracle already in place). Report it `wip`
# instead of failing, the same marker golden/run.sh uses. The moment the
# file has content the test goes live again, so nothing has to be undone.
live=""
for t in test/cgen/unit/*/*.sh; do
    name="unit/$(basename "$(dirname "$t")")/$(basename "$t" .sh)"
    src=$(sed -n 's/^SRC=//p' "$t" | head -1)
    if [ -n "$src" ] && [ -f "$src" ] && [ ! -s "$src" ]; then
        printf 'wip    %-16s %s\n' "$name" "— $src ainda vazio (tarefa não aceita)"
        continue
    fi
    live="$live $t"
done
# the names of the unit tests carry their directory (unit/<dir>/<name>): one par per directory
for d in $(for t in $live; do basename "$(dirname "$t")"; done | sort -u); do
    par "unit/$d/" $(for t in $live; do [ "$(basename "$(dirname "$t")")" = "$d" ] && printf '%s ' "$t"; done)
done
par "cli/" test/cgen/cli/*.sh
# gen.sh exits 3 while --stop-after=gen is not implemented: wip, not failure.
out=$(sh test/cgen/gen.sh 2>&1); rc=$?
if [ $rc -eq 3 ]; then
    printf 'wip    %-16s %s\n' gen "— $(printf '%s\n' "$out" | tail -1)"
elif [ $rc -eq 0 ]; then
    printf 'ok     %-16s %s\n' gen "$(printf '%s\n' "$out" | tail -1)"
else
    printf 'FAIL   %-16s\n' gen; printf '%s\n' "$out" | tail -15 | sed 's/^/       /'; fail=1
fi
run gen_golden sh test/cgen/gen_golden.sh
run base sh test/cgen/base.sh
run bootstrap sh test/cgen/bootstrap.sh
run lex_dump sh test/cgen/lex_dump.sh
run diag sh test/cgen/diag.sh
PARSE_LEVEL=${PARSE_LEVEL:-ilha}
run "parse_dump/$PARSE_LEVEL" sh test/cgen/parse_dump.sh "$PARSE_LEVEL"
exit $fail
