/* parser/parser_header.c — generated from parser/header.k by cgen, C11 profile. */
#include "parser/parser_header.h"
#include "diag.h"
#include "lexer.h"
#include "parser/parser_scan.h"
#include "token.h"
#line 1 "parser/header.k"























bool parser_header_module_decl(KLexer *lx, KModuleHeader *out,
                        KToken *next_out, TKPpKind *next_pp_kind_out,
                        bool *capacity_out) {
    *capacity_out = false;
    KToken name_first = lexer_next(lx, next_pp_kind_out);
    if (!token_is_ident(name_first)) return false;
    out->module_name = parser_scan_qualified_name(lx, name_first, next_out, next_pp_kind_out);
    out->dim_count = out->tag_count = out->type_count = 0;






    if (token_is_ident_named(*next_out, "dim")) {
        KToken first = lexer_next(lx, next_pp_kind_out);
        if (!parser_scan_ident_list(lx, first, out->dims, 8, &out->dim_count, next_out, next_pp_kind_out))
            { *capacity_out = true; return false; }
    }
    if (token_is_ident_named(*next_out, "tags")) {
        KToken first = lexer_next(lx, next_pp_kind_out);
        if (!parser_scan_ident_list(lx, first, out->tags, 8, &out->tag_count, next_out, next_pp_kind_out))
            { *capacity_out = true; return false; }
    }
    if (token_is_ident_named(*next_out, "type")) {
        KToken first = lexer_next(lx, next_pp_kind_out);
        if (!parser_scan_ident_list(lx, first, out->types, 8, &out->type_count, next_out, next_pp_kind_out))
            { *capacity_out = true; return false; }
    }

    if (!token_is_punct(*next_out, ";")) return false;
    *next_out = lexer_next(lx, next_pp_kind_out);
    return true;
}

bool parser_header_import_decl(KLexer *lx, KImportDecl *out,
                   KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken name_first = lexer_next(lx, next_pp_kind_out);
    if (!token_is_ident(name_first)) return false;
    out->module_name = parser_scan_qualified_name(lx, name_first, next_out, next_pp_kind_out);
    out->alias = (keel_slice_char){0};
    out->has_types = false;

    if (token_is_ident_named(*next_out, "as")) {
        out->alias = lexer_next(lx, next_pp_kind_out);
        if (!token_is_ident(out->alias)) return false;
        *next_out = lexer_next(lx, next_pp_kind_out);
    }

    out->swapped = false;
    if (token_is_ident_named(*next_out, "types")) {
        out->has_types = true;
        *next_out = lexer_next(lx, next_pp_kind_out);


        if (!out->alias.len && token_is_ident_named(*next_out, "as")) {
            out->alias = lexer_next(lx, next_pp_kind_out);
            if (!token_is_ident(out->alias)) return false;
            out->swapped = true;
            *next_out = lexer_next(lx, next_pp_kind_out);
        }
    }

    if (!token_is_punct(*next_out, ";")) return false;
    *next_out = lexer_next(lx, next_pp_kind_out);
    return true;
}

bool parser_header_import_c_decl(KLexer *lx, KImportCDecl *out,
                     KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken tok = lexer_next(lx, next_pp_kind_out);

    if (token_is_string(tok)) {
        out->header = tok;
    } else {
        if (!token_is_punct(tok, "<")) return false;
        KToken first = tok;
        KToken last = tok;
        while (!token_is_punct(last, ">")) {
            last = lexer_next(lx, next_pp_kind_out);
            if (!last.len) return false;
        }
        out->header = (keel_slice_char){ .ptr = first.ptr, .len = (size_t)((last.ptr + last.len) - first.ptr) };
    }

    KToken semicolon = lexer_next(lx, next_pp_kind_out);
    if (!token_is_punct(semicolon, ";")) return false;
    *next_out = lexer_next(lx, next_pp_kind_out);
    return true;
}












static keel_slice_char parser_header_spelled(const KAst *a, size_t first, size_t end) {
    if (first >= end) return (keel_slice_char){ 0, NULL };
    KToken lead = keel_buffer_KLexeme_ptr(&a->tokens, first)->token;
    KToken last = keel_buffer_KLexeme_ptr(&a->tokens, end - 1)->token;
    return (keel_slice_char){ (size_t)((last.ptr + last.len) - lead.ptr), lead.ptr };
}








static bool parser_header_inject_types(KSymbolTable *symtab, const KModule *imported, KDiagnosticSink *sink, keel_slice_char at,
                         bool *clash) {
    for (size_t i = 0; i < imported->symbol_count; i++) {
        const KSymbol *sym = &imported->symbols[i];
        if (sym->kind != K_SYM_TYPE && sym->kind != K_SYM_MODIFIER && sym->kind != K_SYM_PROTOCOL &&
            sym->kind != K_SYM_TAGS) continue;


        for (size_t j = 0; j < symtab->len; j++) {
            const KSymbol *old = keel_buffer_KSymbol_ptr(symtab, j);
            if ((old->kind == K_SYM_TYPE || old->kind == K_SYM_MODIFIER || old->kind == K_SYM_PROTOCOL ||
                 old->kind == K_SYM_TAGS) &&
                old->origin && old->origin != imported && k_symtab_same_name(old->name, sym->name)) {
                diag_emit(sink, K_DIAG_DUPLICATE_INJECTED_NAME, at,
                            (KDiagArgs){{ sym->name, imported->name, old->origin->name }});
                *clash = true;
                break;
            }
        }
        if (!k_symtab_insert(symtab, sym->name, sym->kind, sym->arity)) return false;
        (*keel_buffer_KSymbol_ptr(symtab, symtab->len - 1)) = *sym;
    }
    return true;
}


static bool parser_header_resolve_one(KLoader *loader, KSymbolTable *symtab, KDiagnosticSink *sink,
                        keel_slice_char module_name, bool has_types, bool publish,
                        keel_slice_char alias, keel_slice_char at) {
    KModule *imported = NULL;
    KLoadResult result = loader->load(loader->tool, module_name, &imported);

    if (result == K_LOAD_CYCLE) {


        KDiagArgs args = { { module_name } };
        diag_emit(sink, K_DIAG_CIRCULAR_IMPORT, at, args);
        return false;
    }
    if (result == K_LOAD_NOT_FOUND) {
        diag_emit(sink, K_DIAG_MODULE_NOT_FOUND, at, (KDiagArgs){{module_name}});
        return false;
    }
    if (result != K_LOAD_OK && result != K_LOAD_ALREADY) return false;
    if (imported == NULL) return false;

    bool clash = false;
    if (has_types && !parser_header_inject_types(symtab, imported, sink, at, &clash)) return false;
    if (clash) return false;



    if (has_types && !k_symtab_same_name(module_name, (keel_slice_char){ 4, (char *)"keel" })) {
        static char store[32768];
        static size_t used;
        size_t start = used;
        for (size_t i = 0; i < imported->symbol_count; i++) {
            const KSymbol *sym = &imported->symbols[i];
            if (sym->kind != K_SYM_TYPE && sym->kind != K_SYM_MODIFIER && sym->kind != K_SYM_PROTOCOL &&
                sym->kind != K_SYM_TAGS) continue;
            if (used + sym->name.len + 2 >= sizeof store) { used = start; break; }
            if (used > start) { store[used++] = ','; store[used++] = ' '; }
            memcpy(store + used, sym->name.ptr, sym->name.len);
            used += sym->name.len;
        }
        if (used > start)
            diag_emit(sink, K_DIAG_INJECTED_NAMES, at,
                        (KDiagArgs){{ module_name, (keel_slice_char){ used - start, store + start } }});
    }

    if (!k_symtab_insert(symtab, module_name, K_SYM_MODULE, 0)) return false;
    KSymbol *entry = keel_buffer_KSymbol_ptr(symtab, symtab->len - 1);
    entry->origin = imported;
    entry->published_import = publish && !alias.len;
    if (alias.len != 0) {
        if (!k_symtab_insert(symtab, alias, K_SYM_MODULE, 0)) return false;
        entry = keel_buffer_KSymbol_ptr(symtab, symtab->len - 1);
        entry->origin = imported;
        entry->published_import = publish;
    }
    return true;
}






bool parser_header_resolve_imports(const KAst *ast, KLoader *loader, KSymbolTable *symtab,
                        KDiagnosticSink *sink) {
    bool ok = true;




    const KAstNode *mod = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    keel_slice_char self = parser_header_spelled(ast, mod->name_first, mod->name_end);
    static const char prelude_text[] = "keel";
    keel_slice_char prelude = { 4, (char *)prelude_text };
    if (!k_symtab_same_name(self, prelude)) {
        if (!parser_header_resolve_one(loader, symtab, sink, prelude, true, false,
                         (keel_slice_char){ 0, NULL }, self))
            ok = false;
    }

    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind != K_AST_IMPORT) continue;
        keel_slice_char name = parser_header_spelled(ast, n->name_first, n->name_end);
        keel_slice_char alias = n->alias != (size_t)-1
            ? keel_buffer_KLexeme_ptr(&ast->tokens, n->alias)->token
            : (keel_slice_char){ 0, NULL };
        KToken at = keel_buffer_KLexeme_ptr(&ast->tokens, n->anchor)->token;
        if (n->clause_swapped) {
            diag_emit(sink, K_DIAG_IMPORT_CLAUSE_ORDER, at, (KDiagArgs){{ name, alias }});
            ok = false;
        }


        if (alias.len) {
            keel_slice_char other = {0};
            if (k_symtab_same_name(alias, prelude)) other = prelude;
            for (size_t j = 0; j < ast->nodes.len && !other.len; j++) {
                const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, j);
                if (m->kind != K_AST_IMPORT || j == i) continue;
                keel_slice_char mname = parser_header_spelled(ast, m->name_first, m->name_end);
                keel_slice_char malias = m->alias != (size_t)-1
                    ? keel_buffer_KLexeme_ptr(&ast->tokens, m->alias)->token : (keel_slice_char){0};
                if (k_symtab_same_name(alias, mname) || (j < i && malias.len && k_symtab_same_name(alias, malias)))
                    other = mname;
            }
            if (other.len) {
                diag_emit(sink, K_DIAG_DUPLICATE_ALIAS, alias, (KDiagArgs){{ alias, name, other }});
                ok = false;
            }
        }
        if (!parser_header_resolve_one(loader, symtab, sink, name, n->has_types, n->is_public, alias,
                         keel_buffer_KLexeme_ptr(&ast->tokens, n->anchor)->token))
            ok = false;
    }
    return ok;
}
