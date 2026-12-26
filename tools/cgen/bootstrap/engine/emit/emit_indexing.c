/* emit/emit_indexing.c — generated from emit/indexing.k by cgen, C11 profile. */
#include "emit/emit_indexing.h"
#include "emit/emit_shared.h"
#line 1 "emit/indexing.k"




















































static bool emit_indexing_word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}


static bool emit_indexing_is_word(const KAst *ast, size_t i) {
    if (i >= ast->tokens.len) return false;
    KToken t = emit_shared_tok(ast, i);
    char c = t.len ? t.ptr[0] : 0;
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool emit_indexing_same_text(KToken a, KToken b) {
    return a.len == b.len && memcmp(a.ptr, b.ptr, a.len) == 0;
}

static bool emit_indexing_opens(const KAst *ast, size_t i) {
    return emit_indexing_word(ast, i, "(") || emit_indexing_word(ast, i, "[") || emit_indexing_word(ast, i, "{");
}

static bool emit_indexing_closes(const KAst *ast, size_t i) {
    return emit_indexing_word(ast, i, ")") || emit_indexing_word(ast, i, "]") || emit_indexing_word(ast, i, "}");
}


static size_t emit_indexing_closing_of(const KAst *ast, size_t open, size_t lim) {
    size_t depth = 0;
    for (size_t i = open; i < lim && i < ast->tokens.len; i++) {
        if (emit_indexing_opens(ast, i)) depth++;
        else if (emit_indexing_closes(ast, i) && --depth == 0) return i;
    }
    return NO_TOKEN;
}


static const KAstNode *emit_indexing_enclosing_fn(const KAst *ast, size_t tok) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->first <= tok && tok < n->end) return n;
    }
    return NULL;
}


static size_t emit_indexing_blanks_after(const KAst *ast, size_t i) {
    size_t p = emit_shared_tok_end(ast, i), lim = emit_shared_tok_off(ast, i + 1);
    const char *s = ast->source.ptr;
    while (p < lim && (s[p] == ' ' || s[p] == '\t')) p++;
    return p - emit_shared_tok_end(ast, i);
}


static bool emit_indexing_decimal_token(const KAst *ast, size_t i, long *v) {
    if (i >= ast->tokens.len) return false;
    KToken t = emit_shared_tok(ast, i);
    if (t.len == 0 || t.len > DIGITS_MAX) return false;
    long n = 0;
    for (size_t k = 0; k < t.len; k++) {
        if (t.ptr[k] < '0' || t.ptr[k] > '9') return false;
        n = n * 10 + (t.ptr[k] - '0');
    }
    *v = n;
    return true;
}

static bool emit_indexing_single_decimal(const KAst *ast, emit_indexing_Span s, long *v) {
    return s.end == s.first + 1 && emit_indexing_decimal_token(ast, s.first, v);
}




static bool emit_indexing_split_outer(const KAst *ast, size_t first, size_t end, emit_indexing_Span *out, size_t *n,
                        size_t *commas, size_t *ncommas) {
    size_t st = first, depth = 0;
    *n = 0;
    if (ncommas) *ncommas = 0;
    for (size_t i = first; i <= end; i++) {
        if (i < end) {
            if (emit_indexing_opens(ast, i)) { depth++; continue; }
            if (emit_indexing_closes(ast, i)) {
                if (depth == 0) return false;
                depth--;
                continue;
            }
            if (depth != 0 || !emit_indexing_word(ast, i, ",")) continue;
            if (commas) {
                if (*ncommas >= MAX_RANK) return false;
                commas[(*ncommas)++] = i;
            }
        }
        if (*n >= MAX_RANK || i == st) return false;
        out[(*n)++] = (emit_indexing_Span){ st, i };
        st = i + 1;
    }
    return depth == 0;
}





static bool emit_indexing_read_decl_at(const KAst *ast, const KAstNode *fn, size_t arr, size_t lbr, emit_indexing_Decl *d) {
    if (!emit_indexing_word(ast, arr, "array") || lbr < arr + 3 || !emit_indexing_word(ast, lbr, "[") || !emit_indexing_is_word(ast, lbr - 1))
        return false;
    size_t rbr = emit_indexing_closing_of(ast, lbr, fn->end);
    if (rbr == NO_TOKEN) return false;
    d->arr = arr;
    d->lbr = lbr;
    d->rbr = rbr;
    d->simple = rbr != lbr + 1;
    d->binder = false;
    size_t n = 0;

    if (d->simple && !emit_indexing_split_outer(ast, lbr + 1, rbr, &d->dim[0], &n, NULL, NULL)) d->simple = false;

    for (size_t k = 0; k < n && d->simple; k++)
        for (size_t i = d->dim[k].first; i + 1 < d->dim[k].end; i++)
            if (emit_indexing_is_word(ast, i) && emit_indexing_is_word(ast, i + 1)) {
                if (k == 0 && arr < fn->body_first && i + 2 == d->dim[k].end) d->binder = true;
                else d->simple = false;
            }
    d->ndims = n;
    return true;
}


static bool emit_indexing_read_decl(const KAst *ast, const KAstNode *fn, size_t arr, emit_indexing_Decl *d) {
    if (!emit_indexing_word(ast, arr, "array")) return false;
    size_t lbr = arr + 1;
    for (;; lbr++) {
        if (lbr >= fn->end) return false;
        if (emit_indexing_word(ast, lbr, "[")) break;
        if (emit_indexing_word(ast, lbr, ";") || emit_indexing_word(ast, lbr, ",") || emit_indexing_word(ast, lbr, ")") ||
            emit_indexing_word(ast, lbr, "{") || emit_indexing_word(ast, lbr, "}")) return false;
    }
    return emit_indexing_read_decl_at(ast, fn, arr, lbr, d);
}



static size_t emit_indexing_after_declarator(const KAst *ast, const KAstNode *fn, size_t rbr) {
    if (!emit_indexing_word(ast, rbr + 1, "=")) return rbr + 1;
    size_t depth = 0;
    for (size_t i = rbr + 2; i < fn->end; i++) {
        if (emit_indexing_opens(ast, i)) depth++;
        else if (emit_indexing_closes(ast, i)) depth--;
        else if (depth == 0 && (emit_indexing_word(ast, i, ",") || emit_indexing_word(ast, i, ";"))) return i;
    }
    return fn->end;
}





static bool emit_indexing_declarator_named(const KAst *ast, const KAstNode *fn, size_t arr, size_t name, emit_indexing_Decl *out) {
    emit_indexing_Decl c;
    if (!emit_indexing_read_decl(ast, fn, arr, &c)) return false;
    for (;;) {
        if (emit_indexing_same_text(emit_shared_tok(ast, c.lbr - 1), emit_shared_tok(ast, name))) {
            *out = c;
            return true;
        }
        if (fn->kind == K_AST_FUNCTION && arr < fn->body_first) return false;
        size_t nx = emit_indexing_after_declarator(ast, fn, c.rbr);
        if (!emit_indexing_word(ast, nx, ",") || !emit_indexing_is_word(ast, nx + 1) || !emit_indexing_word(ast, nx + 2, "[")) return false;
        if (!emit_indexing_read_decl_at(ast, fn, arr, nx + 2, &c)) return false;
    }
}



static size_t emit_indexing_name_of_first(const KAst *ast, const KAstNode *fn, size_t arr) {
    size_t i = arr + 1;
    while (i < fn->end && !emit_indexing_word(ast, i, "[")) i++;
    return i > arr + 1 && i < fn->end ? i - 1 : arr + 1;
}



static size_t emit_indexing_use_name(const KAst *ast, size_t anchor) {
    if (anchor + 2 < ast->tokens.len && (emit_indexing_word(ast, anchor + 1, "->") || emit_indexing_word(ast, anchor + 1, ".")) &&
        emit_indexing_is_word(ast, anchor + 2))
        return anchor + 2;
    return anchor;
}


static const KAstNode *emit_indexing_module_type(const KAst *ast, size_t t) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_TYPE && n->name_first < n->name_end && emit_indexing_same_text(emit_shared_tok(ast, n->name_first), emit_shared_tok(ast, t)))
            return n;
    }
    return NULL;
}




static bool emit_indexing_container_type(const KAst *ast, const KAstNode *fn, size_t c, size_t *tt) {
    for (size_t j = c; j > fn->first; ) {
        j--;
        if (j == c || !emit_indexing_is_word(ast, j) || !emit_indexing_same_text(emit_shared_tok(ast, j), emit_shared_tok(ast, c))) continue;
        size_t t = j;
        if (t > fn->first && emit_indexing_word(ast, t - 1, "*")) t--;
        if (t == fn->first || !emit_indexing_is_word(ast, t - 1)) continue;
        t--;
        if (!emit_indexing_word(ast, j + 1, ",") && !emit_indexing_word(ast, j + 1, ")") && !emit_indexing_word(ast, j + 1, "=") && !emit_indexing_word(ast, j + 1, ";"))
            continue;
        if (!emit_indexing_module_type(ast, t)) continue;
        *tt = t;
        return true;
    }
    return false;
}




static bool emit_indexing_field_decl(const KAst *ast, const KAstNode *fn, size_t c, emit_indexing_Decl *out) {
    size_t f = c + 2, tt;
    if (!emit_indexing_container_type(ast, fn, c, &tt)) return false;
    const KAstNode *t = emit_indexing_module_type(ast, tt);
    if (!t) return false;
    bool found = false;
    for (size_t i = t->first; i < t->end && i < ast->tokens.len; i++) {
        if (!emit_indexing_word(ast, i, "array")) continue;
        emit_indexing_Decl d;
        if (!emit_indexing_declarator_named(ast, t, i, f, &d)) continue;
        if (found) return false;
        *out = d;
        found = true;
    }
    return found && out->simple && !out->binder;
}





static bool emit_indexing_find_decl(const KAst *ast, const KAstNode *fn, size_t anchor, emit_indexing_Decl *out) {
    if (emit_indexing_use_name(ast, anchor) != anchor) return emit_indexing_field_decl(ast, fn, anchor, out);
    size_t u = anchor;
    bool found = false;
    size_t best = 0;
    emit_indexing_Decl d;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        size_t arr = is->anchor;
        if (is->kind != K_ISLAND_ARRAY || arr < fn->first || arr >= u) continue;
        if (found && arr < best) continue;
        emit_indexing_Decl c;
        if (!emit_indexing_declarator_named(ast, fn, arr, u, &c)) continue;
        best = arr;
        d = c;
        found = true;
    }
    if (!found) {


        for (size_t k = 0; k < ast->islands.len && !found; k++) {
            const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
            if (is->kind != K_ISLAND_ARRAY) continue;
            for (size_t q = 0; q < ast->nodes.len && !found; q++) {
                const KAstNode *v = keel_buffer_KAstNode_ptr(&ast->nodes, q);
                if (v->kind != K_AST_VARIABLE || is->anchor < v->first || is->anchor >= v->end) continue;
                emit_indexing_Decl c;
                if (!emit_indexing_declarator_named(ast, v, is->anchor, u, &c)) continue;
                d = c;
                found = true;
            }
        }
    }
    if (!found || !d.simple) return false;
    *out = d;
    return true;
}




static int emit_indexing_constexpr_at(const KAst *ast, size_t j, size_t lim, size_t t, long *v) {
    size_t eq = j + 1;
    while (eq < lim && !emit_indexing_word(ast, eq, "=") && !emit_indexing_word(ast, eq, ";")) eq++;
    if (eq >= lim || eq < j + 3 || !emit_indexing_word(ast, eq, "=")) return 0;
    if (!emit_indexing_is_word(ast, eq - 1) || !emit_indexing_same_text(emit_shared_tok(ast, eq - 1), emit_shared_tok(ast, t))) return 0;
    if (emit_indexing_decimal_token(ast, eq + 1, v) && emit_indexing_word(ast, eq + 2, ";")) return 1;
    return -1;
}





static bool emit_indexing_constexpr_of(const KAst *ast, const KAstNode *fn, size_t at, size_t t, long *v) {
    if (at >= fn->body_first) {
        size_t depth = 0;
        for (size_t j = at; j > fn->body_first; ) {
            j--;
            if (emit_indexing_word(ast, j, "}")) depth++;
            else if (emit_indexing_word(ast, j, "{")) { if (depth) depth--; }
            else if (depth == 0 && emit_indexing_word(ast, j, "constexpr")) {
                int r = emit_indexing_constexpr_at(ast, j, fn->end, t, v);
                if (r != 0) return r > 0;
            }
        }
    }
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_CONSTEXPR || n->name_first >= n->name_end) continue;
        if (!emit_indexing_same_text(emit_shared_tok(ast, n->name_first), emit_shared_tok(ast, t))) continue;
        size_t eq = n->name_first + 1;
        return emit_indexing_word(ast, eq, "=") && eq + 1 < n->end && emit_indexing_decimal_token(ast, eq + 1, v) &&
               (emit_indexing_word(ast, eq + 2, ";") || eq + 2 == n->end);
    }
    return false;
}


static bool emit_indexing_dim_value(const KAst *ast, const KAstNode *fn, const emit_indexing_Decl *d, emit_indexing_Span s, long *v) {
    if (s.end != s.first + 1) return false;
    if (emit_indexing_decimal_token(ast, s.first, v)) return true;
    if (!emit_indexing_is_word(ast, s.first)) return false;
    return emit_indexing_constexpr_of(ast, fn, d->arr, s.first, v);
}



static bool emit_indexing_read_use(const KAst *ast, size_t u, size_t lim, size_t rank, emit_indexing_Use *x) {
    x->count = 0;
    x->ncomma = 0;
    size_t o = u + 1;
    while (x->count < rank && emit_indexing_word(ast, o, "[")) {
        size_t cl = emit_indexing_closing_of(ast, o, lim);
        if (cl == NO_TOKEN) return false;
        emit_indexing_Span tmp[MAX_RANK];
        size_t nt = 0, tc[MAX_RANK], ntc = 0;
        if (!emit_indexing_split_outer(ast, o + 1, cl, tmp, &nt, tc, &ntc)) return false;
        if (x->count + nt > MAX_RANK) return false;
        for (size_t k = 0; k < nt; k++) x->idx[x->count++] = tmp[k];
        for (size_t k = 0; k < ntc; k++) x->comma[x->ncomma++] = tc[k];
        o = cl + 1;
    }
    return x->count > 0;
}


static void emit_indexing_push_in(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, Edit x) {
    if (x.at >= a && x.at < b) emit_shared_push_edit(e, ed, cnt, x);
}

void emit_indexing_edits_index(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        size_t u = is->anchor;
        if (is->kind != K_ISLAND_ARRAY_INDEX || u < fn->first || u >= fn->end) continue;
        emit_indexing_Use x;
        emit_indexing_Decl d;
        if (!emit_indexing_find_decl(ast, fn, u, &d) || !emit_indexing_read_use(ast, emit_indexing_use_name(ast, u), fn->end, d.ndims, &x) || x.count > d.ndims) continue;



        for (size_t j = 0; j < x.count; j++) {
            long iv = 0, dv = 0;
            if (emit_indexing_single_decimal(ast, x.idx[j], &iv) && emit_indexing_dim_value(ast, fn, &d, d.dim[j], &dv) && iv < dv)
                continue;
            emit_indexing_Span ix = x.idx[j];
            size_t open_at = emit_shared_tok_off(ast, ix.first);
            size_t close_at = emit_shared_tok_end(ast, ix.end - 1);
            emit_indexing_push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = open_at, .skip = 0,
                .text = "keel_index(", .text_len = 11 });
            emit_indexing_push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close_at, .skip = 0,
                .text = ", ", .text_len = 2 });
            if (j == 0 && d.binder) {
                emit_indexing_push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close_at, .skip = 0,
                    .text = "keel__", .text_len = 6 });
                emit_indexing_push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TOKS, .at = close_at, .skip = 0,
                    .tok_a = d.dim[0].end - 1, .tok_b = d.dim[0].end });
            } else
            emit_indexing_push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TOKS, .at = close_at, .skip = 0,
                .tok_a = d.dim[j].first, .tok_b = d.dim[j].end });
            emit_indexing_push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close_at, .skip = 0,
                .text = ")", .text_len = 1 });
        }



        for (size_t c = 0; c < x.ncomma; c++)
            emit_indexing_push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, x.comma[c]),
                .skip = 1 + emit_indexing_blanks_after(ast, x.comma[c]), .text = "][", .text_len = 2 });
    }
}



bool emit_indexing_constexpr_value(const KAst *ast, const KAstNode *fn, size_t at, size_t t, long *v) {
    return emit_indexing_constexpr_of(ast, fn, at, t, v);
}

bool emit_indexing_handles_index(const KAst *ast, const KIsland *is) {
    if (is->kind != K_ISLAND_ARRAY_INDEX || is->anchor >= ast->tokens.len) return false;
    const KAstNode *fn = emit_indexing_enclosing_fn(ast, is->anchor);
    if (!fn) return false;
    emit_indexing_Use x;
    emit_indexing_Decl d;
    return emit_indexing_find_decl(ast, fn, is->anchor, &d) && emit_indexing_read_use(ast, emit_indexing_use_name(ast, is->anchor), fn->end, d.ndims, &x) &&
           x.count <= d.ndims;
}

bool emit_indexing_array_of(const KAst *ast, const KAstNode *fn, size_t name, KArrayRef *out) {
    emit_indexing_Decl d;
    if (!emit_indexing_find_decl(ast, fn, name, &d)) return false;
    out->arr = d.arr;
    out->lbr = d.lbr;


    size_t first = emit_indexing_name_of_first(ast, fn, d.arr);
    out->type_b = first;
    out->rbr = d.rbr;
    out->ndims = d.ndims;
    out->binder = d.binder;
    for (size_t k = 0; k < d.ndims; k++) {
        out->dim_first[k] = d.dim[k].first;
        out->dim_end[k] = d.dim[k].end;
    }
    return true;
}

bool emit_indexing_array_dim(const KAst *ast, const KAstNode *fn, const KArrayRef *r, size_t k, long *v) {
    if (k >= r->ndims) return false;
    emit_indexing_Decl d = { .arr = r->arr };
    emit_indexing_Span s = { r->dim_first[k], r->dim_end[k] };
    return emit_indexing_dim_value(ast, fn, &d, s, v);
}
