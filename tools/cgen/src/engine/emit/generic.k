/*
   FILE: generic.k
   DESC: The partition of a generic module
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/generic.k — the partition of a generic module (emit_internal.h;
 * backend §4.4.1, §5.19; spec §4.3): what the module's own headers write is its
 * share, and an instance writes what names its binders or its modifier. No I/O,
 * no allocation. */
module emit.generic;
import_c <string.h>;
import_c "engine/names.h";
import_c "engine/symtab.h";
import_c "engine/emit/emit_types.h";

/* ---- generic modules (backend §4.4.1) ----
 * A module with binders (`module coll type T;`) writes headers only for what
 * mentions none of its binders and none of its modifiers: that is the
 * module's share, and the rest belongs to the instances (T21). The partition is
 * lexical. A node is out when it is a modifier, or when one of its identifier
 * tokens spells a binder or a modifier name. A module without binders has
 * nothing out. */

/* a copy of emit.shared.tok: generic does not import emit.shared, because shared imports
 * generic (shared.put_mangled asks generic_out), and a cycle of modules is refused */
priv KToken tok(const KAst *ast, size_t i) {
    return keel_buffer_KLexeme_ptr(&ast->tokens, i)->token;
}

priv bool same_text(KToken a, KToken b) { return a.len == b.len && memcmp(a.ptr, b.ptr, a.len) == 0; }

bool module_is_generic(const KAst *ast) {
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    return m->dim_first != m->dim_end || m->tags_first != m->tags_end || m->type_first != m->type_end;
}

/* whether `t` spells one of the module's binders or one of its modifiers */
priv bool names_binder_or_modifier(const KAst *ast, KToken t) {
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    size_t first[3] = { m->type_first, m->dim_first, m->tags_first };
    size_t end[3] = { m->type_end, m->dim_end, m->tags_end };
    for (int r = 0; r < 3; r++)
        for (size_t j = first[r]; j < end[r]; j++) {
            KToken x = tok(ast, j);
            if (token_is_ident(x) && same_text(x, t)) return true;
        }
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_MODIFIER && n->name_first < n->name_end && same_text(tok(ast, n->name_first), t))
            return true;
    }
    return false;
}

/* Most modules have only a few binders and modifiers. Collect their names once
 * per declaration instead of walking every node for each of its identifiers.
 * Large modules use the original lookup, so this stack bound changes no limit. */
#define GENERIC_NAMES_CAP 32
priv bool add_generic_name(KToken *names, size_t *count, KToken t) {
    if (!token_is_ident(t)) return true;
    for (size_t i = 0; i < *count; i++)
        if (same_text(names[i], t)) return true;
    if (*count == GENERIC_NAMES_CAP) return false;
    names[(*count)++] = t;
    return true;
}

priv bool generic_names(const KAst *ast, KToken *names, size_t *count) {
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    size_t first[3] = { m->type_first, m->dim_first, m->tags_first };
    size_t end[3] = { m->type_end, m->dim_end, m->tags_end };
    *count = 0;
    for (int r = 0; r < 3; r++)
        for (size_t j = first[r]; j < end[r]; j++)
            if (!add_generic_name(names, count, tok(ast, j))) return false;
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_MODIFIER && n->name_first < n->name_end &&
            !add_generic_name(names, count, tok(ast, n->name_first))) return false;
    }
    return true;
}

/* whether the declaration `n` of a generic module belongs to the instance */
/* a function with a parameter typed by a protocol (backend §5.19): one instance per concrete type */
bool over_protocol(const KAst *ast, const KAstNode *n) {
    if (n->kind != K_AST_FUNCTION || !ast->symbols || n->body_first == (size_t)-1) return false;
    for (size_t i = n->name_first + 1; i < n->body_first; i++) {
        KToken t = tok(ast, i);
        if (!token_is_ident(t)) continue;
        const KSymbol *s = names_resolve_plain(ast->symbols, (keel_slice_char){ t.len, (char *)t.ptr });
        if (s && s->kind == K_SYM_PROTOCOL) return true;
    }
    return false;
}

bool generic_out(const KAst *ast, const KAstNode *n) {
    if (n->is_draft) return false;
    if (over_protocol(ast, n)) return true;
    if (n->kind == K_AST_MODULE || n->kind == K_AST_IMPORT || !module_is_generic(ast)) return false;
    if (n->kind == K_AST_MODIFIER) return true;
    KToken names[GENERIC_NAMES_CAP];
    size_t count = 0;
    bool collected = generic_names(ast, names, &count);
    for (size_t i = n->first; i < n->end; i++) {
        KToken t = tok(ast, i);
        if (!token_is_ident(t)) continue;
        if (!collected) {
            if (names_binder_or_modifier(ast, t)) return true;
            continue;
        }
        for (size_t j = 0; j < count; j++)
            if (same_text(names[j], t)) return true;
    }
    return false;
}

priv bool same_slice(KToken t, keel_slice_char s) { return t.len == s.len && memcmp(t.ptr, s.ptr, s.len) == 0; }

/* whether `t` names one of the module's modifiers */
bool names_modifier(const KAst *ast, KToken t) {
    if (!token_is_ident(t)) return false;
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (m->kind == K_AST_MODIFIER && m->name_first < m->name_end && same_text(tok(ast, m->name_first), t)) return true;
    }
    return false;
}

/* The modifier a function of a generic module belongs to, as the token that names it; SIZE_MAX
 * when its signature names none. It is the one a call takes the instance from (parser/islands.k):
 * the first parameter whose type is a modifier, then the first that mentions one inside another
 * type, then the return type. A function that names two is written once, in the first one's instance. */
priv size_t owner_modifier(const KAst *ast, const KAstNode *n) {
    size_t end = n->body_first != (size_t)-1 ? n->body_first : n->end;
    size_t depth = 0, nested = SIZE_MAX;
    bool head = true;   /* at the first word of a parameter's type */
    for (size_t i = n->name_first + 2; i < end; i++) {
        KToken t = tok(ast, i);
        if (token_is_punct(t, "(")) depth++;
        else if (token_is_punct(t, ")")) { if (depth == 0) break; depth--; }
        else if (depth == 0 && token_is_punct(t, ",")) { head = true; continue; }
        if (names_modifier(ast, t)) {
            if (head && depth == 0) return i;
            if (nested == SIZE_MAX) nested = i;
        }
        if (!token_is_c_word(t) && parser_decls_token_role(t) == K_ROLE_NONE) head = false;
    }
    if (nested != SIZE_MAX) return nested;
    for (size_t i = n->first; i < n->name_first; i++)
        if (names_modifier(ast, tok(ast, i))) return i;
    return SIZE_MAX;
}

bool other_modifier(const Emit *e, const KAstNode *n) {
    if (!e->inst || !e->inst->modifier.len || e->inst->proto_fn.len) return false;
    const KAst *ast = e->ast;
    if (n->kind == K_AST_MODIFIER) return n->name_first < n->name_end && !same_slice(tok(ast, n->name_first), e->inst->modifier);
    if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end) return false;
    size_t owner = owner_modifier(ast, n);
    return owner != SIZE_MAX && !same_slice(tok(ast, owner), e->inst->modifier);
}

