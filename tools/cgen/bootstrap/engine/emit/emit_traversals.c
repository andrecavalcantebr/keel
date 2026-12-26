/* emit/emit_traversals.c — generated from emit/traversals.k by cgen, C11 profile. */
#include "emit/emit_traversals.h"
#include "emit/emit_common.h"
#include "emit/emit_mangle.h"
#include "emit/emit_shared.h"
#line 1 "emit/traversals.k"










































static bool emit_traversals_word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}


static bool emit_traversals_word_like(const KAst *ast, size_t i) {
    if (i >= ast->tokens.len) return false;
    KToken t = emit_shared_tok(ast, i);
    char c = t.len ? t.ptr[0] : 0;
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}


static size_t emit_traversals_closing(const KAst *ast, size_t open, const char *o, const char *c) {
    size_t depth = 0;
    for (size_t i = open; i < ast->tokens.len; i++) {
        if (emit_traversals_word(ast, i, o)) depth++;
        else if (emit_traversals_word(ast, i, c)) {
            if (--depth == 0) return i;
        }
    }
    return NO_TOKEN;
}



static bool emit_traversals_is_statement_keyword(const KAst *ast, size_t i) {
    static const char *const words[] = { "if", "for", "while", "foreach", "switch", "do", "else" };
    for (size_t k = 0; k < sizeof words / sizeof words[0]; k++)
        if (emit_traversals_word(ast, i, words[k])) return true;
    return false;
}




static bool emit_traversals_analyze(const KAst *ast, size_t kw, emit_traversals_Foreach *f) {
    if (!emit_traversals_word(ast, kw, "foreach") || !emit_traversals_word(ast, kw + 1, "(")) return false;
    size_t close = emit_traversals_closing(ast, kw + 1, "(", ")");
    if (close == NO_TOKEN || close < kw + 6) return false;
    f->type = kw + 2;
    f->binder = kw + 3;
    f->colon = kw + 4;
    f->close = close;
    if (!emit_traversals_word(ast, f->colon, ":") || !emit_traversals_word_like(ast, f->type) || !emit_traversals_word_like(ast, f->binder)) return false;

    size_t dots = NO_TOKEN, count = 0, nest = 0;
    for (size_t i = f->colon + 1; i < close; i++) {
        if (emit_traversals_word(ast, i, "(") || emit_traversals_word(ast, i, "[")) nest++;
        else if (emit_traversals_word(ast, i, ")") || emit_traversals_word(ast, i, "]")) nest--;
        else if (!nest && emit_traversals_word(ast, i, "..")) { dots = i; count++; }
    }
    if (count != 1 || dots == f->colon + 1 || dots + 1 == close) return false;
    f->dots = dots;

    size_t b = close + 1;
    if (b >= ast->tokens.len) return false;
    if (emit_traversals_word(ast, b, "{")) {
        size_t c = emit_traversals_closing(ast, b, "{", "}");
        if (c == NO_TOKEN) return false;
        f->body = b;
        f->last = c;
        f->braced = true;
        return true;
    }
    size_t depth = 0;
    for (size_t i = b; i < ast->tokens.len; i++) {

        if (emit_traversals_word(ast, i, "{") || emit_traversals_word(ast, i, "}") || emit_traversals_is_statement_keyword(ast, i)) return false;
        if (emit_traversals_word(ast, i, "(") || emit_traversals_word(ast, i, "[")) depth++;
        else if (emit_traversals_word(ast, i, ")") || emit_traversals_word(ast, i, "]")) {
            if (depth == 0) return false;
            depth--;
        } else if (depth == 0 && emit_traversals_word(ast, i, ";")) {
            f->body = b;
            f->last = i;
            f->braced = false;
            return true;
        }
    }
    return false;
}

























static bool emit_traversals_read_body(const KAst *ast, size_t close, size_t *body, size_t *last, bool *braced) {
    size_t b = close + 1;
    if (b >= ast->tokens.len) return false;
    if (emit_traversals_word(ast, b, "{")) {
        size_t c = emit_traversals_closing(ast, b, "{", "}");
        if (c == NO_TOKEN) return false;
        *body = b; *last = c; *braced = true;
        return true;
    }
    size_t depth = 0;
    for (size_t i = b; i < ast->tokens.len; i++) {
        if (emit_traversals_word(ast, i, "{") || emit_traversals_word(ast, i, "}") || emit_traversals_is_statement_keyword(ast, i)) return false;
        if (emit_traversals_word(ast, i, "(") || emit_traversals_word(ast, i, "[")) depth++;
        else if (emit_traversals_word(ast, i, ")") || emit_traversals_word(ast, i, "]")) {
            if (depth == 0) return false;
            depth--;
        } else if (depth == 0 && emit_traversals_word(ast, i, ";")) {
            *body = b; *last = i; *braced = false;
            return true;
        }
    }
    return false;
}


static const char *emit_traversals_trav_text(const KAst *ast, size_t off) {
    return k_text_at(&ast->island_text, off);
}


static bool emit_traversals_trav_symbols(const KAst *ast, const KTraversal *tr, const char **sym, size_t *sym_len,
                         const char **vsym, size_t *vsym_len, bool *vdirect) {
    if (tr->container != K_TRAV_TYPED || !tr->sym_len || !tr->verbs_len) return false;
    *sym = emit_traversals_trav_text(ast, tr->sym); *sym_len = tr->sym_len;
    *vsym = emit_traversals_trav_text(ast, tr->verbs); *vsym_len = tr->verbs_len;
    *vdirect = tr->chain;
    return true;
}


static size_t emit_traversals_header_colon(const KAst *ast, size_t open, size_t close) {
    for (size_t i = open + 1; i < close; i++) {
        if (emit_traversals_word(ast, i, "(") || emit_traversals_word(ast, i, "[")) return NO_TOKEN;
        if (emit_traversals_word(ast, i, ":")) return i;
    }
    return NO_TOKEN;
}


static bool emit_traversals_container_of(const KAst *ast, const KTraversal *tr, size_t colon, size_t close, emit_traversals_Over *o) {
    if (!emit_traversals_trav_symbols(ast, tr, &o->sym, &o->sym_len, &o->vsym, &o->vsym_len, &o->vdirect)) return false;
    o->cont = colon + 1;
    o->cont_end = close;
    o->by_pointer = tr->by_pointer;
    o->value_copy = tr->by_value;
    o->is_const = tr->is_const;
    o->ptr_overloaded = tr->ptr_overloaded;
    return o->cont < o->cont_end;
}


static bool emit_traversals_analyze_over(const KAst *ast, const KIsland *is, size_t kw, emit_traversals_Over *o) {
    *o = (emit_traversals_Over){ .walk = emit_traversals_word(ast, kw, "walk") };
    if ((!emit_traversals_word(ast, kw, "foreach") && !o->walk) || !emit_traversals_word(ast, kw + 1, "(")) return false;
    size_t close = emit_traversals_closing(ast, kw + 1, "(", ")");
    if (close == NO_TOKEN) return false;
    size_t comma = NO_TOKEN, colon = emit_traversals_header_colon(ast, kw + 1, close);
    for (size_t i = kw + 2; colon != NO_TOKEN && i < colon && comma == NO_TOKEN; i++) if (emit_traversals_word(ast, i, ",")) comma = i;
    if (comma == NO_TOKEN || comma < kw + 4 || colon < comma + 3) return false;
    o->vtype_a = kw + 2; o->vtype_b = comma - 1; o->value = comma - 1;
    o->itype_a = comma + 1; o->itype_b = colon - 1; o->index = colon - 1;
    o->close = close;
    if (!emit_traversals_word_like(ast, o->value) || !emit_traversals_word_like(ast, o->index)) return false;
    for (size_t i = o->vtype_a; i < o->vtype_b && !o->walk; i++) if (emit_traversals_word(ast, i, "*")) o->ptr_binder = true;
    if (!emit_traversals_read_body(ast, close, &o->body, &o->last, &o->braced)) return false;
    const KTraversal *tr = emit_traversals_traversal(ast, is);
    if (o->walk || tr->container != K_TRAV_UNTYPED) return emit_traversals_container_of(ast, tr, colon, close, o);

    o->cont = colon + 1; o->cont_end = colon + 2;
    if (o->cont_end != close || !emit_traversals_word_like(ast, o->cont)) return false;
    o->arr_var = emit_common_array_dim0(ast, o->cont, &o->dim, &o->dim_len, &o->dim_binder);
    return o->arr_var;
}



static bool emit_traversals_analyze_countable(const KAst *ast, const KIsland *is, size_t kw, emit_traversals_Over *o) {
    *o = (emit_traversals_Over){0};
    if (!emit_traversals_word(ast, kw, "foreach") || !emit_traversals_word(ast, kw + 1, "(")) return false;
    size_t close = emit_traversals_closing(ast, kw + 1, "(", ")");
    size_t colon = close == NO_TOKEN ? NO_TOKEN : emit_traversals_header_colon(ast, kw + 1, close);
    if (colon == NO_TOKEN || colon < kw + 4 || !emit_traversals_word_like(ast, colon - 1)) return false;
    o->itype_a = kw + 2; o->itype_b = colon - 1; o->index = colon - 1;
    for (size_t i = o->itype_a; i < o->itype_b; i++) if (!emit_traversals_word_like(ast, i) && !emit_traversals_word(ast, i, ".")) return false;
    o->close = close;
    return emit_traversals_container_of(ast, emit_traversals_traversal(ast, is), colon, close, o) && emit_traversals_read_body(ast, close, &o->body, &o->last, &o->braced);
}


static const KIsland *emit_traversals_island_at(const KAst *ast, size_t kw) {
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if ((is->kind == K_ISLAND_FOREACH || is->kind == K_ISLAND_WALK) && is->anchor == kw) return is;
    }
    return NULL;
}

static void emit_traversals_put_uint(Emit *e, size_t v) {
    char dig[24];
    size_t n = 0;
    do { dig[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) emit_shared_put_bytes(e, &dig[--n], 1);
}

static void emit_traversals_put_tok(Emit *e, size_t i) { KToken t = emit_shared_tok(e->ast, i); emit_shared_put_bytes(e, t.ptr, t.len); }
static void emit_traversals_put_s(Emit *e, const char *s) { emit_shared_put_bytes(e, s, strlen(s)); }


static const char *emit_traversals_take(Emit *e, size_t *len) {
    char *s = emit_shared_scratch(e, e->n);
    if (!s) { e->n = 0; return NULL; }
    memcpy(s, e->buf, e->n);
    *len = e->n;
    e->n = 0;
    return s;
}


static const char *emit_traversals_array_value(Emit *e, const emit_traversals_Over *o, size_t *vl) {
    const KAst *ast = e->ast;
    e->n = 0;
    emit_shared_put_range(e, o->vtype_a, o->vtype_b);
    if (!emit_traversals_word(ast, o->vtype_b - 1, "*")) emit_traversals_put_s(e, " ");
    emit_traversals_put_tok(e, o->value);
    emit_traversals_put_s(e, o->ptr_binder ? " = &" : " = ");
    emit_shared_put_range(e, o->cont, o->cont + 1);
    emit_traversals_put_s(e, "["); emit_traversals_put_tok(e, o->index); emit_traversals_put_s(e, "];");
    return emit_traversals_take(e, vl);
}


static const char *emit_traversals_container_value(Emit *e, size_t n, const emit_traversals_Over *o, size_t *vl) {
    const KAst *ast = e->ast;
    e->n = 0;
    emit_shared_put_range(e, o->vtype_a, o->vtype_b);
    if (!emit_traversals_word(ast, o->vtype_b - 1, "*")) emit_shared_put_bytes(e, " ", 1);
    emit_traversals_put_tok(e, o->value);
    emit_shared_put_bytes(e, " = ", 3);
    emit_shared_put_bytes(e, o->vsym, o->vsym_len);
    if (o->ptr_binder) {
        emit_shared_put_bytes(e, "_ptr", 4);
        if (o->ptr_overloaded) emit_shared_put_bytes(e, "1", 1);
        emit_shared_put_bytes(e, "(keel__c", 8);
    } else emit_shared_put_bytes(e, "_get(keel__c", 12);
    emit_traversals_put_uint(e, n);
    emit_shared_put_bytes(e, ", ", 2); emit_traversals_put_tok(e, o->index);
    emit_shared_put_bytes(e, ");", 2);
    return emit_traversals_take(e, vl);
}


static bool emit_traversals_touches(const KAst *ast, size_t kw, const emit_traversals_Over *o, size_t a, size_t b) {
    size_t last = emit_shared_tok_end(ast, o->last);
    return (a <= emit_shared_tok_end(ast, o->body) && b > emit_shared_tok_off(ast, kw)) || (last >= a && last < b);
}




static void emit_traversals_push_header(Emit *e, size_t kw, const emit_traversals_Over *o, const char *pre, size_t pl, const char *suf, size_t sl, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t at = emit_shared_tok_off(ast, kw), cont = emit_shared_tok_off(ast, o->cont), close = emit_shared_tok_off(ast, o->close);
    emit_shared_drop_edits(ed, cnt, at, cont);
    emit_shared_drop_edits(ed, cnt, close, close + 1);
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = cont - at, .text = pre, .text_len = pl });
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close, .skip = 1, .text = suf, .text_len = sl });
}



static void emit_traversals_push_body(Emit *e, const emit_traversals_Over *o, const char *val, size_t vl, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t in = o->braced ? emit_shared_tok_end(ast, o->body) : emit_shared_tok_off(ast, o->body);
    const char *open = o->braced ? " " : "{ ";
    if (val || !o->braced) emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = in, .skip = 0, .text = open, .text_len = strlen(open) });
    if (val) emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = in, .skip = 0, .text = val, .text_len = vl });
    if (val && !o->braced) emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = in, .skip = 0, .text = " ", .text_len = 1 });
    const char *close = o->braced ? " }" : " } }";
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, o->last), .skip = 0, .text = close, .text_len = strlen(close) });
}


static void emit_traversals_put_temporary(Emit *e, size_t n, const emit_traversals_Over *o) {
    if (o->is_const && !o->value_copy) emit_traversals_put_s(e, "const ");
    emit_shared_put_bytes(e, o->sym, o->sym_len);
    emit_traversals_put_s(e, o->value_copy ? " keel__c" : " *keel__c"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, " = ");
    if (o->value_copy && o->by_pointer) emit_traversals_put_s(e, "*");
    if (!o->value_copy && !o->by_pointer) emit_traversals_put_s(e, "&");
}




static void emit_traversals_edits_over_array(Emit *e, const emit_traversals_Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t at = emit_shared_tok_off(ast, o->vtype_a - 2), end = emit_shared_tok_end(ast, o->close);
    e->n = 0;
    emit_traversals_put_s(e, "{ for (");
    emit_shared_put_range(e, o->itype_a, o->itype_b);
    emit_traversals_put_s(e, " "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, " = 0; "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, " < ");
    if (o->dim_binder) emit_traversals_put_s(e, "keel__");
    emit_shared_put_bytes(e, o->dim, o->dim_len);
    emit_traversals_put_s(e, "; "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, "++)");
    size_t hl;
    const char *head = emit_traversals_take(e, &hl);
    if (!head) return;
    size_t vl;
    const char *val = emit_traversals_array_value(e, o, &vl);
    if (!val) return;
    emit_shared_drop_edits(ed, cnt, at, end);
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = end - at, .text = head, .text_len = hl });
    emit_traversals_push_body(e, o, val, vl, a, b, ed, cnt);
}




static void emit_traversals_edits_over(Emit *e, size_t n, size_t kw, const emit_traversals_Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    if (emit_shared_declared_at(e, o->value) || emit_shared_declared_at(e, o->index)) { e->ok = false; return; }
    if (o->arr_var) { emit_traversals_edits_over_array(e, o, a, b, ed, cnt); return; }
    size_t pl, sl, vl;
    e->n = 0;
    emit_traversals_put_s(e, "{ ");
    emit_traversals_put_temporary(e, n, o);
    const char *pre = emit_traversals_take(e, &pl);
    if (!pre) return;
    emit_traversals_put_s(e, "; size_t keel__n"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, " = "); emit_shared_put_bytes(e, o->vsym, o->vsym_len);
    emit_traversals_put_s(e, "_length(keel__c"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, "); for ("); emit_shared_put_range(e, o->itype_a, o->itype_b);
    emit_traversals_put_s(e, " "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, " = 0; "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, " < keel__n"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, "; "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, "++)");
    const char *suf = emit_traversals_take(e, &sl);
    const char *val = suf ? emit_traversals_container_value(e, n, o, &vl) : NULL;
    if (!val) return;
    emit_traversals_push_header(e, kw, o, pre, pl, suf, sl, a, b, ed, cnt);
    emit_traversals_push_body(e, o, val, vl, a, b, ed, cnt);
}



static bool emit_traversals_verb_symbol(Emit *e, const char *sym, size_t sym_len, bool direct, const char *verb, char *out, size_t cap, size_t *len) {
    const KAst *ast = e->ast;
    size_t vl = strlen(verb);
    if (direct) {
        if (sym_len + 1 + vl > cap) return false;
        memcpy(out, sym, sym_len); out[sym_len] = '_'; memcpy(out + sym_len + 1, verb, vl);
        *len = sym_len + 1 + vl;
        return true;
    }
    for (size_t c = 0; c < ast->closure.len; c++) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, c);
        if (k->kind != K_CLOSURE_INSTANCE || k->symbol_len != sym_len || memcmp(k->symbol, sym, sym_len) != 0) continue;
        if (sym_len + 1 + vl > cap) return false;
        memcpy(out, sym, sym_len); out[sym_len] = '_'; memcpy(out + sym_len + 1, verb, vl);
        *len = sym_len + 1 + vl;
        return true;
    }
    for (size_t n = 0; n < ast->nodes.len; n++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, n);
        if (d->kind != K_AST_FUNCTION || d->name_first >= d->name_end) continue;
        KToken t = emit_shared_tok(ast, d->name_first);
        if (t.len != vl || memcmp(t.ptr, verb, vl) != 0) continue;
        size_t q = emit_mangle_decl(e->module, (keel_slice_char){ vl, (char *)verb }, false, (keel_slice_char){ cap, out });
        if (q > cap) return false;
        *len = q;
        return true;
    }
    return false;
}


static bool emit_traversals_names_module(const Emit *e, size_t a, size_t b) {
    size_t pos = 0;
    if (b <= a) return false;
    for (size_t i = a; i < b; i++) {
        if ((i - a) % 2 == 1) {
            if (!emit_traversals_word(e->ast, i, ".") || pos >= e->module.len || e->module.ptr[pos] != '.') return false;
            pos++;
            continue;
        }
        KToken t = emit_shared_tok(e->ast, i);
        if (pos + t.len > e->module.len || memcmp(e->module.ptr + pos, t.ptr, t.len) != 0) return false;
        pos += t.len;
    }
    return pos == e->module.len;
}



static const char *emit_traversals_walk_value(Emit *e, size_t n, const emit_traversals_Over *o, const char *next, size_t nl, size_t *vl) {
    const KAst *ast = e->ast;
    e->n = 0;
    emit_shared_put_range(e, o->vtype_a, o->vtype_b);
    if (!emit_traversals_word(ast, o->vtype_b - 1, "*")) emit_traversals_put_s(e, " ");
    emit_traversals_put_tok(e, o->value);
    emit_traversals_put_s(e, " = "); emit_shared_put_bytes(e, next, nl);
    emit_traversals_put_s(e, "(keel__c"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, ", &"); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, ");");
    return emit_traversals_take(e, vl);
}




static void emit_traversals_edits_walk(Emit *e, size_t n, size_t kw, const emit_traversals_Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (emit_shared_declared_at(e, o->value) || emit_shared_declared_at(e, o->index)) { e->ok = false; return; }
    char vb[3][NAME_CAP];
    size_t vl3[3], pl, sl, vl;
    if (!emit_traversals_verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "begin", vb[0], NAME_CAP, &vl3[0]) ||
        !emit_traversals_verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "has_next", vb[1], NAME_CAP, &vl3[1]) ||
        !emit_traversals_verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "next", vb[2], NAME_CAP, &vl3[2])) { e->ok = false; return; }
    e->n = 0;
    emit_traversals_put_s(e, "{   ");
    emit_traversals_put_temporary(e, n, o);
    const char *pre = emit_traversals_take(e, &pl);
    if (!pre) return;
    emit_traversals_put_s(e, "; ");


    KToken nm_tok = {0};
    bool own = false;
    size_t ncnt = o->itype_b - o->itype_a;
    if (ncnt >= 3 && ncnt % 2 == 1 && emit_traversals_names_module(e, o->itype_a, o->itype_b - 2)) {
        own = true;
        nm_tok = emit_shared_tok(ast, o->itype_b - 1);
    } else if (ncnt == 1) {
        KToken ct = emit_shared_tok(ast, o->itype_a);
        size_t dot = ct.len;
        for (size_t q = 0; q < ct.len; q++) if (ct.ptr[q] == '.') dot = q;
        if (dot < ct.len) {
            KToken qual = { .ptr = ct.ptr, .len = dot };
            own = qual.len == e->module.len && memcmp(qual.ptr, e->module.ptr, qual.len) == 0;
            nm_tok = (KToken){ .ptr = ct.ptr + dot + 1, .len = ct.len - dot - 1 };
        }
    }
    if (own) {
        char nm[NAME_CAP];
        size_t q = emit_mangle_decl(e->module, (keel_slice_char){ nm_tok.len, (char *)nm_tok.ptr }, true, (keel_slice_char){ sizeof nm, nm });
        if (q > sizeof nm) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return; }
        emit_shared_put_bytes(e, nm, q);
    } else {
        emit_shared_put_range(e, o->itype_a, o->itype_b);
    }
    emit_traversals_put_s(e, " "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, " = "); emit_shared_put_bytes(e, vb[0], vl3[0]);
    emit_traversals_put_s(e, "(keel__c"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, "); while ("); emit_shared_put_bytes(e, vb[1], vl3[1]);
    emit_traversals_put_s(e, "(keel__c"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, ", &"); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, "))");
    const char *suf = emit_traversals_take(e, &sl);
    const char *val = suf ? emit_traversals_walk_value(e, n, o, vb[2], vl3[2], &vl) : NULL;
    if (!val) return;
    emit_traversals_push_header(e, kw, o, pre, pl, suf, sl, a, b, ed, cnt);
    emit_traversals_push_body(e, o, val, vl, a, b, ed, cnt);
}


static void emit_traversals_put_bound(Emit *e, size_t n, const emit_traversals_Over *o, const char *verb, size_t len) {
    emit_shared_put_bytes(e, verb, len);
    emit_traversals_put_s(e, "(");
    if (o->cont_end == o->cont + 1) {
        emit_traversals_put_s(e, o->value_copy ? (o->by_pointer ? "*" : "") : o->by_pointer ? "" : "&");
        emit_shared_put_range(e, o->cont, o->cont_end);
    } else { emit_traversals_put_s(e, "keel__c"); emit_traversals_put_uint(e, n); }
    emit_traversals_put_s(e, ")");
}





static void emit_traversals_edits_countable(Emit *e, size_t n, size_t kw, const emit_traversals_Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (emit_shared_declared_at(e, o->index)) { e->ok = false; return; }
    char vf[NAME_CAP], vt[NAME_CAP];
    size_t lf, lt, pl = 0, sl;
    if (!emit_traversals_verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "first", vf, NAME_CAP, &lf) ||
        !emit_traversals_verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "limit", vt, NAME_CAP, &lt)) { e->ok = false; return; }
    bool variable = o->cont_end == o->cont + 1;
    const char *pre = NULL;
    e->n = 0;
    emit_traversals_put_s(e, "{ ");
    if (!variable) {
        emit_traversals_put_temporary(e, n, o);
        pre = emit_traversals_take(e, &pl);
        if (!pre) return;
        emit_traversals_put_s(e, "; ");
    }
    emit_traversals_put_s(e, "size_t keel__f"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, " = "); emit_traversals_put_bound(e, n, o, vf, lf);
    emit_traversals_put_s(e, "; size_t keel__l"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, " = "); emit_traversals_put_bound(e, n, o, vt, lt);
    emit_traversals_put_s(e, "; for (");
    if (o->itype_b == o->itype_a + 1 && emit_traversals_word(ast, o->itype_a, "auto")) emit_traversals_put_s(e, "size_t");
    else emit_shared_put_range(e, o->itype_a, o->itype_b);
    emit_traversals_put_s(e, " "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, " = keel__f"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, "; "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, " < keel__l"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, "; "); emit_traversals_put_tok(e, o->index);
    emit_traversals_put_s(e, "++)");
    const char *suf = emit_traversals_take(e, &sl);
    if (!suf) return;
    if (variable) {
        size_t at = emit_shared_tok_off(ast, kw), end = emit_shared_tok_end(ast, o->close);
        emit_shared_drop_edits(ed, cnt, at, end);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = end - at, .text = suf, .text_len = sl });
    } else emit_traversals_push_header(e, kw, o, pre, pl, suf, sl, a, b, ed, cnt);
    emit_traversals_push_body(e, o, NULL, 0, a, b, ed, cnt);
}

void emit_traversals_edits_foreach(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t kw = fn->body_first; kw < fn->body_end; kw++) {
        if (!emit_traversals_word(ast, kw, "foreach") && !emit_traversals_word(ast, kw, "walk")) continue;
        const KIsland *is = emit_traversals_island_at(ast, kw);
        emit_traversals_Over o;
        bool over = is && emit_traversals_analyze_over(ast, is, kw, &o);
        if (over || (is && emit_traversals_analyze_countable(ast, is, kw, &o))) {
            if (!emit_traversals_touches(ast, kw, &o, a, b)) continue;
            size_t n = emit_shared_capture_ordinal(ast, fn, kw);
            if (!over) emit_traversals_edits_countable(e, n, kw, &o, a, b, ed, cnt);
            else if (o.walk) emit_traversals_edits_walk(e, n, kw, &o, a, b, ed, cnt);
            else emit_traversals_edits_over(e, n, kw, &o, a, b, ed, cnt);
            continue;
        }
        emit_traversals_Foreach f;


        if (!is || (is->kind != K_ISLAND_FOREACH && is->kind != K_ISLAND_WALK) ||
            emit_traversals_traversal(ast, is)->container != K_TRAV_RANGE_LITERAL || !emit_traversals_analyze(ast, kw, &f)) continue;


        if (emit_shared_declared_at(e, f.binder)) { e->ok = false; return; }

        KToken name = emit_shared_tok(ast, f.binder);
        size_t nlen = name.len;


        bool inclusive = token_is_inclusive_dots(emit_shared_tok(ast, f.dots));
        size_t slen = nlen + 5 + (inclusive ? 15 : 0), tlen = nlen + 5 + (inclusive ? 1 : 0);
        char *s = emit_shared_scratch(e, slen);
        if (!s) return;
        s[0] = ';'; s[1] = ' ';
        memcpy(s + 2, name.ptr, nlen);
        memcpy(s + 2 + nlen, " < ", 3);
        if (inclusive) memcpy(s + 5 + nlen, "keel_inclusive(", 15);
        char *t = emit_shared_scratch(e, tlen);
        if (!t) return;
        size_t tp = 0;
        if (inclusive) t[tp++] = ')';
        t[tp++] = ';'; t[tp++] = ' ';
        memcpy(t + tp, name.ptr, nlen);
        memcpy(t + tp + nlen, "++)", 3);


        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, kw),
            .skip = emit_shared_tok(ast, kw).len, .text = "{ for", .text_len = 5 });

        if (emit_traversals_word(ast, f.type, "auto"))
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, f.type),
                .skip = emit_shared_tok(ast, f.type).len, .text = "size_t", .text_len = 6 });

        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, f.colon),
            .skip = 1, .text = "=", .text_len = 1 });

        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, f.dots),
            .skip = emit_shared_tok(ast, f.dots).len, .text = s, .text_len = slen });

        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, f.close),
            .skip = 1, .text = t, .text_len = tlen });
        if (f.braced) {

            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, f.last),
                .skip = 0, .text = " }", .text_len = 2 });
        } else {

            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, f.body),
                .skip = 0, .text = "{ ", .text_len = 2 });
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, f.last),
                .skip = 0, .text = " } }", .text_len = 4 });
        }
    }
}

const KTraversal *emit_traversals_traversal(const KAst *ast, const KIsland *is) {
    return keel_buffer_KTraversal_ptr(&ast->traversals, is->trav);
}

bool emit_traversals_handles_foreach(const KAst *ast, const KIsland *is) {
    if (is->kind != K_ISLAND_FOREACH && is->kind != K_ISLAND_WALK) return false;
    if (emit_traversals_traversal(ast, is)->container != K_TRAV_RANGE_LITERAL) {
        emit_traversals_Over o;
        return emit_traversals_analyze_over(ast, is, is->anchor, &o) || emit_traversals_analyze_countable(ast, is, is->anchor, &o);
    }
    emit_traversals_Foreach f;
    return emit_traversals_analyze(ast, is->anchor, &f);
}
