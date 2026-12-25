#!/bin/sh
# FILE: bootstrap.sh
# DESC: Oracle of tools/cgen/bootstrap/ (cgen-em-keel §7, D1 (b)): the C the stage 0 generates
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Oracle of tools/cgen/bootstrap/ (cgen-em-keel §7, D1 (b)): the C the stage 0 generates today
# from every tools/cgen/src/**/*.k, and from the modules of base/ they use, must be what is committed
# in bootstrap/, byte for byte, so a build with no stage 0 (`git clone && make`) links the same
# program. A stale bootstrap/ fails, and `make -C tools/cgen bootstrap` renews it. Skipped (ok) when
# there is no stage 0.
cd "$(dirname "$0")/../.." || exit 2
STAGE0=${STAGE0:-cgen}
command -v "$STAGE0" >/dev/null 2>&1 || { echo "no stage 0 ($STAGE0): skipped"; exit 0; }
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
sh tools/cgen/kgen.sh "$STAGE0" "$tmp" 2>"$tmp/err" || { cat "$tmp/err"; echo "FAIL: the stage 0 refused a module"; exit 1; }
rm -f "$tmp/err"
n=$(find tools/cgen/src/engine tools/cgen/src/tool -name '*.k' | wc -l)
if diff -r "$tmp" tools/cgen/bootstrap >/dev/null 2>&1; then
    echo "$n modules, bootstrap/ is current"
else
    diff -rq "$tmp" tools/cgen/bootstrap | sed 's/^/  /'
    echo "FAIL: bootstrap/ is stale: run make -C tools/cgen bootstrap"; exit 1
fi
