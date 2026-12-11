#!/bin/sh
# FILE: jump_targets.sh
# DESC: A match arm's break, an unbraced loop's break and a defer in the same arm
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# A match arm's break, an unbraced loop's break and a defer in the same arm
# have distinct destinations. The expected value and emitted statements are
# written here as the oracle; no generated C is copied into this test.
cd "$(dirname "$0")/../../.." || exit 2
BIN=${CGEN_BIN:-$PWD/tools/cgen/cgen}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/app"
cat > "$tmp/app/jumps.k" <<'KEEL'
module app.jumps;
import keel.tagged as tagged types;
import keel.buffer as buffer types;
import keel.slice as slice;
import keel.parallel as parallel;
import keel.outcome as outcome types;

pub tags Cycle [A, B];
priv int cleanup_count = 0;
pub int cleanups(void) { return cleanup_count; }

pub int else_cleanup(int n) {
    defer cleanup_count++;
    outcome i32 v = {0};
    if (n < 0) outcome.fail(v, 7);
    else outcome.win(v, n);
    outcome i32 result = v else return -1;
    return outcome.value(result);
}

pub int jump_mix(int n) {
    tagged Cycle void s = {0};
    int r = 0;
    match (s) {
        A:
            defer r += 10;
            for (int i = 0; i < n; i++)
                if (i == 2) break;
            r += 1;
            break;
        B:
            r = 100;
    }
    return r;
}

pub bool worker_exit(buffer i32 *xs) {
    parallel v ANY (size_t w : 0..4; slice.slice i32 part : xs) {
        foreach (i32 x, size_t i : part) {
            if (x < 0) {
                if (x == -7) win;
            }
        }
    }
    return parallel.ok(v);
}

pub bool worker_cleanup(buffer i32 *xs) {
    parallel v ANY (size_t w : 0..1; slice.slice i32 part : xs) {
        defer cleanup_count++;
        foreach (i32 x, size_t i : part) {
            if (x == -7) win;
        }
    }
    return parallel.ok(v);
}

pub bool worker_fail_cleanup(buffer i32 *xs) {
    parallel v ANY (size_t w : 0..1; slice.slice i32 part : xs) {
        defer cleanup_count++;
        foreach (i32 x, size_t i : part) {
            if (x == -7) fail;
        }
    }
    return parallel.ok(v);
}
KEEL
cat > "$tmp/proof.c" <<'C'
#include "keel.type.h"
#include "app/app_jumps.h"
#include "keel/keel_buffer_i32.h"

int main(void) {
    if (app_jumps_jump_mix(4) != 11) return 1;
    i32 raw[16] = {0};
    keel_buffer_i32 xs = keel_buffer_i32_of(raw, 16);
    if (app_jumps_worker_exit(&xs)) return 2;
    if (app_jumps_worker_cleanup(&xs)) return 3;
    if (app_jumps_cleanups() != 1) return 4;
    keel_buffer_i32_set(&xs, 1, -7);
    if (!app_jumps_worker_exit(&xs)) return 5;
    if (!app_jumps_worker_cleanup(&xs)) return 6;
    if (app_jumps_cleanups() != 2) return 7;
    if (app_jumps_worker_fail_cleanup(&xs)) return 8;
    if (app_jumps_cleanups() != 3) return 9;
    if (app_jumps_else_cleanup(-1) != -1) return 10;
    if (app_jumps_cleanups() != 4) return 11;
    if (app_jumps_else_cleanup(5) != 5) return 12;
    if (app_jumps_cleanups() != 5) return 13;
    return 0;
}
C
for profile in c11 c23; do
    gen="$tmp/gen_$profile"
    if ! "$BIN" -std="$profile" -I "$tmp" --base-dir base --stop-after=gen \
        --dest-dir "$gen" "$tmp/app/jumps.k" >"$tmp/log" 2>&1; then
        printf 'FAIL   %s jump targets: generation\n' "$profile"
        cat "$tmp/log"
        exit 1
    fi
    grep -Fq 'if (i == 2) break;' "$gen/app/app_jumps.c" || {
        printf 'FAIL   %s jump targets: loop break changed\n' "$profile"; exit 1;
    }
    grep -Fq 'goto keel__m0_end;' "$gen/app/app_jumps.c" || {
        printf 'FAIL   %s jump targets: arm break missing\n' "$profile"; exit 1;
    }
    grep -Fq 'goto keel__end0;' "$gen/app/app_jumps.c" || {
        printf 'FAIL   %s jump targets: worker exit missing\n' "$profile"; exit 1;
    }
    std=$profile; [ "$profile" = c23 ] && std=c2x
    find "$gen" -name '*.c' -print | sort > "$tmp/sources"
    printf '%s\n' "$tmp/proof.c" >> "$tmp/sources"
    # The list is generated file paths; the expected program result is above.
    if ! xargs cc -std="$std" -fopenmp -Wall -Wextra -Wno-unused-parameter -I "$gen" -o "$tmp/run_$profile" \
        < "$tmp/sources" >"$tmp/cc_log" 2>&1; then
        printf 'FAIL   %s jump targets: C compile\n' "$profile"
        cat "$tmp/cc_log"
        exit 1
    fi
    if ! "$tmp/run_$profile"; then
        printf 'FAIL   %s jump targets: program result\n' "$profile"
        exit 1
    fi
done
echo 'ok     jump targets (c11 and c23)'
