/*
   FILE: base_resolve_main.c
   DESC: Unit test of tool/, first written as the oracle of the harness task m0-base-resolve.md
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Oct, 2026
   LICENSE: GPL v3
 */
/* Unit test of tool/, first written as the oracle of the harness task m0-base-resolve.md. Not
 * model-generated. argv[1], if present, is passed through as the explicit
 * --base-dir; if absent, resolution must fall back to the real executable's
 * own path (/proc/self/exe on Linux), which is exactly why the oracle
 * script copies this binary into a synthetic install tree before running
 * the no-argument case. */

#include <stdio.h>
#include "tool/memory.h"

/* implemented by the file under test */
char *base_resolve_dir(keel_arena *, const char *explicit_base_dir);

int main(int argc, char **argv) {
    keel_arena arena; if (!cgen_memory_init(&arena)) return 2;
    const char *explicit_dir = argc > 1 ? argv[1] : NULL;
    char *resolved = base_resolve_dir(&arena,explicit_dir);
    if (!resolved) {
        cgen_memory_destroy(&arena);
        return 1;
    }
    printf("%s\n", resolved);
    cgen_memory_destroy(&arena);
    return 0;
}
