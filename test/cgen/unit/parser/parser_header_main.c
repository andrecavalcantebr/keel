/*
   FILE: parser_header_main.c
   DESC: Minimal oracle for the m2-parser-header task — one happy-path case per
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Oct, 2026
   LICENSE: GPL v3
 */
/* Minimal oracle for the m2-parser-header task — one happy-path case per
 * function, plus the `next_out` check (the exact contract that broke the
 * first version of this task, 2026-09-26). Not model-generated. */

#include <stdio.h>
#include <string.h>
#include "engine/parser/parser.h"

static int failures = 0;
/* len 0 short-circuits: a wrong implementation may leave .ptr NULL,
   and memcmp(NULL, ..., 0) is undefined — it must report FAIL, not
   abort, because the FAIL text is what a reader (or the harness
   loop) sees. */
#define EQ(s, want) (strlen(want) == (s).len && \
                     ((s).len == 0 || memcmp((s).ptr, want, (s).len) == 0))

static KToken first_token(const char *src, KLexer *lexer) {
    keel_slice_char source = { strlen(src), (char *)src };
    TKPpKind pp;
    lexer_init(lexer, source, NULL);
    return lexer_next(lexer, &pp);
}

static void check_next(const char *label, KToken next) {
    if (!EQ(next, "ok")) {
        fprintf(stderr, "FAIL: %s — next_out = \"%.*s\", want \"ok\"\n", label, (int)next.len, next.ptr);
        failures++;
    }
}

int main(void) {
    KLexer lexer;
    TKPpKind pp;
    KToken next;
    bool capacity;

    /* module app.cfg; ok */
    first_token("module app.cfg; ok\n", &lexer); /* the 'module' token itself */
    KModuleHeader mh;
    parser_header_module_decl(&lexer, &mh, &next, &pp, &capacity);
    if (!EQ(mh.module_name, "app.cfg")) { fprintf(stderr, "FAIL: module_name = \"%.*s\"\n", (int)mh.module_name.len, mh.module_name.ptr); failures++; }
    if (capacity) { fprintf(stderr, "FAIL: module — capacity_out true on a happy path\n"); failures++; }
    check_next("module", next);

    /* module coll dim N tags Cycle type T; ok -- all three binders */
    first_token("module coll dim N tags Cycle type T; ok\n", &lexer);
    KModuleHeader mh2;
    parser_header_module_decl(&lexer, &mh2, &next, &pp, &capacity);
    if (mh2.dim_count != 1 || !EQ(mh2.dims[0], "N")) { fprintf(stderr, "FAIL: dims\n"); failures++; }
    if (mh2.tag_count != 1 || !EQ(mh2.tags[0], "Cycle")) { fprintf(stderr, "FAIL: tags\n"); failures++; }
    if (mh2.type_count != 1 || !EQ(mh2.types[0], "T")) { fprintf(stderr, "FAIL: types\n"); failures++; }
    if (capacity) { fprintf(stderr, "FAIL: module with binders — capacity_out true on a happy path\n"); failures++; }
    check_next("module with binders", next);

    /* module g9 type A,B,C,D,E,F,G,H,I; ok -- a 9th type binder past KModuleHeader's 8 */
    first_token("module g9 type A,B,C,D,E,F,G,H,I; ok\n", &lexer);
    KModuleHeader mh3;
    bool ok3 = parser_header_module_decl(&lexer, &mh3, &next, &pp, &capacity);
    if (ok3) { fprintf(stderr, "FAIL: a 9th type binder must return false\n"); failures++; }
    if (!capacity) { fprintf(stderr, "FAIL: a 9th type binder must set capacity_out\n"); failures++; }

    /* import keel.buffer as buffer types; ok */
    first_token("import keel.buffer as buffer types; ok\n", &lexer);
    KImportDecl imp;
    parser_header_import_decl(&lexer, &imp, &next, &pp);
    if (!EQ(imp.module_name, "keel.buffer")) { fprintf(stderr, "FAIL: import module_name = \"%.*s\"\n", (int)imp.module_name.len, imp.module_name.ptr); failures++; }
    if (!EQ(imp.alias, "buffer")) { fprintf(stderr, "FAIL: import alias = \"%.*s\"\n", (int)imp.alias.len, imp.alias.ptr); failures++; }
    if (!imp.has_types) { fprintf(stderr, "FAIL: import has_types = false\n"); failures++; }
    check_next("import", next);

    /* import_c <stdio.h>; ok */
    first_token("import_c <stdio.h>; ok\n", &lexer);
    KImportCDecl ic;
    parser_header_import_c_decl(&lexer, &ic, &next, &pp);
    if (!EQ(ic.header, "<stdio.h>")) { fprintf(stderr, "FAIL: import_c header = \"%.*s\"\n", (int)ic.header.len, ic.header.ptr); failures++; }
    check_next("import_c", next);

    if (failures == 0) { puts("ok"); return 0; }
    fprintf(stderr, "%d failure(s)\n", failures);
    return 1;
}
