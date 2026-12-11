#!/bin/sh
# FILE: sources_cap.sh
# DESC: Revision 03, Q7: the depfile lists every source the module reaches (cgen-tool-spec §4.5)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Revision 03, Q7: the depfile lists every source the module reaches (cgen-tool-spec §4.5), and
# CGEN_SOURCES_CAP (1024) bounds it. Past the bound the list was cut in silence and the build would
# miss a dependency. Expected by hand: 900 imported modules are accepted; 1100 are refused with an
# implementation-limit that names 1024, never accepted with a shorter list. (The writing limit of the imports
# trips first, at 1023, so the cut itself is unreachable today: stop_gen_record_sources guards it all the same.)
cd "$(dirname "$0")/../.." && cd .. || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
fail=0
bad() { echo "FAIL: $1"; fail=1; }
mk() {  # name count
    awk -v n="$2" -v d="$tmp" -v name="$1" 'BEGIN {
        for (i = 1; i <= n; i++) { f = sprintf("%s/s%04d.k", d, i); printf "module s%04d;\npub int f%04d(void) { return 0; }\n", i, i > f; close(f) }
        out = sprintf("%s/%s.k", d, name)
        printf "module %s;\n", name > out
        for (i = 1; i <= n; i++) printf "import s%04d;\n", i > out
        printf "pub int main(void) { return 0; }\n" > out }'
}
mk few 900
out=$("$BIN" --base-dir "$PWD/base" -I "$tmp" --stop-after=gen --dest-dir "$tmp/g1" "$tmp/few.k" 2>&1) || bad "900 imports refused [$(printf '%s' "$out" | head -2)]"
mk many 1100
out=$("$BIN" --base-dir "$PWD/base" -I "$tmp" --stop-after=gen --dest-dir "$tmp/g2" "$tmp/many.k" 2>&1) && bad "1100 imports accepted: the list was cut in silence"
printf '%s\n' "$out" | grep -q 'implementation-limit' || bad "no implementation-limit [$(printf '%s' "$out" | head -2)]"
printf '%s\n' "$out" | grep -q '1024' || bad "the limit is not named [$(printf '%s' "$out" | head -2)]"
[ $fail -eq 0 ] && echo ok
exit $fail
