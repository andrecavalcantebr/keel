/* engine/emit/supported.c — the test of the slice: whether the emitter covers every
 * island and every node of a module (emit_internal.h; backend §4.1, §5). A module it
 * does not cover is K_EMIT_UNSUPPORTED, never a mistranslation. No I/O, no allocation. */
#include <string.h>
#include "engine/emit/emit_internal.h"
#include "engine/names.h"
#include "engine/symtab.h"

/* whether island `is` sits inside a declaration that is out (its anchor token) */
static bool island_out(const KAst *ast, const KIsland *is) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (is->anchor >= n->first && is->anchor < n->end && k_em_generic_out(ast, n)) return true;
    }
    return false;
}

/* the refusal of island `is`: its anchor is the site */
static bool refuse_island(Emit *e, const KIsland *is) {
    emit_shared_refuse(e, is->anchor, emit_shared_take_cap(e));
    return false;
}

/* Whether the islands of the module are the ones a rename covers: a type,
 * a name or a call whose detail is `<name>[/arity] → <symbol>` and whose name
 * is declared by this module. Any other island is a construction that needs
 * lowering (backend §5), which the slice does not have. */
static bool islands_supported(Emit *e) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (island_out(ast, is)) continue;   /* in a declaration of the instance */
        if (is->kind != K_ISLAND_TYPE && is->kind != K_ISLAND_NAME && is->kind != K_ISLAND_CALL) {
            /* a construction a file of its own lowers answers for its kind; the
             * rename check below does not apply to it */
            if (k_em_handles_array(ast, is) || k_em_handles_foreach(ast, is) ||
                k_em_handles_index(ast, is) || k_em_handles_constblock(ast, is) ||
                k_em_handles_defer(e, is) || k_em_handles_implicit_init(ast, is) || k_em_handles_ref(ast, is) ||
                k_em_handles_else(ast, is) || k_em_handles_subscript(ast, is) || k_em_handles_match(ast, is) ||
                k_em_handles_parallel(e, is) || k_em_handles_worker_exit(ast, is) ||
                is->kind == K_ISLAND_EXTENT || k_em_handles_column(ast, is)) continue;
            return refuse_island(e, is);
        }
        /* a name another module declares: renamed by its island (uses.c) */
        if (k_em_foreign_island(ast, is)) {
            if (!k_em_handles_use(ast, is) && !k_em_handles_core(ast, is)) return refuse_island(e, is);
            continue;
        }
        const char *d = keel_buffer_char_ptr(&ast->island_text, is->text);
        size_t len = is->text_len, nm = 0;
        while (nm < len && d[nm] != '/' && d[nm] != ' ') nm++;
        bool arrow = false;
        for (size_t k = nm; k + 3 <= len; k++)
            if (memcmp(d + k, "\xE2\x86\x92", 3) == 0) { arrow = true; break; }
        if (!arrow) return refuse_island(e, is);
        bool declared = false;
        for (size_t k = 0; k < ast->nodes.len && !declared; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            if (n->name_first >= n->name_end) continue;
            KToken t = emit_shared_tok(ast, n->name_first);
            declared = t.len == nm && memcmp(t.ptr, d, nm) == 0;
        }
        if (!declared) return refuse_island(e, is);
    }
    return true;
}

/* the refusal of node `n`: its first token is the site */
static bool refuse_node(Emit *e, const KAstNode *n) {
    emit_shared_refuse(e, n->first, NULL);
    return false;
}

/* The declaration shapes shared by ordinary modules and instances. */
bool k_em_supported_declaration(const Emit *e, const KAstNode *n, const KAstNode *prev) {
    const KAst *ast = e->ast;
    switch (n->kind) {
    case K_AST_MODULE:
    case K_AST_PROTOCOL:
    case K_AST_IMPORT:
    case K_AST_OPAQUE:
        return true;
    case K_AST_IMPORT_C:
        return emit_decls_handles_import_c(ast, n);
    case K_AST_TYPE:
        return emit_decls_handles_type(ast, n, prev);
    case K_AST_TAGS:
        return emit_decls_handles_tags(ast, n);
    case K_AST_CONSTEXPR:
        return emit_decls_handles_constexpr(ast, n);
    case K_AST_VARIABLE:
        return emit_decls_handles_variable(ast, n);
    case K_AST_EXTERN_C:
        return emit_decls_handles_extern_c(e, n);
    case K_AST_FUNCTION:
        return emit_decls_handles_function(e, n);
    default:
        return false;
    }
}

/* Whether the slice of emit.h covers every node of the module. */
bool k_em_supported(Emit *e) {
    (void)emit_shared_take_cap(e);
    const KAst *ast = e->ast;
    if (!islands_supported(e)) return false;
    if (k_em_places_instances(ast)) {
        if (!k_em_placed_supported(ast)) return false;
        if (k_em_only_places(ast)) return true;
        /* it also declares things of its own (§4.9 does not ask for a module that only places):
         * they are checked like any module's, and its `instance` lines carry no C */
    }
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->is_draft) continue;
        if (n->first >= n->end) return refuse_node(e, n);
        if (k_em_generic_out(ast, n)) continue;
        if (n->kind == K_AST_INSTANCE) continue;   /* places bodies (k_em_placement_bodies), carries no C of its own */
        const KAstNode *prev = i > 0 ? keel_buffer_KAstNode_ptr(&ast->nodes, i - 1) : NULL;
        if (!k_em_supported_declaration(e, n, prev)) return refuse_node(e, n);
    }
    return true;
}
