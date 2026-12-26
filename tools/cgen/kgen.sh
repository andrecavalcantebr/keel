#!/bin/sh
# FILE: kgen.sh
# DESC: Generates the C of the cgen's modules written in keel, with a stage 0
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Usage: kgen.sh STAGE0 DEST        (from anywhere)
#
# Every src/{engine,tool}/**/*.k goes to DEST/{engine,tool}/, and with them the modules and instances of
# the base they use. The base is the one of this tree (base/), not the stage 0's. The Makefile calls it
# for gen-k/, and test/cgen/bootstrap.sh to check bootstrap/. In the distribution it is lib/src/kgen.sh,
# beside src/ and gen-k/: `./kgen.sh ./cgen gen-k` after a change in a .k.
#
# Each module is one invocation, KGEN_JOBS at a time (default: the number of CPUs). They are independent:
# a file two of them write is the same in both, and reaches its name by a rename (src/tool/output.k).
set -eu
stage0=$1
mkdir -p "$2/engine" "$2/tool"
dest=$(cd "$2" && pwd)
case $stage0 in */*) stage0=$(cd "$(dirname "$stage0")" && pwd)/$(basename "$stage0");; esac
cd "$(dirname "$0")"
base=../../base; [ -d "$base" ] || base=../base      # the repository, or lib/ of the distribution
export stage0 dest base
find src/engine src/tool -name '*.k' | sort |
    xargs -P "${KGEN_JOBS:-$(nproc 2>/dev/null || echo 4)}" -n 1 sh -c '
        root=${1#src/}; root=${root%%/*}
        exec "$stage0" --base-dir "$base" -I src/engine -I src/tool \
            --dest-dir "$dest/$root" --stop-after=gen --line=on "$1"' kgen
