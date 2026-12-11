/* emit/emit_routine.c — generated from emit/routine.k by cgen, C11 profile. */
#include "emit/emit_routine.h"
#include "emit/emit_shared.h"
#line 1 "emit/routine.k"












































static bool emit_routine_tok_is(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}

static bool emit_routine_ident(const KAst *ast, size_t i) {
    return i < ast->tokens.len && token_is_ident(emit_shared_tok(ast, i));
}


static bool emit_routine_word_or_number(const KAst *ast, size_t i) {
    if (i >= ast->tokens.len) return false;
    KToken t = emit_shared_tok(ast, i);
    if (t.len == 0) return false;
    char c = t.ptr[0];
    return token_is_ident(t) || (c >= '0' && c <= '9');
}


static size_t emit_routine_closer(const KAst *ast, size_t open, size_t limit) {
    int depth = 0;
    for (size_t i = open; i < limit; i++) {
        if (emit_routine_tok_is(ast, i, "{") || emit_routine_tok_is(ast, i, "(") || emit_routine_tok_is(ast, i, "[")) depth++;
        else if (emit_routine_tok_is(ast, i, "}") || emit_routine_tok_is(ast, i, ")") || emit_routine_tok_is(ast, i, "]")) {
            if (--depth == 0) return i;
        }
    }
    return NO_TOKEN;
}


static bool emit_routine_declared_in(const KAst *m, KToken name) {
    for (size_t k = 0; k < m->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&m->nodes, k);
        if (n->name_first >= n->name_end) continue;
        KToken t = emit_shared_tok(m, n->name_first);
        if (t.len == name.len && memcmp(t.ptr, name.ptr, name.len) == 0) return true;
    }
    return false;
}



static const KAst *emit_routine_module_of(const KAst *ast, KToken alias) {
    if (!ast->symbols) return NULL;
    for (size_t i = 0; i < ast->symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(ast->symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin && s->origin->ast &&
            k_symtab_same_name(s->name, (keel_slice_char){ alias.len, (char *)alias.ptr }))
            return s->origin->ast;
    }
    return NULL;
}



static size_t emit_routine_fields_of(const KAst *m, KToken name, emit_routine_Field *out, size_t cap) {
    const KAstNode *mod = NULL;
    for (size_t k = 0; k < m->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&m->nodes, k);
        if (n->kind != K_AST_MODIFIER || n->name_first >= n->name_end) continue;
        KToken t = emit_shared_tok(m, n->name_first);
        if (t.len == name.len && memcmp(t.ptr, name.ptr, name.len) == 0) { mod = n; break; }
    }
    if (!mod || mod->body_first >= mod->body_end) return 0;
    size_t n = 0;

    size_t first = mod->body_first + 1, last = mod->body_end - 1;
    for (size_t i = first; i < last; ) {
        size_t end = i;
        while (end < last && !emit_routine_tok_is(m, end, ";") && !emit_routine_tok_is(m, end, ",")) end++;
        if (end == i) { i++; continue; }


        bool value = true;
        for (size_t j = i; j < end; j++) if (emit_routine_tok_is(m, j, "*")) value = false;
        if (value && end - i == 2 && emit_routine_ident(m, i) && emit_routine_ident(m, end - 1) && !emit_routine_declared_in(m, emit_shared_tok(m, i))) {
            if (n >= cap) return 0;
            out[n++] = (emit_routine_Field){ .name = emit_shared_tok(m, end - 1), .wanted = true };
        }
        i = end + 1;
    }
    return n;
}



static bool emit_routine_instance_at(const KAst *ast, const KIsland *is, const KAst **m, KToken *mod_name) {
    if (is->kind != K_ISLAND_TYPE || !emit_routine_ident(ast, is->anchor)) return false;
    if (!emit_routine_tok_is(ast, is->anchor + 1, ".") || !emit_routine_ident(ast, is->anchor + 2)) return false;
    const KAst *g = emit_routine_module_of(ast, emit_shared_tok(ast, is->anchor));
    if (!g) return false;
    *m = g;
    *mod_name = emit_shared_tok(ast, is->anchor + 2);
    return true;
}





static size_t emit_routine_initializer(const KAst *ast, const KAstNode *n, size_t anchor) {
    for (size_t i = anchor + 3; i < n->end; i++) {
        if (emit_routine_tok_is(ast, i, "=")) return emit_routine_tok_is(ast, i + 1, "{") ? i + 1 : NO_TOKEN;
        if (emit_routine_tok_is(ast, i, "[")) {
            size_t c = emit_routine_closer(ast, i, n->end);
            if (c == NO_TOKEN) return NO_TOKEN;
            i = c;
            continue;
        }
        if (!emit_routine_word_or_number(ast, i) && !emit_routine_tok_is(ast, i, "*")) return NO_TOKEN;
    }
    return NO_TOKEN;
}



static void emit_routine_element_edits(Emit *e, size_t open, size_t close, const emit_routine_Field *f, size_t nf,
                          size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    bool written[MAX_FIELDS] = { false };
    int depth = 0;
    for (size_t i = open; i <= close; i++) {
        if (emit_routine_tok_is(ast, i, "{") || emit_routine_tok_is(ast, i, "(") || emit_routine_tok_is(ast, i, "[")) depth++;
        else if (emit_routine_tok_is(ast, i, "}") || emit_routine_tok_is(ast, i, ")") || emit_routine_tok_is(ast, i, "]")) depth--;
        else if (depth == 1 && emit_routine_tok_is(ast, i, ".") && emit_routine_ident(ast, i + 1)) {
            KToken t = emit_shared_tok(ast, i + 1);
            for (size_t k = 0; k < nf; k++)
                if (f[k].name.len == t.len && memcmp(f[k].name.ptr, t.ptr, t.len) == 0) written[k] = true;
        }
    }
    size_t missing = 0;
    for (size_t k = 0; k < nf; k++) if (!written[k]) missing++;
    if (!missing) return;
    size_t last = close - 1;
    if (last <= open) return;
    size_t at = emit_shared_tok_end(ast, last);
    if (at <= a || at > b) return;

    bool comma = !emit_routine_tok_is(ast, last, ",");
    size_t need = 0;
    for (size_t k = 0; k < nf; k++) if (!written[k]) need += f[k].name.len + 11;
    char *w = emit_shared_scratch(e, need + 1);
    if (!w) return;
    size_t q = 0;
    for (size_t k = 0; k < nf; k++) {
        if (written[k]) continue;
        if (comma) { w[q++] = ','; }
        comma = true;
        w[q++] = ' ';
        w[q++] = '.';
        memcpy(w + q, f[k].name.ptr, f[k].name.len); q += f[k].name.len;
        memcpy(w + q, " = {0}", 6); q += 6;
    }
    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = w, .text_len = q });
}

void emit_routine_edits_routine(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor < n->first || is->anchor >= n->end) continue;
        const KAst *m;
        KToken mod_name;
        if (!emit_routine_instance_at(ast, is, &m, &mod_name)) continue;
        emit_routine_Field f[MAX_FIELDS];
        size_t nf = emit_routine_fields_of(m, mod_name, f, MAX_FIELDS);
        if (!nf) continue;
        size_t open = emit_routine_initializer(ast, n, is->anchor);
        if (open == NO_TOKEN) continue;
        size_t end = emit_routine_closer(ast, open, n->end);
        if (end == NO_TOKEN) continue;

        for (size_t i = open; i <= end; i++) {
            if (!emit_routine_tok_is(ast, i, "{") || !emit_routine_tok_is(ast, i + 1, ".")) continue;
            size_t c = emit_routine_closer(ast, i, end + 1);
            if (c == NO_TOKEN) break;
            emit_routine_element_edits(e, i, c, f, nf, a, b, ed, cnt);
            i = c;
        }
    }
}
