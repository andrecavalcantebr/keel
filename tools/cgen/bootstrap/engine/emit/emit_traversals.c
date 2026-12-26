/* emit/emit_traversals.c — generated from emit/traversals.k by cgen, C11 profile. */
#include "emit/emit_traversals.h"
#include "emit/emit_common.h"
#include "emit/emit_mangle.h"
#include "emit/emit_roles.h"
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

    size_t dots = NO_TOKEN, count = 0;
    for (size_t i = f->colon + 1; i < close; i++)
        if (emit_traversals_word(ast, i, "..")) { dots = i; count++; }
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




static bool emit_traversals_ptr_overloaded_of(const KAst *ast, const char *name, size_t len, bool *known) {
    *known = false;
    if (!ast->symbols || len == 0) return false;
    const KSymbol *s = names_resolve(ast->symbols, (keel_slice_char){ len, (char *)name });
    if (!s || s->kind != K_SYM_MODIFIER || !s->origin || !s->origin->ast) return false;
    *known = true;
    return emit_roles_name_overloaded(s->origin->ast, "ptr", 3);
}



static size_t emit_traversals_written_name(const KAst *ast, size_t at, char *out, size_t cap) {
    KToken t = emit_shared_tok(ast, at);
    if (t.len > cap) return 0;
    memcpy(out, t.ptr, t.len);
    size_t n = t.len;
    if (emit_traversals_word(ast, at + 1, ".") && emit_traversals_word_like(ast, at + 2)) {
        KToken u = emit_shared_tok(ast, at + 2);
        if (n + 1 + u.len > cap) return 0;
        out[n++] = '.';
        memcpy(out + n, u.ptr, u.len);
        n += u.len;
    }
    return n;
}





static bool emit_traversals_analyze_call_over(const KAst *ast, size_t a, size_t close, emit_traversals_Over *o) {
    for (size_t i = a + 2; i < close - 1; i++)
        if (emit_traversals_word(ast, i, "[") || emit_traversals_word(ast, i, "..")) return false;
    const KAstNode *fn = NULL;
    KToken name = emit_shared_tok(ast, a);
    for (size_t k = 0; k < ast->nodes.len && !fn; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end || n->name_first < 2) continue;
        KToken t = emit_shared_tok(ast, n->name_first);
        if (t.len == name.len && memcmp(t.ptr, name.ptr, t.len) == 0) fn = n;
    }
    if (!fn) return false;
    size_t n = fn->name_first;
    if (!emit_traversals_word(ast, n - 1, "*") || emit_traversals_word(ast, n - 2, "*")) return false;
    size_t s = fn->first;
    while (s < n && (emit_traversals_word(ast, s, "pub") || emit_traversals_word(ast, s, "priv") || emit_traversals_word(ast, s, "inline") ||
                     emit_traversals_word(ast, s, "static") || emit_traversals_word(ast, s, "extern"))) s++;
    if (!emit_common_type_island_at(ast, s, &o->sym, &o->sym_len)) return false;
    o->vsym = o->sym; o->vsym_len = o->sym_len; o->vdirect = false;

    o->ptr_overloaded = false;
    if (o->ptr_binder) {
        char nm[128];
        bool known = false;
        size_t nl = emit_traversals_written_name(ast, s, nm, sizeof nm);
        o->ptr_overloaded = nl && emit_traversals_ptr_overloaded_of(ast, nm, nl, &known);
        if (!known) return false;
    }
    o->cont = a;
    o->cont_end = close;
    o->arr_var = false;
    o->by_pointer = true;
    o->value_copy = false;
    return true;
}


static const char *emit_traversals_trav_text(const KAst *ast, size_t off) {
    return k_text_at(&ast->island_text, off);
}


static bool emit_traversals_trav_type_is(const KAst *ast, const KTraversal *tr, const char *name) {
    size_t n = strlen(name);
    return tr->container == K_TRAV_TYPED && tr->type_len == n && memcmp(emit_traversals_trav_text(ast, tr->type), name, n) == 0;
}


static bool emit_traversals_trav_symbols(const KAst *ast, const KTraversal *tr, const char **sym, size_t *sym_len,
                         const char **vsym, size_t *vsym_len, bool *vdirect) {
    if (tr->container != K_TRAV_TYPED || !tr->sym_len || !tr->verbs_len) return false;
    *sym = emit_traversals_trav_text(ast, tr->sym); *sym_len = tr->sym_len;
    *vsym = emit_traversals_trav_text(ast, tr->verbs); *vsym_len = tr->verbs_len;
    *vdirect = tr->chain;
    return true;
}



static bool emit_traversals_analyze_over(const KAst *ast, const KIsland *is, size_t kw, const KAstNode *fn, emit_traversals_Over *o) {
    o->walk = emit_traversals_word(ast, kw, "walk");
    if ((!emit_traversals_word(ast, kw, "foreach") && !o->walk) || !emit_traversals_word(ast, kw + 1, "(")) return false;
    size_t close = emit_traversals_closing(ast, kw + 1, "(", ")");
    if (close == NO_TOKEN) return false;
    size_t comma = NO_TOKEN, colon = NO_TOKEN;
    for (size_t i = kw + 2; i < close; i++) {
        if (emit_traversals_word(ast, i, ",") && comma == NO_TOKEN) comma = i;
        else if (emit_traversals_word(ast, i, ":")) colon = i;
        else if (emit_traversals_word(ast, i, "..") || (colon == NO_TOKEN && (emit_traversals_word(ast, i, "(") || emit_traversals_word(ast, i, "[")))) return false;
    }
    bool call = colon != NO_TOKEN && emit_traversals_word_like(ast, colon + 1) && emit_traversals_word(ast, colon + 2, "(") &&
                emit_traversals_closing(ast, colon + 2, "(", ")") == close - 1;
    if (comma == NO_TOKEN || colon == NO_TOKEN || comma < kw + 4 || colon < comma + 3 || (colon + 2 != close && !call)) return false;
    o->vtype_a = kw + 2; o->vtype_b = comma - 1; o->value = comma - 1;
    o->itype_a = comma + 1; o->itype_b = colon - 1; o->index = colon - 1;
    o->cont = colon + 1;
    o->cont_end = o->cont + 1;
    o->close = close;
    if (!emit_traversals_word_like(ast, o->value) || !emit_traversals_word_like(ast, o->index) || !emit_traversals_word_like(ast, o->cont)) return false;
    o->ptr_binder = false;
    o->is_const = false;
    o->ptr_overloaded = false;
    for (size_t i = o->vtype_a; i < o->vtype_b && !o->walk; i++) if (emit_traversals_word(ast, i, "*")) o->ptr_binder = true;
    if (!emit_traversals_read_body(ast, close, &o->body, &o->last, &o->braced)) return false;
    if (call) return !o->walk && emit_traversals_analyze_call_over(ast, colon + 1, close, o);
    const KTraversal *tr = emit_traversals_traversal(ast, is);

    o->arr_var = false;
    if (!o->walk && tr->container == K_TRAV_UNTYPED) {
        o->arr_var = emit_common_array_dim0(ast, o->cont, &o->dim, &o->dim_len, &o->dim_binder);
        if (o->arr_var) { o->value_copy = false; o->by_pointer = false; return true; }
        return false;
    }
    if (!emit_traversals_trav_symbols(ast, tr, &o->sym, &o->sym_len, &o->vsym, &o->vsym_len, &o->vdirect)) return false;

    if (o->ptr_binder) {
        const char *tname = emit_traversals_trav_text(ast, tr->type);
        size_t nl = 0;
        while (nl < tr->type_len && tname[nl] != ' ' && tname[nl] != '(') nl++;
        bool known = false;
        o->ptr_overloaded = emit_traversals_ptr_overloaded_of(ast, tname, nl, &known);
        if (!known) return false;
    }

    o->value_copy = emit_traversals_trav_type_is(ast, tr, "range") || emit_common_type_by_value(ast, o->sym, o->sym_len);

    KToken c = emit_shared_tok(ast, o->cont);
    bool found = false;
    for (size_t i = fn->first + 1; i < kw && !found; i++) {
        KToken t = emit_shared_tok(ast, i);
        if (t.len != c.len || memcmp(t.ptr, c.ptr, c.len) != 0) continue;
        o->is_const = emit_common_const_declared(ast, fn->first, i);
        if (emit_traversals_word(ast, i - 1, "*")) { o->by_pointer = true; found = true; }
        else if (emit_traversals_word_like(ast, i - 1) && (emit_traversals_word(ast, i + 1, "=") || emit_traversals_word(ast, i + 1, ";") || emit_traversals_word(ast, i + 1, ",") || emit_traversals_word(ast, i + 1, ")") ||
                                          emit_traversals_word(ast, i + 1, ":"))) {
            o->by_pointer = false; found = true;
        }
    }
    return found && !(o->value_copy && o->by_pointer);
}



static bool emit_traversals_analyze_range_var(const KAst *ast, const KIsland *is, size_t kw, const KAstNode *fn, emit_traversals_RangeVar *r) {
    if (!emit_traversals_word(ast, kw, "foreach") || !emit_traversals_word(ast, kw + 1, "(")) return false;
    r->close = kw + 6;
    if (!emit_traversals_word(ast, r->close, ")") || !emit_traversals_word(ast, kw + 4, ":")) return false;
    if (!emit_traversals_word_like(ast, kw + 2) || !emit_traversals_word_like(ast, kw + 3) || !emit_traversals_word_like(ast, kw + 5)) return false;
    r->type = kw + 2; r->binder = kw + 3; r->colon = kw + 4; r->cont = kw + 5;
    if (!emit_traversals_trav_type_is(ast, emit_traversals_traversal(ast, is), "range")) return false;


    KToken c = emit_shared_tok(ast, r->cont);
    bool found = false;
    r->by_pointer = false;
    for (size_t i = fn->first + 1; i < kw && !found; i++) {
        KToken t = emit_shared_tok(ast, i);
        if (t.len != c.len || memcmp(t.ptr, c.ptr, c.len) != 0) continue;
        if (emit_traversals_word(ast, i - 1, "*")) {
            if (!emit_traversals_word(ast, i - 2, "range")) return false;
            r->by_pointer = true;
            found = true;
            continue;
        }
        if (emit_traversals_word_like(ast, i - 1) && (emit_traversals_word(ast, i + 1, "=") || emit_traversals_word(ast, i + 1, ";") || emit_traversals_word(ast, i + 1, ",") || emit_traversals_word(ast, i + 1, ")")))
            found = true;
    }
    if (!found) return false;
    return emit_traversals_read_body(ast, r->close, &r->body, &r->last, &r->braced);
}














static bool emit_traversals_analyze_countable_var(const KAst *ast, const KIsland *is, size_t kw, const KAstNode *fn, emit_traversals_CountableVar *c) {
    if (!emit_traversals_word(ast, kw, "foreach") || !emit_traversals_word(ast, kw + 1, "(")) return false;
    c->close = kw + 6;
    if (!emit_traversals_word(ast, c->close, ")") || !emit_traversals_word(ast, kw + 4, ":")) return false;
    if (!emit_traversals_word_like(ast, kw + 2) || !emit_traversals_word_like(ast, kw + 3) || !emit_traversals_word_like(ast, kw + 5)) return false;
    c->type = kw + 2; c->binder = kw + 3; c->colon = kw + 4; c->cont = kw + 5;
    const KTraversal *tr = emit_traversals_traversal(ast, is);
    if (emit_traversals_trav_type_is(ast, tr, "range")) return false;
    if (!emit_traversals_trav_symbols(ast, tr, &c->sym, &c->sym_len, &c->vsym, &c->vsym_len, &c->vdirect)) return false;

    KToken t = emit_shared_tok(ast, c->cont);
    bool found = false;
    for (size_t i = fn->first + 1; i < kw && !found; i++) {
        KToken x = emit_shared_tok(ast, i);
        if (x.len != t.len || memcmp(x.ptr, t.ptr, t.len) != 0) continue;
        if (emit_traversals_word(ast, i - 1, "*")) { c->by_pointer = true; found = true; }
        else if (emit_traversals_word_like(ast, i - 1) && (emit_traversals_word(ast, i + 1, "=") || emit_traversals_word(ast, i + 1, ";") || emit_traversals_word(ast, i + 1, ",") || emit_traversals_word(ast, i + 1, ")") ||
                                          emit_traversals_word(ast, i + 1, ":"))) {
            c->by_pointer = false; found = true;
        }
    }
    if (!found) return false;
    return emit_traversals_read_body(ast, c->close, &c->body, &c->last, &c->braced);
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



static void emit_traversals_body_brace_line(Emit *e, size_t n, const emit_traversals_Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (!o->braced) return;
    size_t bo = emit_shared_tok_off(ast, o->body);
    if (bo < a || bo >= b) return;
    size_t vl;
    const char *val = o->arr_var ? emit_traversals_array_value(e, o, &vl) : emit_traversals_container_value(e, n, o, &vl);
    if (!val) return;
    size_t ob = emit_shared_tok_end(ast, o->body);
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = " ", .text_len = 1 });
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = val, .text_len = vl });
}




static void emit_traversals_edits_over_array(Emit *e, size_t n, const emit_traversals_Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    (void)n;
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
    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < at || ed[k].at >= end) ed[j++] = ed[k];
    *cnt = j;
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = end - at, .text = head, .text_len = hl });
    if (o->braced) {
        size_t ob = emit_shared_tok_end(ast, o->body);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = " ", .text_len = 1 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = val, .text_len = vl });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, o->last), .skip = 0, .text = " }", .text_len = 2 });
    } else {
        size_t sb = emit_shared_tok_off(ast, o->body);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = sb, .skip = 0, .text = "{ ", .text_len = 2 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = sb, .skip = 0, .text = val, .text_len = vl });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = sb, .skip = 0, .text = " ", .text_len = 1 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, o->last), .skip = 0, .text = " } }", .text_len = 4 });
    }
}





static void emit_traversals_edits_over(Emit *e, const KAstNode *fn, size_t kw, const emit_traversals_Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t n = emit_shared_capture_ordinal(ast, fn, kw);
    size_t at = emit_shared_tok_off(ast, kw), end = emit_shared_tok_end(ast, o->close);
    if (at < a || at >= b) {
        if (o->braced) emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, o->last), .skip = 0, .text = " }", .text_len = 2 });
        emit_traversals_body_brace_line(e, n, o, a, b, ed, cnt);
        return;
    }
    if (emit_shared_declared_at(e, o->value) || emit_shared_declared_at(e, o->index)) { e->ok = false; return; }
    if (o->arr_var) { emit_traversals_edits_over_array(e, n, o, a, b, ed, cnt); return; }
    e->n = 0;
    emit_shared_put_bytes(e, "{ ", 2);
    if (o->is_const && !o->value_copy) emit_traversals_put_s(e, "const ");
    emit_shared_put_bytes(e, o->sym, o->sym_len);
    if (o->value_copy) emit_shared_put_bytes(e, " keel__c", 8);
    else emit_shared_put_bytes(e, " *keel__c", 9);
    emit_traversals_put_uint(e, n);
    emit_shared_put_bytes(e, " = ", 3);
    if (!o->by_pointer && !o->value_copy) emit_shared_put_bytes(e, "&", 1);
    emit_shared_put_range(e, o->cont, o->cont_end);
    emit_shared_put_bytes(e, "; size_t keel__n", 16); emit_traversals_put_uint(e, n);
    emit_shared_put_bytes(e, " = ", 3);
    emit_shared_put_bytes(e, o->vsym, o->vsym_len);
    emit_shared_put_bytes(e, "_length(keel__c", 15); emit_traversals_put_uint(e, n);
    emit_shared_put_bytes(e, "); for (", 8);
    emit_shared_put_range(e, o->itype_a, o->itype_b);
    emit_shared_put_bytes(e, " ", 1); emit_traversals_put_tok(e, o->index);
    emit_shared_put_bytes(e, " = 0; ", 6); emit_traversals_put_tok(e, o->index);
    emit_shared_put_bytes(e, " < keel__n", 10); emit_traversals_put_uint(e, n);
    emit_shared_put_bytes(e, "; ", 2); emit_traversals_put_tok(e, o->index);
    emit_shared_put_bytes(e, "++)", 3);
    size_t hl;
    const char *head = emit_traversals_take(e, &hl);
    if (!head) return;
    size_t vl;
    const char *val = emit_traversals_container_value(e, n, o, &vl);
    if (!val) return;

    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < at || ed[k].at >= end) ed[j++] = ed[k];
    *cnt = j;
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = end - at, .text = head, .text_len = hl });
    if (o->braced) {

        size_t ob = emit_shared_tok_end(ast, o->body);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = " ", .text_len = 1 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = val, .text_len = vl });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, o->last), .skip = 0, .text = " }", .text_len = 2 });
    } else {
        size_t sb = emit_shared_tok_off(ast, o->body);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = sb, .skip = 0, .text = "{ ", .text_len = 2 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = sb, .skip = 0, .text = val, .text_len = vl });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = sb, .skip = 0, .text = " ", .text_len = 1 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, o->last), .skip = 0, .text = " } }", .text_len = 4 });
    }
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



static void emit_traversals_walk_brace_line(Emit *e, size_t n, const emit_traversals_Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (!o->braced) return;
    size_t bo = emit_shared_tok_off(ast, o->body);
    if (bo < a || bo >= b) return;
    char nx[NAME_CAP];
    size_t nl;
    if (!emit_traversals_verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "next", nx, NAME_CAP, &nl)) return;
    size_t vl;
    const char *val = emit_traversals_walk_value(e, n, o, nx, nl, &vl);
    if (!val) return;
    size_t ob = emit_shared_tok_end(ast, o->body);
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = " ", .text_len = 1 });
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = val, .text_len = vl });
}




static void emit_traversals_edits_walk(Emit *e, const KAstNode *fn, size_t kw, const emit_traversals_Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t n = emit_shared_capture_ordinal(ast, fn, kw);
    size_t at = emit_shared_tok_off(ast, kw), end = emit_shared_tok_end(ast, o->close);
    if (at < a || at >= b) {
        if (o->braced) emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, o->last), .skip = 0, .text = " }", .text_len = 2 });
        emit_traversals_walk_brace_line(e, n, o, a, b, ed, cnt);
        return;
    }
    if (emit_shared_declared_at(e, o->value) || emit_shared_declared_at(e, o->index)) { e->ok = false; return; }
    char vb[3][NAME_CAP];
    size_t vl3[3];
    if (!emit_traversals_verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "begin", vb[0], NAME_CAP, &vl3[0]) ||
        !emit_traversals_verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "has_next", vb[1], NAME_CAP, &vl3[1]) ||
        !emit_traversals_verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "next", vb[2], NAME_CAP, &vl3[2])) { e->ok = false; return; }
    e->n = 0;
    emit_traversals_put_s(e, "{   ");
    if (o->is_const && !o->value_copy) emit_traversals_put_s(e, "const ");
    emit_shared_put_bytes(e, o->sym, o->sym_len);

    emit_traversals_put_s(e, o->value_copy ? " keel__c" : " *keel__c"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, " = ");
    if (!o->by_pointer && !o->value_copy) emit_traversals_put_s(e, "&");
    emit_shared_put_range(e, o->cont, o->cont + 1);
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
    size_t hl;
    const char *head = emit_traversals_take(e, &hl);
    if (!head) return;
    size_t vl;
    const char *val = emit_traversals_walk_value(e, n, o, vb[2], vl3[2], &vl);
    if (!val) return;
    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < at || ed[k].at >= end) ed[j++] = ed[k];
    *cnt = j;
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = end - at, .text = head, .text_len = hl });
    if (o->braced) {
        size_t ob = emit_shared_tok_end(ast, o->body);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = " ", .text_len = 1 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = ob, .skip = 0, .text = val, .text_len = vl });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, o->last), .skip = 0, .text = " }", .text_len = 2 });
    } else {
        size_t sb = emit_shared_tok_off(ast, o->body);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = sb, .skip = 0, .text = "{ ", .text_len = 2 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = sb, .skip = 0, .text = val, .text_len = vl });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = sb, .skip = 0, .text = " ", .text_len = 1 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, o->last), .skip = 0, .text = " } }", .text_len = 4 });
    }
}




static void emit_traversals_edits_range_var(Emit *e, const KAstNode *fn, size_t kw, const emit_traversals_RangeVar *r, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t n = emit_shared_capture_ordinal(ast, fn, kw);
    size_t at = emit_shared_tok_off(ast, kw), end = emit_shared_tok_end(ast, r->close);
    if (at < a || at >= b) {
        if (r->braced) emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, r->last), .skip = 0, .text = " }", .text_len = 2 });
        return;
    }
    if (emit_shared_declared_at(e, r->binder)) { e->ok = false; return; }

    e->n = 0;
    emit_traversals_put_s(e, "{ size_t keel__f"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, " = keel_range_first("); if (r->by_pointer) emit_traversals_put_s(e, "*"); emit_shared_put_range(e, r->cont, r->cont + 1);
    emit_traversals_put_s(e, "); size_t keel__l"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, " = keel_range_limit("); if (r->by_pointer) emit_traversals_put_s(e, "*"); emit_shared_put_range(e, r->cont, r->cont + 1);
    emit_traversals_put_s(e, "); for");
    size_t hl;
    const char *head = emit_traversals_take(e, &hl);
    if (!head) return;

    emit_traversals_put_s(e, "= keel__f"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, "; "); emit_traversals_put_tok(e, r->binder);
    emit_traversals_put_s(e, " < keel__l"); emit_traversals_put_uint(e, n);
    size_t ql;
    const char *range_text = emit_traversals_take(e, &ql);
    if (!range_text) return;

    emit_traversals_put_s(e, "; "); emit_traversals_put_tok(e, r->binder); emit_traversals_put_s(e, "++");
    size_t cl;
    const char *close_text = emit_traversals_take(e, &cl);
    if (!close_text) return;


    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < at || ed[k].at >= end) ed[j++] = ed[k];
    *cnt = j;
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok(ast, kw).len, .text = head, .text_len = hl });

    if (emit_traversals_word(ast, r->type, "auto"))
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, r->type),
            .skip = emit_shared_tok(ast, r->type).len, .text = "size_t", .text_len = 6 });
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, r->colon),
        .skip = emit_shared_tok_end(ast, r->cont) - emit_shared_tok_off(ast, r->colon), .text = range_text, .text_len = ql });
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, r->close),
        .skip = 0, .text = close_text, .text_len = cl });
    if (r->braced) {

        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, r->last),
            .skip = 0, .text = " }", .text_len = 2 });
    } else {

        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, r->body),
            .skip = 0, .text = "{ ", .text_len = 2 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, r->last),
            .skip = 0, .text = " } }", .text_len = 4 });
    }
}





static void emit_traversals_edits_countable_var(Emit *e, const KAstNode *fn, size_t kw, const emit_traversals_CountableVar *c, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t n = emit_shared_capture_ordinal(ast, fn, kw);
    size_t at = emit_shared_tok_off(ast, kw), end = emit_shared_tok_end(ast, c->close);
    if (at < a || at >= b) {
        if (c->braced) emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, c->last), .skip = 0, .text = " }", .text_len = 2 });
        return;
    }
    if (emit_shared_declared_at(e, c->binder)) { e->ok = false; return; }
    char vf[NAME_CAP], vl_[NAME_CAP];
    size_t lf, ll;
    if (!emit_traversals_verb_symbol(e, c->vsym, c->vsym_len, c->vdirect, "first", vf, NAME_CAP, &lf) ||
        !emit_traversals_verb_symbol(e, c->vsym, c->vsym_len, c->vdirect, "limit", vl_, NAME_CAP, &ll)) { e->ok = false; return; }

    e->n = 0;
    emit_traversals_put_s(e, "{ size_t keel__f"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, " = "); emit_shared_put_bytes(e, vf, lf);
    emit_traversals_put_s(e, "("); if (!c->by_pointer) emit_traversals_put_s(e, "&"); emit_shared_put_range(e, c->cont, c->cont + 1);
    emit_traversals_put_s(e, "); size_t keel__l"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, " = "); emit_shared_put_bytes(e, vl_, ll);
    emit_traversals_put_s(e, "("); if (!c->by_pointer) emit_traversals_put_s(e, "&"); emit_shared_put_range(e, c->cont, c->cont + 1);
    emit_traversals_put_s(e, "); for");
    size_t hl;
    const char *head = emit_traversals_take(e, &hl);
    if (!head) return;

    emit_traversals_put_s(e, "= keel__f"); emit_traversals_put_uint(e, n);
    emit_traversals_put_s(e, "; "); emit_traversals_put_tok(e, c->binder);
    emit_traversals_put_s(e, " < keel__l"); emit_traversals_put_uint(e, n);
    size_t ql;
    const char *range_text = emit_traversals_take(e, &ql);
    if (!range_text) return;

    emit_traversals_put_s(e, "; "); emit_traversals_put_tok(e, c->binder); emit_traversals_put_s(e, "++");
    size_t cl;
    const char *close_text = emit_traversals_take(e, &cl);
    if (!close_text) return;


    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < at || ed[k].at >= end) ed[j++] = ed[k];
    *cnt = j;
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok(ast, kw).len, .text = head, .text_len = hl });

    if (emit_traversals_word(ast, c->type, "auto"))
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, c->type),
            .skip = emit_shared_tok(ast, c->type).len, .text = "size_t", .text_len = 6 });
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, c->colon),
        .skip = emit_shared_tok_end(ast, c->cont) - emit_shared_tok_off(ast, c->colon), .text = range_text, .text_len = ql });
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, c->close),
        .skip = 0, .text = close_text, .text_len = cl });
    if (c->braced) {

        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, c->last),
            .skip = 0, .text = " }", .text_len = 2 });
    } else {

        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, c->body),
            .skip = 0, .text = "{ ", .text_len = 2 });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, c->last),
            .skip = 0, .text = " } }", .text_len = 4 });
    }
}

static const KAstNode *emit_traversals_fn_of(const KAst *ast, size_t tok) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->body_first != NO_TOKEN && n->body_end != NO_TOKEN &&
            tok >= n->body_first && tok < n->body_end) return n;
    }
    return NULL;
}

void emit_traversals_edits_foreach(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t kw = fn->body_first; kw < fn->body_end; kw++) {
        if (!emit_traversals_word(ast, kw, "foreach") && !emit_traversals_word(ast, kw, "walk")) continue;
        const KIsland *is = emit_traversals_island_at(ast, kw);
        emit_traversals_Over o;
        if (is && emit_traversals_analyze_over(ast, is, kw, fn, &o)) {
            if (o.walk) emit_traversals_edits_walk(e, fn, kw, &o, a, b, ed, cnt);
            else emit_traversals_edits_over(e, fn, kw, &o, a, b, ed, cnt);
            continue;
        }
        emit_traversals_RangeVar rv;
        if (is && emit_traversals_analyze_range_var(ast, is, kw, fn, &rv)) { emit_traversals_edits_range_var(e, fn, kw, &rv, a, b, ed, cnt); continue; }
        emit_traversals_CountableVar cv;
        if (is && emit_traversals_analyze_countable_var(ast, is, kw, fn, &cv)) { emit_traversals_edits_countable_var(e, fn, kw, &cv, a, b, ed, cnt); continue; }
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
        const KAstNode *fn = emit_traversals_fn_of(ast, is->anchor);
        emit_traversals_Over o;
        emit_traversals_RangeVar rv;
        emit_traversals_CountableVar cv;
        return fn && (emit_traversals_analyze_over(ast, is, is->anchor, fn, &o) ||
                      emit_traversals_analyze_range_var(ast, is, is->anchor, fn, &rv) ||
                      emit_traversals_analyze_countable_var(ast, is, is->anchor, fn, &cv));
    }
    emit_traversals_Foreach f;
    return emit_traversals_analyze(ast, is->anchor, &f);
}
