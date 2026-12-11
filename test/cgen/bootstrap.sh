#!/bin/sh
# Oracle of tools/cgen/bootstrap/ (cgen-em-keel §7, D1 (b)): the C the stage 0 generates today
# from every tools/cgen/src/**/*.k must be what is committed in bootstrap/, byte for byte, so a
# build with no stage 0 (`git clone && make`) links the same program. A stale bootstrap/ fails,
# and `make -C tools/cgen bootstrap` renews it. Skipped (ok) when there is no stage 0.
cd "$(dirname "$0")/../.." || exit 2
STAGE0=${STAGE0:-cgen}
command -v "$STAGE0" >/dev/null 2>&1 || { echo "no stage 0 ($STAGE0): skipped"; exit 0; }
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
n=0
for k in $(find tools/cgen/src -name '*.k' | sort); do
    rel=${k#tools/cgen/src/}; dir=$(dirname "$rel")
    mkdir -p "$tmp/$dir"
    "$STAGE0" -I "$(dirname "$k")" --dest-dir "$tmp/$dir" --stop-after=gen --line=on "$k" || { echo "FAIL: $k"; exit 1; }
    rm -f "$tmp/$dir/keel.h" "$tmp/$dir/keel.type.h"
    n=$((n + 1))
done
if diff -r "$tmp" tools/cgen/bootstrap >/dev/null 2>&1; then
    echo "$n modules, bootstrap/ is current"
else
    diff -rq "$tmp" tools/cgen/bootstrap | sed 's/^/  /'
    echo "FAIL: bootstrap/ is stale: run make -C tools/cgen bootstrap"; exit 1
fi
