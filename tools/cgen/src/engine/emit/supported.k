/*
   FILE: supported.k
   DESC: The test of the slice: whether the emitter covers every
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/supported.k — the test of the slice: whether the emitter covers every
 * island and every node of a module (emit_internal.h; backend §4.1, §5). A module it
 * does not cover is K_EMIT_UNSUPPORTED, never a mistranslation. No I/O, no allocation. */
module emit.supported;
import emit.extents;
import_c <string.h>;
import_c "engine/names.h";
import_c "engine/symtab.h";
import emit.arrays;
import emit.core;
import emit.decls;
import emit.elses;
import emit.generic;
import emit.constexpr_block;
import emit.indexing;
import emit.shared;
import emit.subscript;
import emit.defers;
import emit.matches;
import emit.parallels;
import emit.traversals;
import emit.uses;
import_c "engine/emit/emit_types.h";

/* whether island `is` sits inside a declaration that is out (its anchor token) */
priv bool island_out(const KAst *ast, const KIsland *is) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (is->anchor >= n->first && is->anchor < n->end && emit.generic.generic_out(ast, n)) return true;
    }
    return false;
}

/* the refusal of island `is`: its anchor is the site */
priv bool refuse_island(Emit *e, const KIsland *is) {
    emit.shared.refuse(e, is->anchor, emit.shared.take_cap(e));
    return false;
}

/* a construction a file of its own lowers answers for its kind */
priv bool construction_handled(Emit *e, const KIsland *is) {
    const KAst *ast = e->ast;
    return emit.arrays.handles_array(ast, is) || emit.traversals.handles_foreach(ast, is) ||
           emit.indexing.handles_index(ast, is) || emit.constexpr_block.handles_constblock(ast, is) ||
           emit.defers.handles_defer(e, is) || emit.uses.handles_implicit_init(ast, is) || emit.uses.handles_ref(ast, is) ||
           emit.elses.handles_else(ast, is) || emit.subscript.handles_subscript(ast, is) || emit.matches.handles_match(ast, is) ||
           emit.parallels.handles_parallel(e, is) || emit.parallels.handles_worker_exit(ast, is) ||
           is->kind == K_ISLAND_EXTENT || emit.extents.handles_column(ast, is);
}

/* an `array`, or an index of one with a bracket for each index (`v[i][j]`): C has the syntax, and the
 * text as written is right; `v[i, j]` would be C's comma */
priv bool array_is_c(const KAst *ast, const KIsland *is) {
    if (is->kind == K_ISLAND_ARRAY) return true;
    if (is->kind != K_ISLAND_ARRAY_INDEX) return false;
    size_t depth = 0;
    for (size_t i = is->anchor + 1; i < ast->tokens.len; i++) {
        KToken t = emit.shared.tok(ast, i);
        if (emit.shared.text_is(t, "[") || emit.shared.text_is(t, "(") || emit.shared.text_is(t, "{")) depth++;
        else if (emit.shared.text_is(t, "]") || emit.shared.text_is(t, ")") || emit.shared.text_is(t, "}")) {
            if (depth <= 1) return true;
            depth--;
        }
        else if (depth == 1 && emit.shared.text_is(t, ",")) return false;
    }
    return true;
}

/* Whether each construction in the bodies of the instance (e->inst) is one the emitter lowers:
 * the other ones would go to C as written. */
bool instance_constructions(Emit *e) {
    const KAst *ast = e->ast;
    (void)emit.shared.take_cap(e);
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind == K_ISLAND_TYPE || is->kind == K_ISLAND_NAME || is->kind == K_ISLAND_CALL) continue;
        bool ours = false;
        for (size_t k = 0; k < ast->nodes.len && !ours; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            ours = n->kind == K_AST_FUNCTION && n->body_first != SIZE_MAX && is->anchor >= n->body_first && is->anchor < n->end &&
                   !emit.decls.skip(e, n);
        }
        if (ours && !construction_handled(e, is) && !array_is_c(ast, is)) return refuse_island(e, is);
    }
    return true;
}

/* Whether the islands of the module are the ones a rename covers: a type,
 * a name or a call whose detail is `<name>[/arity] → <symbol>` and whose name
 * is declared by this module. Any other island is a construction that needs
 * lowering (backend §5), which the slice does not have. */
priv bool islands_supported(Emit *e) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (island_out(ast, is)) continue;   /* in a declaration of the instance */
        if (is->kind != K_ISLAND_TYPE && is->kind != K_ISLAND_NAME && is->kind != K_ISLAND_CALL) {
            if (construction_handled(e, is)) continue;
            return refuse_island(e, is);
        }
        /* a name another module declares: renamed by its island (uses.k) */
        if (emit.uses.foreign_island(ast, is)) {
            if (!emit.uses.handles_use(ast, is) && !emit.core.handles_core(ast, is)) return refuse_island(e, is);
            continue;
        }
        const char *d = k_text_at(&ast->island_text, is->text);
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
            KToken t = emit.shared.tok(ast, n->name_first);
            declared = t.len == nm && memcmp(t.ptr, d, nm) == 0;
        }
        if (!declared) return refuse_island(e, is);
    }
    return true;
}

/* the refusal of node `n`: its first token is the site */
priv bool refuse_node(Emit *e, const KAstNode *n) {
    emit.shared.refuse(e, n->first, NULL);
    return false;
}

/* Whether the variable `n` has an anonymous struct or union as its type: `priv struct { … } v;`, or the
 * `static const struct { … } v[] = …;` whose node begins at the declarator, right after the `}`. The emitter
 * does not write these (naming the struct with a `typedef` covers the same program), and says so at the
 * declarator (achados 2026-12-11, C). */
priv bool anonymous_aggregate_type(const KAst *ast, const KAstNode *n) {
    for (size_t i = n->first; i + 1 < n->name_first; i++) {
        KToken t = emit.shared.tok(ast, i);
        if ((emit.shared.text_is(t, "struct") || emit.shared.text_is(t, "union")) &&
            emit.shared.text_is(emit.shared.tok(ast, i + 1), "{")) return true;
    }
    if (n->first == 0 || !emit.shared.text_is(emit.shared.tok(ast, n->first - 1), "}")) return false;
    size_t depth = 0;
    for (size_t i = n->first; i-- > 0; ) {
        KToken t = emit.shared.tok(ast, i);
        if (emit.shared.text_is(t, "}")) depth++;
        else if (emit.shared.text_is(t, "{") && --depth == 0) {
            if (i == 0) return false;
            KToken kw = emit.shared.tok(ast, i - 1);
            return emit.shared.text_is(kw, "struct") || emit.shared.text_is(kw, "union");
        }
    }
    return false;
}

/* The declaration shapes shared by ordinary modules and instances. */
bool supported_declaration(const Emit *e, const KAstNode *n, const KAstNode *prev) {
    const KAst *ast = e->ast;
    switch (n->kind) {
    case K_AST_MODULE:
    case K_AST_PROTOCOL:
    case K_AST_IMPORT:
    case K_AST_OPAQUE:
        return true;
    case K_AST_IMPORT_C:
        return emit.decls.handles_import_c(ast, n);
    case K_AST_TYPE:
        return emit.decls.handles_type(ast, n, prev);
    case K_AST_TAGS:
        return emit.decls.handles_tags(ast, n);
    case K_AST_CONSTEXPR:
        return emit.decls.handles_constexpr(ast, n);
    case K_AST_VARIABLE:
        return emit.decls.handles_variable(ast, n);
    case K_AST_EXTERN_C:
        return emit.decls.handles_extern_c(e, n);
    case K_AST_FUNCTION:
        return emit.decls.handles_function(e, n);
    default:
        return false;
    }
}

/* Whether the slice of emit.h covers every node of the module. */
bool supported(Emit *e) {
    (void)emit.shared.take_cap(e);
    const KAst *ast = e->ast;
    if (!islands_supported(e)) return false;
    if (emit_instances_places_instances(ast)) {
        if (!emit_instances_placed_supported(ast)) return false;
        if (emit_instances_only_places(ast)) return true;
        /* it also declares things of its own (§4.9 does not ask for a module that only places):
         * they are checked like any module's, and its `instance` lines carry no C */
    }
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->is_draft) continue;
        if (n->first >= n->end) return refuse_node(e, n);
        if (emit.generic.generic_out(ast, n)) continue;
        if (n->kind == K_AST_INSTANCE) continue;   /* places bodies (emit_instances_placement_bodies), carries no C of its own */
        const KAstNode *prev = i > 0 ? keel_buffer_KAstNode_ptr(&ast->nodes, i - 1) : NULL;
        if (n->kind == K_AST_VARIABLE && anonymous_aggregate_type(ast, n)) {
            emit.shared.refuse(e, n->name_first < n->end ? n->name_first : n->first, "!a variable of an anonymous struct or union type is not a form keel reads; write it inside `priv extern_c { }`, where C passes verbatim, or name the struct with `typedef`");
            return false;
        }
        if (!supported_declaration(e, n, prev)) return refuse_node(e, n);
    }
    return true;
}
