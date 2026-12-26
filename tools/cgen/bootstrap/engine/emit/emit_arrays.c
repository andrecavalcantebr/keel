/* emit/emit_arrays.c — generated from emit/arrays.k by cgen, C11 profile. */
#include "emit/emit_arrays.h"
#include "emit/emit_shared.h"
#line 1 "emit/arrays.k"








































static bool emit_arrays_tok_is(const KAst *ast, size_t i, const char *s) {
    return emit_shared_text_is(emit_shared_tok(ast, i), s);
}


static bool emit_arrays_tok_is_word(const KAst *ast, size_t i) {
    KToken t = emit_shared_tok(ast, i);
    if (t.len == 0) return false;
    char c = t.ptr[0];
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool emit_arrays_tok_opens(const KAst *ast, size_t i) {
    return emit_arrays_tok_is(ast, i, "[") || emit_arrays_tok_is(ast, i, "(") || emit_arrays_tok_is(ast, i, "{");
}

static bool emit_arrays_tok_closes(const KAst *ast, size_t i) {
    return emit_arrays_tok_is(ast, i, "]") || emit_arrays_tok_is(ast, i, ")") || emit_arrays_tok_is(ast, i, "}");
}


static const KAstNode *emit_arrays_enclosing_fn(const KAst *ast, size_t tok) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if ((n->kind == K_AST_FUNCTION || n->kind == K_AST_VARIABLE || n->kind == K_AST_TYPE || n->kind == K_AST_MODIFIER) &&
            n->first <= tok && tok < n->end) return n;
    }
    return NULL;
}



static size_t emit_arrays_blanks_after(const KAst *ast, size_t i) {
    size_t p = emit_shared_tok_end(ast, i), lim = emit_shared_tok_off(ast, i + 1);
    const char *s = ast->source.ptr;
    while (p < lim && (s[p] == ' ' || s[p] == '\t')) p++;
    return p - emit_shared_tok_end(ast, i);
}



static size_t emit_arrays_after_declarator(const KAst *ast, size_t rbr, size_t lim) {
    if (!emit_arrays_tok_is(ast, rbr + 1, "=")) return rbr + 1;
    int depth = 0;
    for (size_t i = rbr + 2; i < lim; i++) {
        if (emit_arrays_tok_opens(ast, i)) depth++;
        else if (emit_arrays_tok_closes(ast, i)) depth--;
        else if (depth == 0 && (emit_arrays_tok_is(ast, i, ",") || emit_arrays_tok_is(ast, i, ";"))) return i;
    }
    return lim;
}


static size_t emit_arrays_close_of(const KAst *ast, size_t open, size_t lim) {
    int depth = 0;
    for (size_t i = open; i < lim; i++) {
        if (emit_arrays_tok_opens(ast, i)) depth++;
        else if (emit_arrays_tok_closes(ast, i) && --depth == 0) return i;
    }
    return 0;
}



static bool emit_arrays_earlier_at_anchor(const KAst *ast, size_t k) {
    const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
    for (size_t j = 0; j < k; j++) {
        const KIsland *o = keel_buffer_KIsland_ptr(&ast->islands, j);
        if (o->kind == K_ISLAND_ARRAY && o->anchor == is->anchor) return true;
    }
    return false;
}



static bool emit_arrays_array_decl(const KAst *ast, size_t arr, emit_arrays_ArrayDecl *d) {
    if (arr >= ast->tokens.len || !emit_arrays_tok_is(ast, arr, "array")) return false;
    const KAstNode *fn = emit_arrays_enclosing_fn(ast, arr);
    if (!fn) return false;


    size_t lbr = arr + 1;
    for (;; lbr++) {
        if (lbr >= fn->end) return false;
        if (emit_arrays_tok_is(ast, lbr, "[")) break;
        if (emit_arrays_tok_is(ast, lbr, ";") || emit_arrays_tok_is(ast, lbr, ",") || emit_arrays_tok_is(ast, lbr, ")") ||
            emit_arrays_tok_is(ast, lbr, "{") || emit_arrays_tok_is(ast, lbr, "}")) return false;
    }

    size_t rbr = 0;
    int depth = 0;
    for (size_t i = lbr; i < fn->end; i++) {
        if (emit_arrays_tok_opens(ast, i)) depth++;
        else if (emit_arrays_tok_closes(ast, i) && --depth == 0) { rbr = i; break; }
    }
    if (rbr == 0) return false;
    d->arr = arr; d->lbr = lbr; d->rbr = rbr;
    d->param = fn->kind == K_AST_FUNCTION && arr < fn->body_first;
    d->in_function = fn->kind == K_AST_FUNCTION;


    if (rbr == lbr + 1 && d->param) return false;
    d->fn_end = fn->end;

    d->binder = false;
    size_t depth0 = 0;
    for (size_t i = lbr + 1; i < rbr; i++) {
        if (emit_arrays_tok_opens(ast, i)) depth0++;
        else if (emit_arrays_tok_closes(ast, i)) depth0--;
        else if (depth0 == 0 && emit_arrays_tok_is(ast, i, ",")) break;
        if (emit_arrays_tok_is_word(ast, i) && emit_arrays_tok_is_word(ast, i + 1)) d->binder = true;
    }
    if (d->binder) {
        if (!d->param) return false;
        size_t i = lbr + 1;
        while (i < rbr && !emit_arrays_tok_is(ast, i, ",")) i++;
        d->bend = i;
        if (d->bend - lbr < 3) return false;
        for (size_t j = lbr + 1; j < rbr; j++)
            if (j > d->bend && emit_arrays_tok_is_word(ast, j) && emit_arrays_tok_is_word(ast, j + 1)) return false;
    }
    return true;
}



static void emit_arrays_declarator_edits(Emit *e, const emit_arrays_ArrayDecl *d, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t at;


    at = emit_shared_tok_off(ast, d->arr);
    if (at >= a && at < b)
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at,
            .skip = emit_shared_tok(ast, d->arr).len + emit_arrays_blanks_after(ast, d->arr) });

    if (d->binder) {

        size_t from = emit_shared_tok_end(ast, d->lbr), to = emit_shared_tok_off(ast, d->bend);
        bool more = d->bend != d->rbr;
        if (more) to = emit_shared_tok_off(ast, d->bend + 1);
        if (from >= a && from < b) {
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = from, .skip = to - from,
                .text = more ? "][" : "", .text_len = more ? 2 : 0 });
        }
        KToken nm = emit_shared_tok(ast, d->bend - 1);
        size_t ty0 = emit_shared_tok_off(ast, d->lbr + 1), ty1 = emit_shared_tok_end(ast, d->bend - 2);
        size_t n = 2 + (ty1 - ty0) + 1 + 6 + nm.len;
        char *txt = emit_shared_scratch(e, n);
        if (!txt) return;
        size_t w = 0;
        txt[w++] = ','; txt[w++] = ' ';
        memcpy(txt + w, ast->source.ptr + ty0, ty1 - ty0); w += ty1 - ty0;
        txt[w++] = ' ';
        memcpy(txt + w, "keel__", 6); w += 6;
        memcpy(txt + w, nm.ptr, nm.len); w += nm.len;
        size_t last = d->rbr;
        while (last + 1 < d->fn_end && emit_arrays_tok_is(ast, last + 1, "[")) {
            size_t close = emit_arrays_close_of(ast, last + 1, d->fn_end);
            if (!close) break;
            last = close;
        }
        at = emit_shared_tok_end(ast, last);
        if (at >= a && at < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = txt, .text_len = w });

        for (size_t i = last + 1; i < d->fn_end; i++) {
            KToken t = emit_shared_tok(ast, i);
            if (t.len != nm.len || memcmp(t.ptr, nm.ptr, nm.len) != 0) continue;
            if (emit_arrays_tok_is(ast, i - 1, ".") || emit_arrays_tok_is(ast, i - 1, "->")) continue;
            size_t p = emit_shared_tok_off(ast, i);
            if (p < a || p >= b) continue;
            char *r = emit_shared_scratch(e, 6 + nm.len);
            if (!r) return;
            memcpy(r, "keel__", 6); memcpy(r + 6, nm.ptr, nm.len);
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = t.len, .text = r, .text_len = 6 + nm.len });
        }
        return;
    }



    for (size_t lb = d->lbr, rb = d->rbr; ; ) {
        int depth = 0;
        for (size_t i = lb + 1; i < rb; i++) {
            if (emit_arrays_tok_opens(ast, i)) { depth++; continue; }
            if (emit_arrays_tok_closes(ast, i)) { depth--; continue; }
            if (depth != 0 || !emit_arrays_tok_is(ast, i, ",")) continue;
            at = emit_shared_tok_off(ast, i);
            if (at < a || at >= b) continue;
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at,
                .skip = 1 + emit_arrays_blanks_after(ast, i), .text = "][", .text_len = 2 });
        }

        size_t nx = emit_arrays_after_declarator(ast, rb, d->fn_end);
        if (d->param || nx + 3 >= d->fn_end || !emit_arrays_tok_is(ast, nx, ",") ||
            !emit_arrays_tok_is_word(ast, nx + 1) || !emit_arrays_tok_is(ast, nx + 2, "[")) break;
        lb = nx + 2;
        rb = emit_arrays_close_of(ast, lb, d->fn_end);
        if (rb == 0) break;
    }


    at = emit_shared_tok_end(ast, d->lbr);
    if (d->param && at >= a && at < b)
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0,
            .text = "static ", .text_len = 7 });
}

void emit_arrays_edits_array(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->kind != K_ISLAND_ARRAY || is->anchor < fn->first || is->anchor >= fn->end) continue;
        if (emit_arrays_earlier_at_anchor(ast, k)) continue;
        emit_arrays_ArrayDecl d;
        if (emit_arrays_array_decl(ast, is->anchor, &d)) emit_arrays_declarator_edits(e, &d, a, b, ed, cnt);
    }
}



static bool emit_arrays_member_marker(const KAst *ast, const KAstNode *n, size_t i) {
    if (i == n->first) return true;
    return emit_arrays_tok_is(ast, i - 1, "{") || emit_arrays_tok_is(ast, i - 1, ";") || emit_arrays_tok_is(ast, i - 1, "pub") || emit_arrays_tok_is(ast, i - 1, "priv");
}



void emit_arrays_edits_struct_arrays(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t i = n->first; i < n->end; i++) {
        if (!emit_arrays_tok_is(ast, i, "array") || !emit_arrays_member_marker(ast, n, i)) continue;
        emit_arrays_ArrayDecl d;
        if (emit_arrays_array_decl(ast, i, &d) && !d.in_function) emit_arrays_declarator_edits(e, &d, a, b, ed, cnt);
    }
}

bool emit_arrays_supported_struct_arrays(const KAst *ast, const KAstNode *n) {
    for (size_t i = n->first; i < n->end; i++) {
        if (!emit_arrays_tok_is(ast, i, "array") || !emit_arrays_member_marker(ast, n, i)) continue;
        emit_arrays_ArrayDecl d;
        if (!emit_arrays_array_decl(ast, i, &d) || d.in_function) return false;
    }
    return true;
}

bool emit_arrays_handles_array(const KAst *ast, const KIsland *is) {
    emit_arrays_ArrayDecl d;
    return is->kind == K_ISLAND_ARRAY && emit_arrays_array_decl(ast, is->anchor, &d);
}
