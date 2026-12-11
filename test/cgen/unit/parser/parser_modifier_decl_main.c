/*
   FILE: parser_modifier_decl_main.c
   DESC: Minimal oracle for the m2-parser-modifier-decl task
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Oct, 2026
   LICENSE: GPL v3
 */
/* Minimal oracle for the m2-parser-modifier-decl task. Not model-generated. */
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

int main(void) {
    KLexer lexer;
    TKPpKind pp;
    KToken next;
    KSymbol storage[4];
    KSymbolTable symtab;
    k_symtab_init(&symtab, storage, 4);

    /* modifier buffer byref { size_t cap, len; T *ptr; } ok */
    first_token("modifier buffer byref { size_t cap, len; T *ptr; } ok\n", &lexer);
    KModifierDecl md;
    bool inserted = parser_decls_modifier_decl(&lexer, 1, &symtab, &md, &next, &pp);

    if (!inserted) { fprintf(stderr, "FAIL: parser_decls_modifier_decl returned false\n"); failures++; }
    if (!EQ(md.name, "buffer")) { fprintf(stderr, "FAIL: name = \"%.*s\"\n", (int)md.name.len, md.name.ptr); failures++; }
    if (!md.byref) { fprintf(stderr, "FAIL: byref = false\n"); failures++; }
    if (!EQ(md.body, "size_t cap, len; T *ptr;")) { fprintf(stderr, "FAIL: body = \"%.*s\"\n", (int)md.body.len, md.body.ptr); failures++; }
    if (!EQ(next, "ok")) { fprintf(stderr, "FAIL: next_out = \"%.*s\", want \"ok\"\n", (int)next.len, next.ptr); failures++; }

    if (symtab.len != 1) { fprintf(stderr, "FAIL: symtab.len = %zu, want 1\n", symtab.len); failures++; }
    else {
        const KSymbol *sym = k_symtab_lookup(&symtab, (keel_slice_char){ 6, (char *)"buffer" });
        if (!sym) { fprintf(stderr, "FAIL: 'buffer' not found in symtab\n"); failures++; }
        else {
            if (sym->kind != K_SYM_MODIFIER) { fprintf(stderr, "FAIL: kind = %d, want K_SYM_MODIFIER\n", sym->kind); failures++; }
            if (sym->arity != 1) { fprintf(stderr, "FAIL: arity = %d, want 1\n", sym->arity); failures++; }
        }
    }

    if (failures == 0) { puts("ok"); return 0; }
    fprintf(stderr, "%d failure(s)\n", failures);
    return 1;
}
