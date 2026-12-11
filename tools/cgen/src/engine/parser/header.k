/*
   FILE: header.k
   DESC: Parser: the module header, imports and import_c
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module parser.header;
import_c "engine/ast_types.h";
import_c "engine/loader.h";
import_c "engine/parser/parser_types.h";
import_c <string.h>;
import lexer;
import token;
import diag;
import parser.scan;


/* ---- module_decl ---- */

/* `*capacity_out` is true when a `dim`/`tags`/`type` list has more than the
 * 8 binders `KModuleHeader` stores (an implementation-limit, not a syntax
 * error) — the only reason this returns false past the module's name. */
pub bool module_decl(KLexer *lx, KModuleHeader *out,
                        KToken *next_out, TKPpKind *next_pp_kind_out,
                        bool *capacity_out) {
    *capacity_out = false;
    KToken name_first = lexer.next(lx, next_pp_kind_out);
    if (!token.is_ident(name_first)) return false;
    out->module_name = parser.scan.qualified_name(lx, name_first, next_out, next_pp_kind_out);
    out->dim_count = out->tag_count = out->type_count = 0;

    /* parser_scan_ident_list returns false only when the list has more binders
       than the 8 this header stores — never for a syntax reason (parser/scan.k).
       Checked here (the caller used to ignore it: a list past 8 fell through
       to `malformed or truncated declaration`, naming the wrong problem —
       design/analise-qualidade-codigo-compilador-02.md, B4). */
    if (token.is_ident_named(*next_out, "dim")) {
        KToken first = lexer.next(lx, next_pp_kind_out);
        if (!parser.scan.ident_list(lx, first, out->dims, 8, &out->dim_count, next_out, next_pp_kind_out))
            { *capacity_out = true; return false; }
    }
    if (token.is_ident_named(*next_out, "tags")) {
        KToken first = lexer.next(lx, next_pp_kind_out);
        if (!parser.scan.ident_list(lx, first, out->tags, 8, &out->tag_count, next_out, next_pp_kind_out))
            { *capacity_out = true; return false; }
    }
    if (token.is_ident_named(*next_out, "type")) {
        KToken first = lexer.next(lx, next_pp_kind_out);
        if (!parser.scan.ident_list(lx, first, out->types, 8, &out->type_count, next_out, next_pp_kind_out))
            { *capacity_out = true; return false; }
    }

    if (!token.is_punct(*next_out, ";")) return false;
    *next_out = lexer.next(lx, next_pp_kind_out);
    return true;
}

pub bool import_decl(KLexer *lx, KImportDecl *out,
                   KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken name_first = lexer.next(lx, next_pp_kind_out);
    if (!token.is_ident(name_first)) return false;
    out->module_name = parser.scan.qualified_name(lx, name_first, next_out, next_pp_kind_out);
    out->alias = (keel_slice_char){0};
    out->has_types = false;

    if (token.is_ident_named(*next_out, "as")) {
        out->alias = lexer.next(lx, next_pp_kind_out);
        if (!token.is_ident(out->alias)) return false;
        *next_out = lexer.next(lx, next_pp_kind_out);
    }

    out->swapped = false;
    if (token.is_ident_named(*next_out, "types")) {
        out->has_types = true;
        *next_out = lexer.next(lx, next_pp_kind_out);
        /* `import M types as A;` is the clauses out of order: read it whole,
           and import-clause-order gives the right form */
        if (!out->alias.len && token.is_ident_named(*next_out, "as")) {
            out->alias = lexer.next(lx, next_pp_kind_out);
            if (!token.is_ident(out->alias)) return false;
            out->swapped = true;
            *next_out = lexer.next(lx, next_pp_kind_out);
        }
    }

    if (!token.is_punct(*next_out, ";")) return false;
    *next_out = lexer.next(lx, next_pp_kind_out);
    return true;
}

pub bool import_c_decl(KLexer *lx, KImportCDecl *out,
                     KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken tok = lexer.next(lx, next_pp_kind_out);

    if (token.is_string(tok)) {
        out->header = tok;
    } else {
        if (!token.is_punct(tok, "<")) return false;
        KToken first = tok;
        KToken last = tok;
        while (!token.is_punct(last, ">")) {
            last = lexer.next(lx, next_pp_kind_out);
            if (!last.len) return false;
        }
        out->header = (keel_slice_char){ .ptr = first.ptr, .len = (size_t)((last.ptr + last.len) - first.ptr) };
    }

    KToken semicolon = lexer.next(lx, next_pp_kind_out);
    if (!token.is_punct(semicolon, ";")) return false;
    *next_out = lexer.next(lx, next_pp_kind_out);
    return true;
}

/* ---- resolve_imports ---- */

/* Passage 1's second half (parser-design §3, [P3]): the file's imports,
   resolved into the symbol table before any declaration is collected.
   It has to be before, and not after, because keel's grammar depends on
   the table — `buffer i32 x;` is a keel declaration only once `buffer`
   is known as a modifier of arity 1 (parser-design §1). */

/* The name as written, from the first token of the path to the last:
   `keel.slice` is one slice of the source, dots included, and no
   allocation is needed for it. */
priv keel_slice_char spelled(const KAst *a, size_t first, size_t end) {
    if (first >= end) return (keel_slice_char){ 0, NULL };
    KToken lead = keel_buffer_KLexeme_ptr(&a->tokens, first)->token;
    KToken last = keel_buffer_KLexeme_ptr(&a->tokens, end - 1)->token;
    return (keel_slice_char){ (size_t)((last.ptr + last.len) - lead.ptr), lead.ptr };
}

/* `types` injects the module's type, modifier, protocol and tags-set names
   without a qualifier, and nothing else — keel-spec §4.1 item 6: "Não injeta
   funções, variáveis nem constantes de enum." (a tags set's own name is a
   type name, spec §4.9; the rationale already said `types` injects it nu, and
   the rule text catches up *(desde 0.3.0)*). Arity travels with a
   modifier, because that is what decides how many arguments its uses
   read. */
priv bool inject_types(KSymbolTable *symtab, const KModule *imported, KDiagnosticSink *sink, keel_slice_char at,
                         bool *clash) {
    for (size_t i = 0; i < imported->symbol_count; i++) {
        const KSymbol *sym = &imported->symbols[i];
        if (sym->kind != K_SYM_TYPE && sym->kind != K_SYM_MODIFIER && sym->kind != K_SYM_PROTOCOL &&
            sym->kind != K_SYM_TAGS) continue;
        /* two imports with `types` inject the same bare name (keel-spec §4.1):
           one of them is written without `types`, and the name qualified */
        for (size_t j = 0; j < symtab->len; j++) {
            const KSymbol *old = keel_buffer_KSymbol_ptr(symtab, j);
            if ((old->kind == K_SYM_TYPE || old->kind == K_SYM_MODIFIER || old->kind == K_SYM_PROTOCOL ||
                 old->kind == K_SYM_TAGS) &&
                old->origin && old->origin != imported && k_symtab_same_name(old->name, sym->name)) {
                diag.emit(sink, K_DIAG_DUPLICATE_INJECTED_NAME, at,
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

/* One import. `at` is what a diagnostic points at. */
priv bool resolve_one(KLoader *loader, KSymbolTable *symtab, KDiagnosticSink *sink,
                        keel_slice_char module_name, bool has_types, bool publish,
                        keel_slice_char alias, keel_slice_char at) {
    KModule *imported = NULL;
    KLoadResult result = loader->load(loader->tool, module_name, &imported);

    if (result == K_LOAD_CYCLE) {
        /* the chain comes from the tool's load stack, the position from
           here — neither half has both (cgen-tool §3.1) */
        KDiagArgs args = { { module_name } };
        diag.emit(sink, K_DIAG_CIRCULAR_IMPORT, at, args);
        return false;
    }
    if (result == K_LOAD_NOT_FOUND) {
        diag.emit(sink, K_DIAG_MODULE_NOT_FOUND, at, (KDiagArgs){{module_name}});
        return false;
    }
    if (result != K_LOAD_OK && result != K_LOAD_ALREADY) return false;
    if (imported == NULL) return false;

    bool clash = false;
    if (has_types && !inject_types(symtab, imported, sink, at, &clash)) return false;
    if (clash) return false;
    /* the names `types` brought, at the import that wrote it (injected-names,
       info: it comes out by default). The prelude's are left out: its import
       is implicit and has no position. */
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
            diag.emit(sink, K_DIAG_INJECTED_NAMES, at,
                        (KDiagArgs){{ module_name, (keel_slice_char){ used - start, store + start } }});
    }
    /* Keep the real qualifier as well as any alias; neither changes origin. */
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

/* Passage 1 (parser-design §3): resolves the file's imports — the
   implicit `import keel types;` first — into `symtab`, by calling back
   through `loader`. Emits `circular-import` at the offending `import`;
   emits module-not-found at the import when no root contains the module.
   Returns false if any import did not resolve. */
pub bool resolve_imports(const KAst *ast, KLoader *loader, KSymbolTable *symtab,
                        KDiagnosticSink *sink) {
    bool ok = true;

    /* keel-spec §4.1: every file has the implicit `import keel types;`,
       which is where `i32` and the other primitive names come from. The
       prelude itself is the one file that does not get it. */
    const KAstNode *mod = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    keel_slice_char self = spelled(ast, mod->name_first, mod->name_end);
    static const char prelude_text[] = "keel";
    keel_slice_char prelude = { 4, (char *)prelude_text };
    if (!k_symtab_same_name(self, prelude)) {
        if (!resolve_one(loader, symtab, sink, prelude, true, false,
                         (keel_slice_char){ 0, NULL }, self))
            ok = false;
    }

    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind != K_AST_IMPORT) continue;
        keel_slice_char name = spelled(ast, n->name_first, n->name_end);
        keel_slice_char alias = n->alias != (size_t)-1
            ? keel_buffer_KLexeme_ptr(&ast->tokens, n->alias)->token
            : (keel_slice_char){ 0, NULL };
        KToken at = keel_buffer_KLexeme_ptr(&ast->tokens, n->anchor)->token;
        if (n->clause_swapped) {
            diag.emit(sink, K_DIAG_IMPORT_CLAUSE_ORDER, at, (KDiagArgs){{ name, alias }});
            ok = false;
        }
        /* an alias is the qualifier of one import only, and never `keel`
           (keel-spec §4.1, duplicate-alias) */
        if (alias.len) {
            keel_slice_char other = {0};
            if (k_symtab_same_name(alias, prelude)) other = prelude;
            for (size_t j = 0; j < ast->nodes.len && !other.len; j++) {
                const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, j);
                if (m->kind != K_AST_IMPORT || j == i) continue;
                keel_slice_char mname = spelled(ast, m->name_first, m->name_end);
                keel_slice_char malias = m->alias != (size_t)-1
                    ? keel_buffer_KLexeme_ptr(&ast->tokens, m->alias)->token : (keel_slice_char){0};
                if (k_symtab_same_name(alias, mname) || (j < i && malias.len && k_symtab_same_name(alias, malias)))
                    other = mname;
            }
            if (other.len) {
                diag.emit(sink, K_DIAG_DUPLICATE_ALIAS, alias, (KDiagArgs){{ alias, name, other }});
                ok = false;
            }
        }
        if (!resolve_one(loader, symtab, sink, name, n->has_types, n->is_public, alias,
                         keel_buffer_KLexeme_ptr(&ast->tokens, n->anchor)->token))
            ok = false;
    }
    return ok;
}
