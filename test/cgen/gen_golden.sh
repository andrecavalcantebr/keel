#!/bin/sh
# FILE: gen_golden.sh
# DESC: Oracle of --stop-after=gen over golden/cases (cgen design §10): for each case
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
# Oracle of --stop-after=gen over golden/cases (cgen design §10): for each case
# listed in gen/golden-cases.txt (a name with a slash is a path from the
# repository root: the hand-written oracles under gen/) and each profile, every file under
# expected/<p>/ must be produced byte for byte. Files cgen writes beyond those
# are not judged here. A case whose emission hits `implementation-limit` is
# `wip`, as in golden/run.sh; any other failure is a FAIL.
cd "$(dirname "$0")/../.." || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
bad=0 ok=0 wip=0
while IFS='|' read -r case src main flag opts; do
    case "$case" in ''|'#'*) continue ;; esac
    case "$case" in */*) dir=$PWD/$case ;; *) dir=$PWD/golden/cases/$case ;; esac
    state=ok
    [ -n "$opts" ] || opts=-fopenmp
    for p in c23 c11; do
        key=$(printf %s "$case" | tr / _); out=$tmp/$key/$p; err=$tmp/$key.$p.err
        # the sources are run in order into the same --dest-dir; --main goes with the first
        first=1 failed=0
        for s in $src; do
            set -- -std="$p" --base-dir "$PWD/base" --stop-after=gen $opts -I "$dir" --dest-dir "$out"
            [ "$main" = - ] || [ $first = 0 ] || set -- "$@" --main "$main"
            first=0
            if ! "$BIN" "$@" "$dir/$s" >/dev/null 2>"$err"; then
                if grep -q 'implementation-limit' "$err"; then failed=wip; break; fi
                [ "$flag" = wip ] || { printf 'FAIL   %s %s: cgen %s\n' "$case" "$p" "$s"; sed -n '1,5s/^/       /p' "$err"; }
                failed=fail; break
            fi
        done
        [ $failed = wip ] && { state=wip; break; }
        [ $failed = fail ] && { state=fail; continue; }
        # the C it wrote must be a translation unit that compiles (every #include resolves in the
        # generated tree): a header the closure forgot to write is found here, not by the user
        std=$p; [ "$p" = c23 ] && std=c2x
        # a case whose VERIFY names the GNU dialect (022: list.h's container_of) is checked in it, and
        # the case's own directory is a search root for its `import_c "x/y.h"`, as it is for cgen
        if [ -f "$dir/VERIFY" ] && grep -q 'gnu' "$dir/VERIFY"; then std=gnu${std#c}; [ "$p" = c23 ] && std=gnu2x; fi
        if [ $failed = 0 ] && [ -d "$out" ]; then
            for c in $(find "$out" -name '*.c' | sort); do
                if ! cc -std=$std -fsyntax-only -w -I "$out" -I "$dir" "$c" 2>"$tmp/cc.err"; then
                    [ "$flag" = wip ] || { printf 'FAIL   %s %s: the generated %s does not compile\n' "$case" "$p" "${c#$out/}"; sed -n '1,3s/^/       /p' "$tmp/cc.err"; }
                    state=fail
                fi
            done
        fi
        for f in $(cd "$dir/expected/$p" && find . -type f | sort); do
            cmp -s "$dir/expected/$p/$f" "$out/$f" || {
                [ "$flag" = wip ] || { printf 'FAIL   %s %s/%s differs\n' "$case" "$p" "${f#./}"
                diff "$dir/expected/$p/$f" "$out/$f" 2>&1 | head -6 | sed 's/^/       /'; }
                state=fail; }
        done
    done
    case $state in ok) ok=$((ok+1)) ;; wip) wip=$((wip+1)); printf 'wip    %s\n' "$case" ;; fail) if [ "$flag" = wip ]; then wip=$((wip+1)); printf 'wip    %s (differs)\n' "$case"; else bad=$((bad+1)); fi ;; esac
done < test/cgen/gen/golden-cases.txt
echo "$ok ok, $bad fail, $wip wip"
[ $bad -eq 0 ]
