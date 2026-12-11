#!/bin/sh
# FILE: missing_source_first.sh
# DESC: Revision 03, Q10: the source is checked before the base is resolved
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Revision 03, Q10: the source is checked before the base is resolved. A binary with no base beside it
# (the development binary tools/cgen/cgen) answered `base-not-found` even for `cgen nope.k`, hiding the
# useful error. Expected by hand: the missing source is what is reported.
cd "$(dirname "$0")/../.." && cd .. || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/bin"; cp "$BIN" "$tmp/bin/cgen"      # no ../lib/base beside this copy
fail=0
bad() { echo "FAIL: $1"; fail=1; }
out=$(cd "$tmp" && ./bin/cgen --stop-after=gen --dest-dir g nope.k 2>&1) && bad "a missing source was accepted"
printf '%s\n' "$out" | grep -q 'source-not-found' || bad "the missing source is not what is reported [$out]"
printf '%s\n' "$out" | grep -q 'base-not-found' && bad "the base masked the missing source [$out]"
[ $fail -eq 0 ] && echo ok
exit $fail
