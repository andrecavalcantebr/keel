#!/bin/sh
# FILE: instance_use_cap.sh
# DESC: Revision 03, Q1: a `--instance` use that does not fit the synthesized text
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Revision 03, Q1: a `--instance` use that does not fit the synthesized text (CGEN_USE_CAP, 4096 bytes) left
# with rc=2 and no line at all. Expected by hand: rc 2 and an implementation-limit that names the limit.
cd "$(dirname "$0")/../.." && cd .. || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
fail=0
bad() { echo "FAIL: $1"; fail=1; }
use="keel.buffer.buffer$(awk 'BEGIN { for (i = 0; i < 1500; i++) printf " i32" }')"
out=$("$BIN" --base-dir "$PWD/base" --instance "$use" --stop-after=gen --dest-dir "$tmp/g" 2>&1); rc=$?
[ $rc -eq 2 ] || bad "rc is $rc, not 2"
printf '%s\n' "$out" | grep -q 'implementation-limit' || bad "no diagnostic [$(printf '%s' "$out" | head -c 200)]"
printf '%s\n' "$out" | grep -q '4096' || bad "the limit is not named [$(printf '%s' "$out" | head -c 200)]"
[ $fail -eq 0 ] && echo ok
exit $fail
