/* emit/emit_core.c — generated from emit/core.k by cgen, C11 profile. */
#include "emit/emit_core.h"
#include "emit/emit_indexing.h"
#include "emit/emit_shared.h"
#line 1 "emit/core.k"

































































static bool emit_core_tok_is(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}

static bool emit_core_ident(const KAst *ast, size_t i) {
    return i < ast->tokens.len && token_is_ident(emit_shared_tok(ast, i));
}


static bool emit_core_is_core_verb(const KAst *ast, const KIsland *is, const char *verb) {
    if (is->kind != K_ISLAND_CALL) return false;
    const char *d = keel_buffer_char_ptr(&ast->island_text, is->text);
    size_t len = is->text_len, arrow = len;
    for (size_t k = 0; k + 3 <= len; k++)
        if (memcmp(d + k, EMIT_ARROW, 3) == 0) { arrow = k; break; }
    if (arrow == len) return false;
    size_t s = arrow + 3;
    while (s < len && d[s] == ' ') s++;
    if (len - s < 4 || memcmp(d + s, "core", 4) != 0) return false;
    size_t v = strlen(verb);
    return arrow > v && memcmp(d, verb, v) == 0 && d[v] == '/';
}


static bool emit_core_decimal_at(const KAst *ast, size_t i, long *v) {
    if (i >= ast->tokens.len) return false;
    KToken t = emit_shared_tok(ast, i);
    if (t.len == 0 || t.len > 9) return false;
    long n = 0;
    for (size_t k = 0; k < t.len; k++) {
        if (t.ptr[k] < '0' || t.ptr[k] > '9') return false;
        n = n * 10 + (t.ptr[k] - '0');
    }
    *v = n;
    return true;
}


static const KAstNode *emit_core_enclosing_fn(const KAst *ast, size_t tok) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->first <= tok && tok < n->end) return n;
    }
    return NULL;
}











static bool emit_core_read_call(const KAst *ast, const KIsland *is, emit_core_Call *c) {
    static const char *const verbs[] = { "keel.length", "keel.capacity", "keel.dim" };
    c->verb = NULL;
    for (size_t k = 0; k < sizeof verbs / sizeof verbs[0] && !c->verb; k++)
        if (emit_core_is_core_verb(ast, is, verbs[k])) c->verb = verbs[k];
    if (!c->verb) return false;
    size_t i = is->anchor;

    if (!emit_core_tok_is(ast, i, "keel") || !emit_core_tok_is(ast, i + 1, ".") || !emit_core_tok_is(ast, i + 2, c->verb + 5)) return false;
    if (!emit_core_tok_is(ast, i + 3, "(") || !emit_core_ident(ast, i + 4)) return false;
    c->open = i + 3;
    c->arg = i + 4;

    size_t q = i + 5;
    if (emit_core_tok_is(ast, q, "->") || emit_core_tok_is(ast, q, ".")) {
        if (!emit_core_ident(ast, q + 1)) return false;
        q += 2;
    }
    if (strcmp(c->verb, "keel.dim") == 0) {
        long k;
        if (!emit_core_tok_is(ast, q, ",") || !emit_core_decimal_at(ast, q + 1, &k) || !emit_core_tok_is(ast, q + 2, ")")) return false;
        c->index = q + 1;
        c->close = q + 2;
    } else {
        if (!emit_core_tok_is(ast, q, ")")) return false;
        c->index = NO_TOKEN;
        c->close = q;
    }
    return true;
}











static bool emit_core_put(emit_core_Plan *p, const char *s, size_t n) {
    if (p->len + n >= TEXT_CAP) return false;
    memcpy(p->text + p->len, s, n);
    p->len += n;
    return true;
}


static bool emit_core_put_number(emit_core_Plan *p, long v) {
    char b[20];
    size_t n = 0;
    do { b[sizeof b - 1 - n++] = (char)('0' + v % 10); v /= 10; } while (v > 0);
    return emit_core_put(p, b + sizeof b - n, n);
}


static bool emit_core_plan(const KAst *ast, const KAstNode *fn, const emit_core_Call *c, emit_core_Plan *p) {
    KArrayRef r;
    if (!emit_indexing_array_of(ast, fn, c->arg, &r)) return false;
    bool in_module = r.arr < fn->first;
    bool param = !in_module && r.arr < fn->body_first;
    bool capacity = strcmp(c->verb, "keel.capacity") == 0;
    bool is_dim_verb = strcmp(c->verb, "keel.dim") == 0;
    p->whole = false;
    p->len = 0;
    p->type_a = p->type_b = 0;
    if (param && !r.binder && capacity) return false;
    if (param && !r.binder && !is_dim_verb) {



        p->whole = true;
        for (size_t k = 0; k < r.ndims; k++) {
            long v;
            if (!emit_indexing_array_dim(ast, fn, &r, k, &v)) return false;
            if (k > 0 && !emit_core_put(p, " * ", 3)) return false;
            if (!emit_core_put_number(p, v)) return false;
        }
        return true;
    }
    if (r.binder) {


        size_t nm = r.dim_end[0] - 1;
        p->whole = true;
        if (is_dim_verb) {
            long k;
            if (!emit_core_decimal_at(ast, c->index, &k) || k >= (long)r.ndims) return false;
            if (k == 0) {
                if (!emit_core_put(p, "keel__", 6) || !emit_core_put(p, emit_shared_tok(ast, nm).ptr, emit_shared_tok(ast, nm).len)) return false;
                return true;
            }
            long v;
            return emit_indexing_array_dim(ast, fn, &r, (size_t)k, &v) && emit_core_put_number(p, v);
        }

        if (r.ndims > 1 && !emit_core_put(p, "(", 1)) return false;
        if (!emit_core_put(p, "keel__", 6) || !emit_core_put(p, emit_shared_tok(ast, nm).ptr, emit_shared_tok(ast, nm).len)) return false;
        for (size_t k = 1; k < r.ndims; k++) {
            long v;
            if (!emit_indexing_array_dim(ast, fn, &r, k, &v) || !emit_core_put(p, " * ", 3) || !emit_core_put_number(p, v)) return false;
        }
        return !(r.ndims > 1 && !emit_core_put(p, ")", 1));
    }
    if (is_dim_verb) {
        long k, v;
        if (!emit_core_decimal_at(ast, c->index, &k) || k >= (long)r.ndims) return false;
        if (!emit_indexing_array_dim(ast, fn, &r, (size_t)k, &v)) return false;
        p->whole = true;
        return emit_core_put_number(p, v);
    }

    if (in_module) {

        for (size_t k = 0; k < r.ndims; k++) {
            long v;
            if (!emit_indexing_array_dim(ast, fn, &r, k, &v)) return false;
        }
    }
    p->type_a = r.arr + 1;
    p->type_b = r.type_b;
    return p->type_b > p->type_a;
}

bool emit_core_handles_core(const KAst *ast, const KIsland *is) {
    const KAstNode *fn = emit_core_enclosing_fn(ast, is->anchor);
    emit_core_Call c;
    emit_core_Plan p;
    return fn && emit_core_read_call(ast, is, &c) && emit_core_plan(ast, fn, &c, &p);
}

void emit_core_edits_core(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor < n->first || is->anchor >= n->end) continue;
        emit_core_Call c;
        emit_core_Plan p;
        if (!emit_core_read_call(ast, is, &c) || !emit_core_plan(ast, n, &c, &p)) continue;
        size_t at = emit_shared_tok_off(ast, is->anchor);
        if (p.whole) {

            if (at < a || at >= b) continue;
            char *w = emit_shared_scratch(e, p.len);
            if (!w) return;
            memcpy(w, p.text, p.len);
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at,
                .skip = emit_shared_tok_end(ast, c.close) - at, .text = w, .text_len = p.len });
            continue;
        }

        if (at >= a && at < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at,
                .skip = emit_shared_tok_end(ast, c.open) - at, .text = "sizeof(", .text_len = 7 });


        at = emit_shared_tok_off(ast, c.close);
        if (at >= a && at < b) {
            size_t after = emit_shared_tok_end(ast, c.close);
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 1, .text = ")/sizeof(", .text_len = 9 });
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TOKS, .at = after, .skip = 0, .tok_a = p.type_a, .tok_b = p.type_b });
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = after, .skip = 0, .text = ")", .text_len = 1 });
        }
    }
}
