/* emit/emit_generic.c — generated from emit/generic.k by cgen, C11 profile. */
#include "emit/emit_generic.h"
#line 1 "emit/generic.k"




















static KToken emit_generic_tok(const KAst *ast, size_t i) {
    return keel_buffer_KLexeme_ptr(&ast->tokens, i)->token;
}

static bool emit_generic_same_text(KToken a, KToken b) { return a.len == b.len && memcmp(a.ptr, b.ptr, a.len) == 0; }

bool emit_generic_module_is_generic(const KAst *ast) {
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    return m->dim_first != m->dim_end || m->tags_first != m->tags_end || m->type_first != m->type_end;
}


static bool emit_generic_names_binder_or_modifier(const KAst *ast, KToken t) {
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    size_t first[3] = { m->type_first, m->dim_first, m->tags_first };
    size_t end[3] = { m->type_end, m->dim_end, m->tags_end };
    for (int r = 0; r < 3; r++)
        for (size_t j = first[r]; j < end[r]; j++) {
            KToken x = emit_generic_tok(ast, j);
            if (token_is_ident(x) && emit_generic_same_text(x, t)) return true;
        }
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_MODIFIER && n->name_first < n->name_end && emit_generic_same_text(emit_generic_tok(ast, n->name_first), t))
            return true;
    }
    return false;
}





static bool emit_generic_add_generic_name(KToken *names, size_t *count, KToken t) {
    if (!token_is_ident(t)) return true;
    for (size_t i = 0; i < *count; i++)
        if (emit_generic_same_text(names[i], t)) return true;
    if (*count == GENERIC_NAMES_CAP) return false;
    names[(*count)++] = t;
    return true;
}

static bool emit_generic_generic_names(const KAst *ast, KToken *names, size_t *count) {
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    size_t first[3] = { m->type_first, m->dim_first, m->tags_first };
    size_t end[3] = { m->type_end, m->dim_end, m->tags_end };
    *count = 0;
    for (int r = 0; r < 3; r++)
        for (size_t j = first[r]; j < end[r]; j++)
            if (!emit_generic_add_generic_name(names, count, emit_generic_tok(ast, j))) return false;
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_MODIFIER && n->name_first < n->name_end &&
            !emit_generic_add_generic_name(names, count, emit_generic_tok(ast, n->name_first))) return false;
    }
    return true;
}



bool emit_generic_over_protocol(const KAst *ast, const KAstNode *n) {
    if (n->kind != K_AST_FUNCTION || !ast->symbols || n->body_first == (size_t)-1) return false;
    for (size_t i = n->name_first + 1; i < n->body_first; i++) {
        KToken t = emit_generic_tok(ast, i);
        if (!token_is_ident(t)) continue;
        const KSymbol *s = names_resolve_plain(ast->symbols, (keel_slice_char){ t.len, (char *)t.ptr });
        if (s && s->kind == K_SYM_PROTOCOL) return true;
    }
    return false;
}

bool emit_generic_generic_out(const KAst *ast, const KAstNode *n) {
    if (n->is_draft) return false;
    if (emit_generic_over_protocol(ast, n)) return true;
    if (n->kind == K_AST_MODULE || n->kind == K_AST_IMPORT || !emit_generic_module_is_generic(ast)) return false;
    if (n->kind == K_AST_MODIFIER) return true;
    KToken names[GENERIC_NAMES_CAP];
    size_t count = 0;
    bool collected = emit_generic_generic_names(ast, names, &count);
    for (size_t i = n->first; i < n->end; i++) {
        KToken t = emit_generic_tok(ast, i);
        if (!token_is_ident(t)) continue;
        if (!collected) {
            if (emit_generic_names_binder_or_modifier(ast, t)) return true;
            continue;
        }
        for (size_t j = 0; j < count; j++)
            if (emit_generic_same_text(names[j], t)) return true;
    }
    return false;
}

static bool emit_generic_same_slice(KToken t, keel_slice_char s) { return t.len == s.len && memcmp(t.ptr, s.ptr, s.len) == 0; }

bool emit_generic_other_modifier(const Emit *e, const KAstNode *n) {
    if (!e->inst || !e->inst->modifier.len || e->inst->proto_fn.len) return false;
    const KAst *ast = e->ast;
    if (n->kind == K_AST_MODIFIER) return n->name_first < n->name_end && !emit_generic_same_slice(emit_generic_tok(ast, n->name_first), e->inst->modifier);
    if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end) return false;
    size_t end = n->body_first != (size_t)-1 ? n->body_first : n->end;

    for (size_t i = n->first; i < end; i++) {
        if (i == n->name_first) continue;
        KToken t = emit_generic_tok(ast, i);
        if (!token_is_ident(t) || emit_generic_same_slice(t, e->inst->modifier)) continue;
        for (size_t k = 0; k < ast->nodes.len; k++) {
            const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            if (m->kind == K_AST_MODIFIER && m->name_first < m->name_end && emit_generic_same_text(emit_generic_tok(ast, m->name_first), t)) return true;
        }
    }
    return false;
}



bool emit_generic_skip(const Emit *e, const KAstNode *n) {
    if (n->is_draft) return true;
    bool out = emit_generic_generic_out(e->ast, n);

    if (!e->inst) return out;
    if (e->inst->proto_fn.len) {
        if (n->kind != K_AST_FUNCTION || !emit_generic_over_protocol(e->ast, n)) return true;
        KToken t = emit_generic_tok(e->ast, n->name_first);
        return t.len != e->inst->proto_fn.len || memcmp(t.ptr, e->inst->proto_fn.ptr, t.len) != 0;
    }
    if (out && n->kind == K_AST_TYPE && k_em_is_extent(e->ast, n)) return false;
    if (!(out && n->kind == K_AST_FUNCTION && !emit_generic_over_protocol(e->ast, n))) return true;
    if (emit_generic_other_modifier(e, n)) return true;

    KToken name = emit_generic_tok(e->ast, n->name_first);
    size_t arity = k_em_param_count(e->ast, n);
    for (size_t k = 0; k < e->inst->unavailable_count; k++) {
        const KUnavailable *u = &e->inst->unavailable[k];
        if (u->arity == arity && u->verb.len == name.len && memcmp(u->verb.ptr, name.ptr, name.len) == 0) return true;
    }
    return false;
}
