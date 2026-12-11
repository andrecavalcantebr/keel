/*
   FILE: output_main.c
   DESC: Unit test of tool/output.c (revision 03, Q11), written by hand before the fix
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* Unit test of tool/output.c (revision 03, Q11), written by hand before the fix. A crash between
 * open and rename leaves `.keel.<pid>.tmp` behind; a later cgen with the same pid (pid reuse,
 * small container namespaces) must not fail on it with a bare write-failure. The temporary name
 * is predictable on purpose and O_EXCL stays: only a REGULAR file of the same owner is a leftover;
 * a symlink planted there is never followed and never removed on its behalf. */
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "tool/tool.h"

static int failures = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); failures++; } } while (0)

static void put(const char *path, const char *text) {
    FILE *f = fopen(path, "wb"); if (!f) { perror(path); exit(1); }
    fputs(text, f); fclose(f);
}
static char *slurp(const char *path) {
    static char buf[256]; buf[0] = 0;
    FILE *f = fopen(path, "rb"); if (!f) return buf;
    size_t n = fread(buf, 1, sizeof buf - 1, f); buf[n] = 0; fclose(f);
    return buf;
}

int main(void) {
    char dir[] = "/tmp/keel-output-XXXXXX";
    if (!mkdtemp(dir)) { perror("mkdtemp"); return 2; }
    char out[512], tmp[512], victim[512];
    snprintf(out, sizeof out, "%s/gen.c", dir);
    snprintf(tmp, sizeof tmp, "%s/.keel.%ld.tmp", dir, (long)getpid());
    snprintf(victim, sizeof victim, "%s/victim", dir);

    /* 1. a leftover regular file under the temporary name: removed, and the write goes through */
    put(tmp, "leftover of a crashed cgen");
    CHECK(output_write(out, "hello", 5) == 0, "a leftover temporary must not fail the write");
    CHECK(strcmp(slurp(out), "hello") == 0, "the file must hold the new content");
    CHECK(access(tmp, F_OK) != 0, "the leftover must be gone");

    /* 2. a symlink under the temporary name: never followed, never written through; the write fails */
    put(victim, "keep");
    remove(out);
    CHECK(symlink(victim, tmp) == 0, "plant the symlink");
    fprintf(stderr, "(expected: one write-failure line)\n");
    CHECK(output_write(out, "pwned", 5) != 0, "a symlink under the temporary name must fail the write");
    CHECK(strcmp(slurp(victim), "keep") == 0, "the symlink's target must be untouched");
    CHECK(access(out, F_OK) != 0, "no output may appear");

    remove(tmp); remove(victim); remove(out); rmdir(dir);
    if (!failures) printf("ok\n");
    return failures ? 1 : 0;
}
