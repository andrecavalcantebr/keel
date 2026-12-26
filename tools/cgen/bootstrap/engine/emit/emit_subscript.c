/* emit/emit_subscript.c — generated from emit/subscript.k by cgen, C11 profile. */
#include "emit/emit_subscript.h"
#include "emit/emit_indexing.h"
#include "emit/emit_shared.h"
#line 1 "emit/subscript.k"


























































static bool emit_subscript_word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}

static bool emit_subscript_opens(const KAst *ast, size_t i) {
    return emit_subscript_word(ast, i, "(") || emit_subscript_word(ast, i, "[") || emit_subscript_word(ast, i, "{");
}

static bool emit_subscript_closes(const KAst *ast, size_t i) {
    return emit_subscript_word(ast, i, ")") || emit_subscript_word(ast, i, "]") || emit_subscript_word(ast, i, "}");
}



static bool emit_subscript_postfix_after(const KAst *ast, size_t close) {
    static const char *const ops[] = { ".", "->", "[", "(", "++", "--" };
    for (size_t k = 0; k < sizeof ops / sizeof ops[0]; k++)
        if (emit_subscript_word(ast, close + 1, ops[k])) return true;
    return false;
}


static size_t emit_subscript_closing_of(const KAst *ast, size_t open, size_t lim) {
    size_t depth = 0;
    for (size_t i = open; i < lim && i < ast->tokens.len; i++) {
        if (emit_subscript_opens(ast, i)) depth++;
        else if (emit_subscript_closes(ast, i) && --depth == 0) return i;
    }
    return NO_TOKEN;
}


static const KAstNode *emit_subscript_enclosing_fn(const KAst *ast, size_t tok) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->first <= tok && tok < n->end) return n;
    }
    return NULL;
}

static bool emit_subscript_one_line(const KAst *ast, size_t from, size_t to) {
    for (size_t p = from; p < to; p++)
        if (ast->source.ptr[p] == '\n') return false;
    return true;
}



static size_t emit_subscript_detail_words(const KAst *ast, const KIsland *is, emit_subscript_Word *w) {
    const char *d = k_text_at(&ast->island_text, is->text);
    size_t len = is->text_len, p = 0, n = 0;
    while (p + 3 <= len && memcmp(d + p, EMIT_ARROW, 3) != 0) p++;
    if (p + 3 > len) return NO_WORDS;
    p += 3;
    while (p < len) {
        while (p < len && d[p] == ' ') p++;
        if (p >= len) break;
        size_t s = p;
        while (p < len && d[p] != ' ') p++;
        if (n == MAX_WORDS) return NO_WORDS;
        w[n++] = (emit_subscript_Word){ d + s, p - s };
    }
    return n;
}

static bool emit_subscript_is_addr(emit_subscript_Word w) {
    return w.n == 2 && w.p[0] == '&' && w.p[1] == '1';
}

static bool emit_subscript_is_dim(emit_subscript_Word w) {
    return w.n == 5 && memcmp(w.p, "dim:1", 5) == 0;
}


static bool emit_subscript_is_core(emit_subscript_Word w) {
    return w.n == 4 && memcmp(w.p, "core", 4) == 0;
}




static size_t emit_subscript_length_prefix(emit_subscript_Word verb) {
    for (size_t k = 0; k + 9 <= verb.n; k++)
        if (memcmp(verb.p + k, "_as_slice", 9) == 0) return k;
    return NO_WORDS;
}



static size_t emit_subscript_open_of(const KAst *ast, const KIsland *is) {
    const char *d = k_text_at(&ast->island_text, is->text), *src = ast->source.ptr;
    size_t t = is->anchor, from = emit_shared_tok_off(ast, t);
    for (size_t i = t + 1; i < ast->tokens.len; ) {
        if ((emit_subscript_word(ast, i, "->") || emit_subscript_word(ast, i, ".")) && i + 1 < ast->tokens.len && token_is_ident(emit_shared_tok(ast, i + 1))) { i += 2; continue; }
        bool square = emit_subscript_word(ast, i, "[");
        if (!square && !emit_subscript_word(ast, i, "(")) return NO_TOKEN;
        size_t close = emit_subscript_closing_of(ast, i, ast->tokens.len), len = emit_shared_tok_end(ast, i - 1) - from;
        if (close == NO_TOKEN) return NO_TOKEN;
        if (square && len + 1 < is->text_len && memcmp(d, src + from, len) == 0 && d[len] == ' ') {

            size_t in = emit_shared_tok_end(ast, i), n = emit_shared_tok_off(ast, close) - in, p = len + 1;
            if (is->kind == K_ISLAND_INDEX) n = 0;
            while (n && (src[in] == ' ' || src[in] == '\t')) { in++; n--; }
            while (n && (src[in + n - 1] == ' ' || src[in + n - 1] == '\t')) n--;
            if (p + n < is->text_len && memcmp(d + p, src + in, n) == 0) {
                p += n;
                while (p < is->text_len && d[p] == ' ') p++;
                if (p + 3 <= is->text_len && memcmp(d + p, EMIT_ARROW, 3) == 0) return i;
            }
        }
        i = close + 1;
    }
    return NO_TOKEN;
}




static bool emit_subscript_read_sugar(const KAst *ast, const KIsland *is, emit_subscript_Sugar *s) {
    bool range = is->kind == K_ISLAND_RANGE_INDEX;
    size_t t = is->anchor;
    if (!range && is->kind != K_ISLAND_INDEX) return false;

    size_t lb = emit_subscript_open_of(ast, is);
    if (lb == NO_TOKEN || (t > 0 && emit_subscript_word(ast, t - 1, "&"))) return false;
    const KAstNode *fn = emit_subscript_enclosing_fn(ast, t);
    if (!fn) return false;
    size_t close = emit_subscript_closing_of(ast, lb, fn->end);
    if (close == NO_TOKEN || !emit_subscript_one_line(ast, emit_shared_tok_off(ast, t), emit_shared_tok_end(ast, close))) return false;



    size_t dots = NO_TOKEN, depth = 0, commas = 0;
    for (size_t i = lb + 1; i < close; i++) {
        if (emit_subscript_opens(ast, i)) depth++;
        else if (emit_subscript_closes(ast, i)) depth--;
        else if (depth == 0 && emit_subscript_word(ast, i, ",")) commas++;
        else if (depth == 0 && emit_subscript_word(ast, i, "..") && dots == NO_TOKEN) dots = i;
    }
    if (range != (dots != NO_TOKEN) || (range && commas)) return false;
    s->indices = commas + 1;

    emit_subscript_Word w[MAX_WORDS];
    size_t nw = emit_subscript_detail_words(ast, is, w);
    if (nw == NO_WORDS || nw == 0) return false;
    s->dim = nw > 1 && emit_subscript_is_dim(w[nw - 1]);
    if (s->dim) nw--;
    s->addr = nw > 1 && emit_subscript_is_addr(w[nw - 1]);
    if (s->addr) nw--;

    if (s->dim && lb > t + 3) return false;
    s->verb = w[0];
    s->open = lb;
    s->close = close;
    s->dots = dots;
    s->low = range && dots > lb + 1;
    s->high = range && close > dots + 1;

    size_t want = !range || s->high ? 1 : 2;
    if (nw != want) return false;
    if (range && !s->high) s->length = w[1];
    if (s->dim) {


        if (!range) return false;
        if (!emit_indexing_array_of(ast, fn, t, &s->ref) || s->ref.ndims == 0) return false;
        if (!s->ref.binder && !emit_indexing_array_dim(ast, fn, &s->ref, 0, &s->dimv)) return false;

        if (!s->high && (!emit_subscript_is_core(s->length) || emit_subscript_length_prefix(s->verb) == NO_WORDS)) return false;
    }
    return true;
}




static const char *emit_subscript_dim_arg(Emit *e, const KAst *ast, const emit_subscript_Sugar *s, size_t *len) {
    char *p;
    if (s->ref.binder) {
        KToken nm = emit_shared_tok(ast, s->ref.dim_end[0] - 1);
        p = emit_shared_scratch(e, 6 + nm.len);
        if (!p) return NULL;
        memcpy(p, "keel__", 6);
        memcpy(p + 6, nm.ptr, nm.len);
        *len = 6 + nm.len;
        return p;
    }

    p = emit_shared_scratch(e, 24);
    if (!p) return NULL;
    char tmp[24];
    size_t n = 0;
    long v = s->dimv;
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v > 0 && n < sizeof tmp);
    for (size_t i = 0; i < n; i++) p[i] = tmp[n - 1 - i];
    *len = n;
    return p;
}

bool emit_subscript_handles_subscript(const KAst *ast, const KIsland *is) {
    emit_subscript_Sugar s;
    return emit_subscript_read_sugar(ast, is, &s);
}


static void emit_subscript_push_in(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, Edit x) {
    if (x.at >= a && x.at < b) emit_shared_push_edit(e, ed, cnt, x);
}

static void emit_subscript_put_text(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, size_t at, size_t skip,
                     const char *text, size_t len) {
    emit_subscript_push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = skip, .text = text, .text_len = len });
}



static size_t emit_subscript_outer_first(const KAst *ast, size_t k) {
    size_t at = keel_buffer_KIsland_ptr(&ast->islands, k)->anchor, first = k, last = k;
    while (first > 0 && keel_buffer_KIsland_ptr(&ast->islands, first - 1)->anchor == at) first--;
    while (last + 1 < ast->islands.len && keel_buffer_KIsland_ptr(&ast->islands, last + 1)->anchor == at) last++;
    return last - (k - first);
}

void emit_subscript_edits_subscript(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t step = 0; step < ast->islands.len; step++) {
        size_t k = emit_subscript_outer_first(ast, step);
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor < fn->first || is->anchor >= fn->end) continue;
        emit_subscript_Sugar s;
        if (!emit_subscript_read_sugar(ast, is, &s)) continue;

        size_t t = is->anchor;
        size_t name = emit_shared_tok_off(ast, t);
        size_t open = emit_shared_tok_off(ast, s.open), close = emit_shared_tok_off(ast, s.close);

        bool wrap = is->kind == K_ISLAND_INDEX && emit_subscript_postfix_after(ast, s.close);
        if (is->kind == K_ISLAND_INDEX && s.indices > 1) {


            char *lit = emit_shared_scratch(e, 20);
            if (!lit) { e->ok = false; return; }
            size_t ll = 0;
            memcpy(lit, ", (size_t[", 10); ll = 10;
            char tmp[8]; size_t n = 0, v = s.indices;
            do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v > 0 && n < sizeof tmp);
            for (size_t q = 0; q < n; q++) lit[ll++] = tmp[n - 1 - q];
            memcpy(lit + ll, "]){", 3); ll += 3;
            emit_subscript_put_text(e, ed, cnt, a, b, name, 0, wrap ? "(*" : "*", wrap ? 2 : 1);
            emit_subscript_put_text(e, ed, cnt, a, b, name, 0, s.verb.p, s.verb.n);
            emit_subscript_put_text(e, ed, cnt, a, b, name, 0, "(", 1);
            if (s.addr) emit_subscript_put_text(e, ed, cnt, a, b, name, 0, "&", 1);
            emit_subscript_put_text(e, ed, cnt, a, b, open, 1, lit, ll);
            emit_subscript_put_text(e, ed, cnt, a, b, close, 1, wrap ? "}))" : "})", wrap ? 3 : 2);
            continue;
        }
        if (is->kind == K_ISLAND_INDEX) {

            emit_subscript_put_text(e, ed, cnt, a, b, name, 0, wrap ? "(*" : "*", wrap ? 2 : 1);
            emit_subscript_put_text(e, ed, cnt, a, b, name, 0, s.verb.p, s.verb.n);
            emit_subscript_put_text(e, ed, cnt, a, b, name, 0, "(", 1);
            if (s.addr) emit_subscript_put_text(e, ed, cnt, a, b, name, 0, "&", 1);
            emit_subscript_put_text(e, ed, cnt, a, b, open, 1, ", ", 2);
            emit_subscript_put_text(e, ed, cnt, a, b, close, 1, wrap ? "))" : ")", wrap ? 2 : 1);
            continue;
        }


        emit_subscript_put_text(e, ed, cnt, a, b, name, 0, s.verb.p, s.verb.n);
        emit_subscript_put_text(e, ed, cnt, a, b, name, 0, "(", 1);
        if (s.addr) emit_subscript_put_text(e, ed, cnt, a, b, name, 0, "&", 1);
        if (s.dim) {

            size_t dl = 0;
            const char *dp = emit_subscript_dim_arg(e, ast, &s, &dl);
            size_t tl = s.low ? 2 : 3;
            char *ot = dp ? emit_shared_scratch(e, 2 + dl + tl) : NULL;
            if (!ot) { e->ok = false; return; }
            ot[0] = ','; ot[1] = ' ';
            memcpy(ot + 2, dp, dl);
            memcpy(ot + 2 + dl, s.low ? ", " : ", 0", tl);
            emit_subscript_put_text(e, ed, cnt, a, b, open, 1, ot, 2 + dl + tl);
        } else if (s.low) emit_subscript_put_text(e, ed, cnt, a, b, open, 1, ", ", 2);
        else emit_subscript_put_text(e, ed, cnt, a, b, open, 1, ", 0", 3);
        size_t dots = emit_shared_tok_off(ast, s.dots), dots_end = emit_shared_tok_end(ast, s.dots);


        bool inclusive = s.high && token_is_inclusive_dots(emit_shared_tok(ast, s.dots));
        emit_subscript_put_text(e, ed, cnt, a, b, dots, dots_end - dots, ", ", 2);
        if (inclusive) emit_subscript_put_text(e, ed, cnt, a, b, dots_end, 0, "keel_inclusive(", 15);
        if (!s.high) {

            if (s.dim) {

                size_t pre = emit_subscript_length_prefix(s.verb);
                char *L = emit_shared_scratch(e, pre + 7);
                if (!L) { e->ok = false; return; }
                memcpy(L, s.verb.p, pre);
                memcpy(L + pre, "_length", 7);
                emit_subscript_put_text(e, ed, cnt, a, b, dots_end, 0, L, pre + 7);
            } else emit_subscript_put_text(e, ed, cnt, a, b, dots_end, 0, s.length.p, s.length.n);
            emit_subscript_put_text(e, ed, cnt, a, b, dots_end, 0, "(", 1);
            if (s.addr) emit_subscript_put_text(e, ed, cnt, a, b, dots_end, 0, "&", 1);
            emit_subscript_push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TOKS, .at = dots_end, .skip = 0, .tok_a = t, .tok_b = s.open });
            if (s.dim) {

                size_t dl = 0;
                const char *dp = emit_subscript_dim_arg(e, ast, &s, &dl);
                char *ot = dp ? emit_shared_scratch(e, 2 + dl) : NULL;
                if (!ot) { e->ok = false; return; }
                ot[0] = ','; ot[1] = ' ';
                memcpy(ot + 2, dp, dl);
                emit_subscript_put_text(e, ed, cnt, a, b, dots_end, 0, ot, 2 + dl);
            }
            emit_subscript_put_text(e, ed, cnt, a, b, close, 1, "))", 2);
        } else {
            emit_subscript_put_text(e, ed, cnt, a, b, close, 1, inclusive ? "))" : ")", inclusive ? 2 : 1);
        }
    }
}
