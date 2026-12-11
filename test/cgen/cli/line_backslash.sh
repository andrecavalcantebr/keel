#!/bin/sh
# FILE: line_backslash.sh
# DESC: Revision 03, Q6: `#line` doubles a backslash in the path
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Revision 03, Q6: `#line` doubles a backslash in the path. A module named with a universal character name
# (`aéb`) is at the path `aéb.k`; inside the string literal of `#line`, `é` would read as `é`
# and the debugger would look for a file that does not exist. Expected by hand: `#line N "a\\u00e9b.k"`.
cd "$(dirname "$0")/../.." && cd .. || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
fail=0
bad() { echo "FAIL: $1"; fail=1; }
printf 'module a\\u00e9b;\npub int f(void) { return 1; }\n' > "$tmp/a\\u00e9b.k"
out=$("$BIN" --base-dir "$PWD/base" -I "$tmp" --stop-after=gen --dest-dir "$tmp/g" "$tmp/a\\u00e9b.k" 2>&1) || bad "the module was refused [$out]"
f=$(find "$tmp/g" -name '*.c' | head -1)
[ -n "$f" ] || bad "no .c was generated"
grep -q '^#line [0-9]* ".*a\\\\u00e9b\.k"' "$f" || { bad "the backslash of the path is not doubled"; grep '#line' "$f" | head -3; }
[ $fail -eq 0 ] && echo ok
exit $fail
