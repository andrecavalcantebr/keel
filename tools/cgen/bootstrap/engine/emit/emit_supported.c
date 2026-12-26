/* emit/emit_supported.c — generated from emit/supported.k by cgen, C11 profile. */
#include "emit/emit_supported.h"
#include "emit/emit_arrays.h"
#include "emit/emit_constexpr_block.h"
#include "emit/emit_core.h"
#include "emit/emit_decls.h"
#include "emit/emit_defers.h"
#include "emit/emit_elses.h"
#include "emit/emit_extents.h"
#include "emit/emit_generic.h"
#include "emit/emit_indexing.h"
#include "emit/emit_matches.h"
#include "emit/emit_parallels.h"
#include "emit/emit_shared.h"
#include "emit/emit_subscript.h"
#include "emit/emit_traversals.h"
#include "emit/emit_uses.h"
#line 1 "emit/supported.k"
































static bool emit_supported_island_out(const KAst *ast, const KIsland *is) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (is->anchor >= n->first && is->anchor < n->end && emit_generic_generic_out(ast, n)) return true;
    }
    return false;
}


static bool emit_supported_refuse_island(Emit *e, const KIsland *is) {
    emit_shared_refuse(e, is->anchor, emit_shared_take_cap(e));
    return false;
}


static bool emit_supported_construction_handled(Emit *e, const KIsland *is) {
    const KAst *ast = e->ast;
    return emit_arrays_handles_array(ast, is) || emit_traversals_handles_foreach(ast, is) ||
           emit_indexing_handles_index(ast, is) || emit_constexpr_block_handles_constblock(ast, is) ||
           emit_defers_handles_defer(e, is) || emit_uses_handles_implicit_init(ast, is) || emit_uses_handles_ref(ast, is) ||
           emit_elses_handles_else(ast, is) || emit_subscript_handles_subscript(ast, is) || emit_matches_handles_match(ast, is) ||
           emit_parallels_handles_parallel(e, is) || emit_parallels_handles_worker_exit(ast, is) ||
           is->kind == K_ISLAND_EXTENT || emit_extents_handles_column(ast, is);
}



static bool emit_supported_array_is_c(const KAst *ast, const KIsland *is) {
    if (is->kind == K_ISLAND_ARRAY) return true;
    if (is->kind != K_ISLAND_ARRAY_INDEX) return false;
    size_t depth = 0;
    for (size_t i = is->anchor + 1; i < ast->tokens.len; i++) {
        KToken t = emit_shared_tok(ast, i);
        if (emit_shared_text_is(t, "[") || emit_shared_text_is(t, "(") || emit_shared_text_is(t, "{")) depth++;
        else if (emit_shared_text_is(t, "]") || emit_shared_text_is(t, ")") || emit_shared_text_is(t, "}")) {
            if (depth <= 1) return true;
            depth--;
        }
        else if (depth == 1 && emit_shared_text_is(t, ",")) return false;
    }
    return true;
}



bool emit_supported_instance_constructions(Emit *e) {
    const KAst *ast = e->ast;
    (void)emit_shared_take_cap(e);
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind == K_ISLAND_TYPE || is->kind == K_ISLAND_NAME || is->kind == K_ISLAND_CALL) continue;
        bool ours = false;
        for (size_t k = 0; k < ast->nodes.len && !ours; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            ours = n->kind == K_AST_FUNCTION && n->body_first != SIZE_MAX && is->anchor >= n->body_first && is->anchor < n->end &&
                   !emit_decls_skip(e, n);
        }
        if (ours && !emit_supported_construction_handled(e, is) && !emit_supported_array_is_c(ast, is)) return emit_supported_refuse_island(e, is);
    }
    return true;
}





static bool emit_supported_islands_supported(Emit *e) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (emit_supported_island_out(ast, is)) continue;
        if (is->kind != K_ISLAND_TYPE && is->kind != K_ISLAND_NAME && is->kind != K_ISLAND_CALL) {
            if (emit_supported_construction_handled(e, is)) continue;
            return emit_supported_refuse_island(e, is);
        }

        if (emit_uses_foreign_island(ast, is)) {
            if (!emit_uses_handles_use(ast, is) && !emit_core_handles_core(ast, is)) return emit_supported_refuse_island(e, is);
            continue;
        }
        const char *d = k_text_at(&ast->island_text, is->text);
        size_t len = is->text_len, nm = 0;
        while (nm < len && d[nm] != '/' && d[nm] != ' ') nm++;
        bool arrow = false;
        for (size_t k = nm; k + 3 <= len; k++)
            if (memcmp(d + k, "\xE2\x86\x92", 3) == 0) { arrow = true; break; }
        if (!arrow) return emit_supported_refuse_island(e, is);
        bool declared = false;
        for (size_t k = 0; k < ast->nodes.len && !declared; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            if (n->name_first >= n->name_end) continue;
            KToken t = emit_shared_tok(ast, n->name_first);
            declared = t.len == nm && memcmp(t.ptr, d, nm) == 0;
        }
        if (!declared) return emit_supported_refuse_island(e, is);
    }
    return true;
}


static bool emit_supported_refuse_node(Emit *e, const KAstNode *n) {
    emit_shared_refuse(e, n->first, NULL);
    return false;
}





static bool emit_supported_anonymous_aggregate_type(const KAst *ast, const KAstNode *n) {
    for (size_t i = n->first; i + 1 < n->name_first; i++) {
        KToken t = emit_shared_tok(ast, i);
        if ((emit_shared_text_is(t, "struct") || emit_shared_text_is(t, "union")) &&
            emit_shared_text_is(emit_shared_tok(ast, i + 1), "{")) return true;
    }
    if (n->first == 0 || !emit_shared_text_is(emit_shared_tok(ast, n->first - 1), "}")) return false;
    size_t depth = 0;
    for (size_t i = n->first; i-- > 0; ) {
        KToken t = emit_shared_tok(ast, i);
        if (emit_shared_text_is(t, "}")) depth++;
        else if (emit_shared_text_is(t, "{") && --depth == 0) {
            if (i == 0) return false;
            KToken kw = emit_shared_tok(ast, i - 1);
            return emit_shared_text_is(kw, "struct") || emit_shared_text_is(kw, "union");
        }
    }
    return false;
}


bool emit_supported_supported_declaration(const Emit *e, const KAstNode *n, const KAstNode *prev) {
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


bool emit_supported_supported(Emit *e) {
    (void)emit_shared_take_cap(e);
    const KAst *ast = e->ast;
    if (!emit_supported_islands_supported(e)) return false;
    if (emit_instances_places_instances(ast)) {
        if (!emit_instances_placed_supported(ast)) return false;
        if (emit_instances_only_places(ast)) return true;


    }
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->is_draft) continue;
        if (n->first >= n->end) return emit_supported_refuse_node(e, n);
        if (emit_generic_generic_out(ast, n)) continue;
        if (n->kind == K_AST_INSTANCE) continue;
        const KAstNode *prev = i > 0 ? keel_buffer_KAstNode_ptr(&ast->nodes, i - 1) : NULL;
        if (n->kind == K_AST_VARIABLE && emit_supported_anonymous_aggregate_type(ast, n)) {
            emit_shared_refuse(e, n->name_first < n->end ? n->name_first : n->first, "!a variable of an anonymous struct or union type is not a form keel reads; write it inside `priv extern_c { }`, where C passes verbatim, or name the struct with `typedef`");
            return false;
        }
        if (!emit_supported_supported_declaration(e, n, prev)) return emit_supported_refuse_node(e, n);
    }
    return true;
}
