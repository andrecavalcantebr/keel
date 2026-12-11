#!/bin/sh
# FILE: unreadable_source.sh
# DESC: Revision 03, Q3: a source that cannot be read was reported twice: `cannot open file`
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Revision 03, Q3: a source that cannot be read was reported twice: `cannot open file` [source-not-found], and then
# `cannot load module `` [module-load-failed], with an empty name and an invented 1:1. Expected by hand: the one line
# of the layer that knows (the read), rc 2 as for any missing source, and nothing else on stderr.
cd "$(dirname "$0")/../.." && cd .. || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
[ "$(id -u)" = 0 ] && { echo "ok (skipped as root: chmod 000 is no barrier)"; exit 0; }
tmp=$(mktemp -d); trap 'chmod 600 "$tmp/x.k" 2>/dev/null; rm -rf "$tmp"' EXIT
fail=0
bad() { echo "FAIL: $1"; fail=1; }
printf 'module x;\n' > "$tmp/x.k"; chmod 000 "$tmp/x.k"
out=$("$BIN" --base-dir "$PWD/base" --stop-after=gen --dest-dir "$tmp/g" "$tmp/x.k" 2>&1); rc=$?
[ $rc -eq 2 ] || bad "rc is $rc, not 2"
[ "$(printf '%s\n' "$out" | wc -l)" -eq 1 ] || bad "not exactly one line [$out]"
printf '%s\n' "$out" | grep -q 'source-not-found' || bad "not a source-not-found [$out]"
printf '%s\n' "$out" | grep -q 'module-load-failed' && bad "the loader added its own line [$out]"
[ $fail -eq 0 ] && echo ok
exit $fail
