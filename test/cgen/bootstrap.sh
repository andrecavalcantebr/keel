#!/bin/sh
# FILE: bootstrap.sh
# DESC: Oracle of tools/cgen/bootstrap/ (cgen-em-keel §7, D1 (b)): the C the stage 0 generates
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Oracle of tools/cgen/bootstrap/ (cgen-em-keel §7, D1 (b)): the C the stage 0 generates today
# from every tools/cgen/src/**/*.k must be what is committed in bootstrap/, byte for byte, so a
# build with no stage 0 (`git clone && make`) links the same program. A stale bootstrap/ fails,
# and `make -C tools/cgen bootstrap` renews it. Skipped (ok) when there is no stage 0.
cd "$(dirname "$0")/../.." || exit 2
STAGE0=${STAGE0:-cgen}
command -v "$STAGE0" >/dev/null 2>&1 || { echo "no stage 0 ($STAGE0): skipped"; exit 0; }
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
n=0
mkdir -p "$tmp/engine" "$tmp/tool"
for k in $(find tools/cgen/src/engine tools/cgen/src/tool -name '*.k' | sort); do
    r=$(echo "$k" | cut -d/ -f4)
    "$STAGE0" -I tools/cgen/src/engine -I tools/cgen/src/tool --dest-dir "$tmp/$r" --stop-after=gen --line=on "$k" || { echo "FAIL: $k"; exit 1; }
    n=$((n + 1))
done
rm -f "$tmp/engine/keel.h" "$tmp/engine/keel.type.h" "$tmp/tool/keel.h" "$tmp/tool/keel.type.h"
find "$tmp" -mindepth 1 -type d -empty -delete
if diff -r "$tmp" tools/cgen/bootstrap >/dev/null 2>&1; then
    echo "$n modules, bootstrap/ is current"
else
    diff -rq "$tmp" tools/cgen/bootstrap | sed 's/^/  /'
    echo "FAIL: bootstrap/ is stale: run make -C tools/cgen bootstrap"; exit 1
fi
