/* emit/emit_defers.c — generated from emit/defers.k by cgen, C11 profile. */
#include "emit/emit_defers.h"
#include "emit/emit_defer_scope.h"
#include "emit/emit_indexing.h"
#include "emit/emit_matches.h"
#include "emit/emit_shared.h"
#line 1 "emit/defers.k"


























































static bool emit_defers_word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}


























static bool emit_defers_pending_at(const KAst *ast, const KAstNode *fn, size_t j, size_t p, size_t target) {
    size_t o = emit_defer_scope_block_open(ast, j, fn->body_first - 1);
    if (o == NO_TOKEN || o < target) return false;
    size_t c = emit_defer_scope_block_close(ast, o);
    return c == NO_TOKEN || c > p;
}


static size_t emit_defers_pending_count(const KAst *ast, const KAstNode *fn, size_t p, size_t target) {
    size_t n = 0;
    for (size_t j = fn->body_first; j < p; j++)
        if (emit_defers_word(ast, j, "defer") && emit_defers_pending_at(ast, fn, j, p, target)) n++;
    return n;
}



static size_t emit_defers_inner_pending(const KAst *ast, const KAstNode *fn, size_t p) {
    size_t lo = fn->body_first - 1, n = 0;
    for (size_t j = fn->body_first; j < p; j++)
        if (emit_defers_word(ast, j, "defer") && !emit_defer_scope_at_fn_scope(ast, fn, j) && emit_defers_pending_at(ast, fn, j, p, lo)) n++;
    return n;
}




static size_t emit_defers_ladder_label(const KAst *ast, const KAstNode *fn, size_t p) {
    size_t found = NO_TOKEN;
    for (size_t j = fn->body_first; j < p; j++)
        if (emit_defers_word(ast, j, "defer") && emit_defer_scope_at_fn_scope(ast, fn, j)) found = j;
    return found;
}


static bool emit_defers_first_on_line(const KAst *ast, size_t tok) {
    const char *s = ast->source.ptr;
    size_t p = emit_shared_tok_off(ast, tok);
    while (p > 0 && (s[p - 1] == ' ' || s[p - 1] == '\t')) p--;
    return p == 0 || s[p - 1] == '\n';
}


static bool emit_defers_plain_span(const KAst *ast, size_t from, size_t to) {
    const char *s = ast->source.ptr;
    for (size_t p = from; p < to; p++) {
        if (s[p] == '\n') return false;
        if (s[p] == '/' && p + 1 < to && (s[p + 1] == '/' || s[p + 1] == '*')) return false;
    }
    return true;
}



static size_t emit_defers_stmt_semi(const KAst *ast, const KAstNode *fn, size_t tok) {
    for (size_t j = tok; j < fn->body_end; j++) {
        if (emit_defers_word(ast, j, ";")) return j;
        if (emit_defers_word(ast, j, "{") || emit_defers_word(ast, j, "}")) return NO_TOKEN;
    }
    return NO_TOKEN;
}




static bool emit_defers_analyze(Emit *e, const KAst *ast, size_t kw, emit_defers_Defer *d) {
    if (!emit_defers_word(ast, kw, "defer")) return false;
    d->now = false;
    d->ncap = 0;
    size_t body = kw + 1;
    if (emit_defers_word(ast, kw + 1, "[")) {
        size_t close = emit_defer_scope_close_square(ast, kw + 1);
        if (close == NO_TOKEN) return false;
        if (emit_defers_word(ast, kw + 2, "later")) {
            if (close != kw + 3) return false;
        } else if (emit_defers_word(ast, kw + 2, "now")) {
            d->now = true;
            size_t st = kw + 3, depth = 0;
            for (size_t j = kw + 3; j <= close; j++) {
                if (j < close && (emit_defers_word(ast, j, "(") || emit_defers_word(ast, j, "[") || emit_defers_word(ast, j, "{"))) depth++;
                else if (j < close && (emit_defers_word(ast, j, ")") || emit_defers_word(ast, j, "]") || emit_defers_word(ast, j, "}"))) {
                    if (depth == 0) return false;
                    depth--;
                } else if (j == close || (depth == 0 && emit_defers_word(ast, j, ","))) {

                    if (j < st + 2 || !emit_defer_scope_word_like(ast, j - 1)) return false;
                    if (d->ncap == MAX_CAP) { emit_shared_note_cap(e, "!a `defer [now ...]` with more than 8 entries: the emitter holds 8 (MAX_CAP in engine/emit/defers.k); capture fewer names, or one struct"); return false; }
                    d->cap[d->ncap++] = (emit_defers_Cap){ st, j - 1, j - 1 };
                    st = j + 1;
                }
            }
        } else return false;
        body = close + 1;
    }
    size_t semi = NO_TOKEN;
    if (emit_defers_word(ast, body, "{")) {

        size_t depth = 0;
        for (size_t j = body; j < ast->tokens.len && semi == NO_TOKEN; j++) {
            if (emit_defers_word(ast, j, "{")) depth++;
            else if (emit_defers_word(ast, j, "}")) {
                if (depth == 1) semi = j;
                depth--;
            }
        }
    } else {

        for (size_t j = body; j < ast->tokens.len; j++) {
            if (emit_defers_word(ast, j, ";")) { semi = j; break; }
            if (emit_defers_word(ast, j, "{") || emit_defers_word(ast, j, "}")) return false;
        }
    }
    if (semi == NO_TOKEN || semi <= body) return false;
    d->body = body;
    d->semi = semi;
    return true;
}




static bool emit_defers_in_body(const KAst *ast, const KAstNode *fn, size_t t) {
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->kind != K_ISLAND_DEFER || is->anchor < fn->body_first || is->anchor >= fn->body_end) continue;
        if (t <= is->anchor) continue;
        emit_defers_Defer d;
        if (emit_defers_analyze(NULL, ast, is->anchor, &d) && t >= d.body && t <= d.semi) return true;
    }
    return false;
}


static size_t emit_defers_indent_before(const KAst *ast, size_t kw) {
    const char *s = ast->source.ptr;
    size_t p = emit_shared_tok_off(ast, kw), n = 0;
    while (n < p && (s[p - n - 1] == ' ' || s[p - n - 1] == '\t')) n++;
    return n;
}


static size_t emit_defers_line_blanks(const KAst *ast, size_t tok, size_t *start) {
    const char *s = ast->source.ptr;
    size_t p = emit_shared_tok_off(ast, tok), q = p;
    while (q > 0 && s[q - 1] != '\n') q--;
    size_t n = 0;
    while (q + n < p && (s[q + n] == ' ' || s[q + n] == '\t')) n++;
    *start = q;
    return n;
}


static size_t emit_defers_line_no(const KAst *ast, size_t tok) {
    const char *s = ast->source.ptr;
    size_t p = emit_shared_tok_off(ast, tok), n = 1;
    for (size_t i = 0; i < p; i++) if (s[i] == '\n') n++;
    return n;
}



static size_t emit_defers_capture_ordinal(const KAst *ast, const KAstNode *fn, size_t kw) {
    return emit_shared_capture_ordinal(ast, fn, kw);
}



static size_t emit_defers_defers_before(const KAst *ast, const KAstNode *fn, size_t t) {
    size_t k = 0;
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind == K_ISLAND_DEFER && is->anchor >= fn->body_first && is->anchor < fn->body_end &&
            is->anchor < t) k++;
    }
    return k;
}


static size_t emit_defers_ret_first(const KAst *ast, const KAstNode *fn) {
    return emit_shared_is_visibility(emit_shared_tok(ast, fn->first)) ? fn->first + 1 : fn->first;
}

static bool emit_defers_is_void(const KAst *ast, const KAstNode *fn) {
    size_t t = emit_defers_ret_first(ast, fn);
    return t + 1 == fn->name_first && emit_defers_word(ast, t, "void");
}



static bool emit_defers_ends_in_return(const KAst *ast, const KAstNode *fn, size_t r) {
    size_t lo = fn->body_first - 1;
    if (r == NO_TOKEN || emit_defer_scope_block_open(ast, r, lo) != lo) return false;
    if (!(emit_defers_word(ast, r - 1, ";") || emit_defers_word(ast, r - 1, "}") || emit_defers_word(ast, r - 1, "{"))) return false;
    size_t semi = emit_defers_stmt_semi(ast, fn, r);
    return semi != NO_TOKEN && semi + 1 == fn->body_end;
}





static emit_defers_DeferPlan emit_defers_plan_of(const KAst *ast, const KAstNode *fn) {
    emit_defers_DeferPlan p = { RET_NONE, true, false, false };
    bool any = false, own = false;
    size_t first_reg = fn->body_end;
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind != K_ISLAND_DEFER || is->anchor < fn->body_first || is->anchor >= fn->body_end) continue;
        any = true;
        if (!emit_defer_scope_at_fn_scope(ast, fn, is->anchor)) continue;
        own = true;
        if (is->anchor < first_reg) first_reg = is->anchor;
    }
    p.any = any;
    if (!any) return p;


    for (size_t i = fn->body_first; i < fn->body_end; i++) {
        if (!emit_defers_word(ast, i, "break") && !emit_defers_word(ast, i, "continue") && !emit_defers_word(ast, i, "goto")) continue;
        if (emit_defers_in_body(ast, fn, i)) continue;
        if (emit_matches_jump_target(ast, fn, i).kind == K_EM_JUMP_INVALID) { p.ok = false; return p; }
    }


    size_t nret = 0, last = NO_TOKEN;
    if (own)
        for (size_t i = first_reg; i < fn->body_end; i++)
            if (emit_defers_word(ast, i, "return") && !emit_defers_in_body(ast, fn, i)) { nret++; last = i; }
    bool void_fn = emit_defers_is_void(ast, fn);
    p.ends_ret = nret > 0 && emit_defers_ends_in_return(ast, fn, last);
    if (!own || nret == 0) p.mode = RET_NONE;
    else if (nret == 1 && p.ends_ret) p.mode = RET_INLINE;
    else p.mode = RET_LADDER;
    for (size_t r = fn->body_first; r < fn->body_end; r++) {
        if (!emit_defers_word(ast, r, "break") && !emit_defers_word(ast, r, "continue") && !emit_defers_word(ast, r, "return")) continue;
        if (emit_defers_in_body(ast, fn, r)) continue;
        if (emit_defers_word(ast, r, "break") || emit_defers_word(ast, r, "continue")) {

            if (emit_defers_stmt_semi(ast, fn, r) != r + 1) { p.ok = false; return p; }
            continue;
        }
        size_t semi = emit_defers_stmt_semi(ast, fn, r);
        if (semi == NO_TOKEN) { p.ok = false; return p; }

        if ((semi == r + 1) != void_fn) { p.ok = false; return p; }


        if (p.mode != RET_LADDER || emit_defers_inner_pending(ast, fn, r) > 0) {
            if (!emit_defers_plain_span(ast, emit_shared_tok_off(ast, r), emit_shared_tok_end(ast, semi))) { p.ok = false; return p; }
        }
    }
    return p;
}



static void emit_defers_put_uint(Emit *e, size_t v) {
    char dig[24];
    size_t n = 0;
    do { dig[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) emit_shared_put_bytes(e, &dig[--n], 1);
}

static void emit_defers_put_name(Emit *e, size_t tok) {
    KToken t = emit_shared_tok(e->ast, tok);
    emit_shared_put_bytes(e, t.ptr, t.len);
}


static void emit_defers_put_rettype(Emit *e, const KAstNode *fn) {
    emit_shared_put_range(e, emit_defers_ret_first(e->ast, fn), fn->name_first);
}



static void emit_defers_open_record_line(Emit *e, size_t ln) {
    emit_shared_put_bytes(e, "L", 1);
    emit_defers_put_uint(e, ln);
    emit_shared_put_bytes(e, "|", 1);
}


static void emit_defers_open_record(Emit *e, size_t kw) { emit_defers_open_record_line(e, emit_defers_line_no(e->ast, kw)); }

static void emit_defers_close_record(Emit *e) { emit_shared_put_bytes(e, "\n", 1); }





static void emit_defers_put_body_bytes(Emit *e, const emit_defers_Defer *d, size_t n, size_t p, size_t q, size_t *ln) {
    const KAst *ast = e->ast;
    for (size_t i = d->body; i <= d->semi && e->ok; i++) {
        size_t off = emit_shared_tok_off(ast, i);
        if (i > d->body) {
            size_t g0 = emit_shared_tok_end(ast, i - 1);
            for (size_t b = g0; b < off; b++) {
                if (b < p || b >= q) continue;
                if (ast->source.ptr[b] == '\n') {
                    emit_defers_close_record(e);
                    emit_defers_open_record_line(e, ++*ln);
                } else {
                    emit_shared_put_bytes(e, ast->source.ptr + b, 1);
                }
            }
        }
        if (off < p || off >= q) continue;
        bool member = i > d->body && (emit_defers_word(ast, i - 1, ".") || emit_defers_word(ast, i - 1, "->"));
        bool captured = false;
        if (d->now && !member)
            for (size_t c = 0; c < d->ncap && !captured; c++)
                captured = emit_defer_scope_same_text(emit_shared_tok(ast, i), emit_shared_tok(ast, d->cap[c].name));
        if (captured) {
            emit_shared_put_bytes(e, "keel__c", 7);
            emit_defers_put_uint(e, n);
            emit_shared_put_bytes(e, ".", 1);
            emit_defers_put_name(e, i);
        } else {
            emit_shared_put_range(e, i, i + 1);
        }
    }
}








static void emit_defers_put_body(Emit *e, const KAstNode *fn, const emit_defers_Defer *d, size_t n, size_t kw) {
    const KAst *ast = e->ast;
    size_t ln = emit_defers_line_no(ast, kw);
    size_t a = emit_shared_tok_off(ast, d->body), b = emit_shared_tok_end(ast, d->semi), pos = a;
    Edit ix[MAX_EDITS];
    size_t cnt = 0;
    emit_indexing_edits_index(e, fn, a, b, ix, &cnt);
    emit_shared_sort_edits(ix, 0, cnt);
    for (size_t k = 0; k < cnt && e->ok; k++) {
        emit_defers_put_body_bytes(e, d, n, pos, ix[k].at, &ln);
        if (ix[k].kind == EDIT_TEXT) emit_shared_put_bytes(e, ix[k].text, ix[k].text_len);
        else if (ix[k].kind == EDIT_TOKS) emit_shared_put_range(e, ix[k].tok_a, ix[k].tok_b);
        else { e->ok = false; return; }
        pos = ix[k].at + ix[k].skip;
    }
    emit_defers_put_body_bytes(e, d, n, pos, b, &ln);
}



static void emit_defers_put_cleanup(Emit *e, const KAstNode *fn, size_t kw, const emit_defers_Defer *d) {
    size_t ind = emit_defers_indent_before(e->ast, kw);
    emit_defers_open_record(e, kw);
    emit_shared_put_bytes(e, e->ast->source.ptr + emit_shared_tok_off(e->ast, kw) - ind, ind);
    emit_defers_put_body(e, fn, d, emit_defers_capture_ordinal(e->ast, fn, kw), kw);
    emit_defers_close_record(e);
}



static char *emit_defers_take_buf(Emit *e, size_t *len) {
    char *s = emit_shared_scratch(e, e->n);
    if (!s) { e->n = 0; return NULL; }
    memcpy(s, e->buf, e->n);
    *len = e->n;
    e->n = 0;
    return s;
}



static void emit_defers_edit_registration(Emit *e, const KAstNode *fn, size_t kw, const emit_defers_Defer *d, bool temp,
                              size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t at = emit_shared_tok_off(ast, kw), semi_end = emit_shared_tok_end(ast, d->semi);


    bool here = at >= a && at < b;
    size_t pb = semi_end < b ? semi_end : b;
    if (!d->now && !temp) {

        size_t pa = here ? at - emit_defers_indent_before(ast, kw) : a;
        emit_shared_drop_edits(ed, cnt, pa, pb);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_DROP, .at = pa, .skip = pb - pa });
        return;
    }
    if (!here) {
        emit_shared_drop_edits(ed, cnt, a, pb);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_DROP, .at = a, .skip = pb - a });
        return;
    }

    emit_shared_drop_edits(ed, cnt, at, pb);
    e->n = 0;
    if (d->now) {

        emit_shared_put_bytes(e, "struct { ", 9);
        for (size_t c = 0; c < d->ncap; c++) {

            emit_shared_put_range(e, d->cap[c].type_first, d->cap[c].name + 1);
            emit_shared_put_bytes(e, "; ", 2);
        }
        emit_shared_put_bytes(e, "} keel__c", 9);
        emit_defers_put_uint(e, emit_defers_capture_ordinal(ast, fn, kw));
        emit_shared_put_bytes(e, " = { ", 5);
        for (size_t c = 0; c < d->ncap; c++) {
            if (c) emit_shared_put_bytes(e, ", ", 2);
            emit_defers_put_name(e, d->cap[c].name);
        }
        emit_shared_put_bytes(e, " };", 3);
        if (temp) emit_shared_put_bytes(e, " ", 1);
    }
    if (temp) {
        emit_defers_put_rettype(e, fn);
        emit_shared_put_bytes(e, " keel__rv0;", 11);
    }
    size_t len;
    char *text = emit_defers_take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = pb - at,
        .text = text, .text_len = len });
}





static void emit_defers_ladder_return(Emit *e, const KAstNode *fn, size_t r, size_t k, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t semi = emit_defers_stmt_semi(ast, fn, r);
    bool braces = emit_defers_word(ast, r - 1, ")") || emit_defers_word(ast, r - 1, "else");
    bool void_fn = semi == r + 1;
    size_t at = emit_shared_tok_off(ast, r), end = emit_shared_tok_end(ast, semi);
    if (braces)
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = "{ ", .text_len = 2 });
    e->n = 0;
    if (void_fn) {

        emit_shared_put_bytes(e, "goto keel__e", 12);
        emit_defers_put_uint(e, k);
        size_t len;
        char *text = emit_defers_take_buf(e, &len);
        if (!e->ok || !text) { e->ok = false; return; }
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok(ast, r).len,
            .text = text, .text_len = len });
        if (braces)
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = end, .skip = 0, .text = " }", .text_len = 2 });
        return;
    }
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok(ast, r).len,
        .text = "keel__rv0 =", .text_len = 11 });
    emit_shared_put_bytes(e, " goto keel__e", 13);
    emit_defers_put_uint(e, k);
    emit_shared_put_bytes(e, ";", 1);
    if (braces) emit_shared_put_bytes(e, " }", 2);
    size_t len;
    char *text = emit_defers_take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = end, .skip = 0, .text = text, .text_len = len });
}



static size_t emit_defers_inline_ordinal(const KAst *ast, const KAstNode *fn, size_t r) {
    size_t lo = fn->body_first - 1, n = 0;
    for (size_t i = fn->body_first; i < r; i++) {
        if (!emit_defers_word(ast, i, "return") || emit_defers_in_body(ast, fn, i) || emit_defers_stmt_semi(ast, fn, i) == i + 1) continue;
        if (emit_defers_pending_count(ast, fn, i, lo) > 0) n++;
    }
    return n;
}



static void emit_defers_put_span(Emit *e, size_t from, size_t to, size_t p, size_t q) {
    const KAst *ast = e->ast;
    size_t ta = from, tb = from;
    while (ta < to && emit_shared_tok_off(ast, ta) < p) ta++;
    while (tb < to && emit_shared_tok_off(ast, tb) < q) tb++;
    if (tb == ta) { emit_shared_put_source(e, p, q); return; }
    if (p < emit_shared_tok_off(ast, ta)) emit_shared_put_source(e, p, emit_shared_tok_off(ast, ta));
    emit_shared_put_range(e, ta, tb);
    if (q > emit_shared_tok_end(ast, tb - 1)) emit_shared_put_source(e, emit_shared_tok_end(ast, tb - 1), q);
}






static void emit_defers_put_expr(Emit *e, const KAstNode *fn, size_t from, size_t to) {
    const KAst *ast = e->ast;
    Edit ix[MAX_EDITS];
    size_t n = 0;
    size_t a = emit_shared_tok_off(ast, from), b = emit_shared_tok_end(ast, to - 1), pos = a;
    emit_indexing_edits_index(e, fn, a, b, ix, &n);
    emit_shared_sort_edits(ix, 0, n);
    for (size_t k = 0; k < n && e->ok; k++) {
        emit_defers_put_span(e, from, to, pos, ix[k].at);
        if (ix[k].kind == EDIT_TEXT) emit_shared_put_bytes(e, ix[k].text, ix[k].text_len);
        else if (ix[k].kind == EDIT_TOKS) emit_shared_put_range(e, ix[k].tok_a, ix[k].tok_b);
        else { e->ok = false; return; }
        pos = ix[k].at + ix[k].skip;
    }
    emit_defers_put_span(e, from, to, pos, b);
}









static void emit_defers_inline_exit(Emit *e, const KAstNode *fn, size_t r, size_t target, size_t ladder_k,
                        size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t semi = emit_defers_stmt_semi(ast, fn, r);
    size_t at = emit_shared_tok_off(ast, r), end = emit_shared_tok_end(ast, semi);
    bool value = emit_defers_word(ast, r, "return") && semi != r + 1;
    bool to_ladder = ladder_k != NO_TOKEN;
    size_t n = value && !to_ladder ? emit_defers_inline_ordinal(ast, fn, r) : 0;
    size_t lb;
    size_t blanks = emit_defers_line_blanks(ast, r, &lb);
    e->n = 0;
    if (value) {
        emit_shared_put_bytes(e, "H|{ ", 4);
        if (to_ladder) {


            emit_shared_put_bytes(e, "keel__rv0", 9);
        } else {
            emit_defers_put_rettype(e, fn);
            emit_shared_put_bytes(e, " keel__rv", 9);
            emit_defers_put_uint(e, n);
        }
        emit_shared_put_bytes(e, " = ", 3);
        emit_defers_put_expr(e, fn, r + 1, semi);
        emit_shared_put_bytes(e, ";\n", 2);
    } else {
        emit_shared_put_bytes(e, "H|{\n", 4);
    }
    for (size_t j = r; j-- > fn->body_first; ) {
        if (!emit_defers_word(ast, j, "defer") || !emit_defers_pending_at(ast, fn, j, r, target)) continue;
        if (to_ladder && emit_defer_scope_at_fn_scope(ast, fn, j)) continue;
        emit_defers_Defer d;
        if (!emit_defers_analyze(e, ast, j, &d)) { e->ok = false; return; }
        emit_defers_put_cleanup(e, fn, j, &d);
    }
    emit_shared_put_bytes(e, "T|", 2);
    emit_shared_put_bytes(e, ast->source.ptr + lb, blanks);
    if (to_ladder) {
        emit_shared_put_bytes(e, "goto keel__e", 12);
        emit_defers_put_uint(e, ladder_k);
        emit_shared_put_bytes(e, "; }", 3);
    } else if (value) {
        emit_shared_put_bytes(e, "return keel__rv", 15);
        emit_defers_put_uint(e, n);
        emit_shared_put_bytes(e, "; }", 3);
    }
    size_t len;
    char *text = emit_defers_take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    if (!value && !to_ladder) {

        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = at, .skip = 0, .text = text, .text_len = len });
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = end, .skip = 0, .text = " }", .text_len = 2 });
    } else {
        emit_shared_drop_edits(ed, cnt, at, end);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = at, .skip = end - at,
            .text = text, .text_len = len });
    }
}





static void emit_defers_close_ladder(Emit *e, const KAstNode *fn, size_t c, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t first = NO_TOKEN;
    e->n = 0;
    for (size_t j = c; j-- > fn->body_first; ) {
        if (!emit_defers_word(ast, j, "defer") || !emit_defer_scope_at_fn_scope(ast, fn, j)) continue;
        emit_defers_Defer d;
        if (!emit_defers_analyze(e, ast, j, &d)) { e->ok = false; return; }
        emit_defers_open_record(e, j);
        emit_shared_put_bytes(e, "keel__e", 7);
        emit_defers_put_uint(e, emit_defers_defers_before(ast, fn, j));
        emit_shared_put_bytes(e, ": ", 2);
        emit_defers_put_body(e, fn, &d, emit_defers_capture_ordinal(ast, fn, j), j);
        emit_defers_close_record(e);
        first = j;
    }
    if (first == NO_TOKEN) { e->ok = false; return; }
    emit_shared_put_bytes(e, "T|", 2);
    if (emit_defers_is_void(ast, fn)) {
        size_t lb;
        size_t blanks = emit_defers_line_blanks(ast, c, &lb);
        emit_shared_put_bytes(e, ast->source.ptr + lb, blanks);
    } else {
        size_t ind = emit_defers_indent_before(ast, first);
        emit_shared_put_bytes(e, ast->source.ptr + emit_shared_tok_off(ast, first) - ind, ind);
        emit_shared_put_bytes(e, "return keel__rv0; ", 18);
    }
    size_t len;
    char *text = emit_defers_take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = emit_shared_tok_off(ast, c), .skip = 0,
        .text = text, .text_len = len });
}




static void emit_defers_close_block(Emit *e, const KAstNode *fn, size_t c, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t open = emit_defer_scope_block_open(ast, c, fn->body_first - 1);
    if (open == NO_TOKEN) { e->ok = false; return; }
    e->n = 0;
    bool any = false;
    for (size_t j = c; j-- > open + 1; ) {
        if (!emit_defers_word(ast, j, "defer")) continue;
        emit_defers_Defer d;
        if (!emit_defers_analyze(e, ast, j, &d)) { e->ok = false; return; }
        if (emit_defer_scope_block_open(ast, j, fn->body_first - 1) != open) continue;
        emit_defers_put_cleanup(e, fn, j, &d);
        any = true;
    }
    if (!any) return;
    size_t lb;
    size_t blanks = emit_defers_line_blanks(ast, c, &lb);
    emit_shared_put_bytes(e, "T|", 2);
    emit_shared_put_bytes(e, ast->source.ptr + lb, blanks);
    size_t len;
    char *text = emit_defers_take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = emit_shared_tok_off(ast, c), .skip = 0,
        .text = text, .text_len = len });
}



KEmExit emit_defers_lowered_exit(const KAst *ast, const KAstNode *fn,
                          const Edit *ed, size_t count, size_t token) {
    size_t at = emit_shared_tok_off(ast, token);
    for (size_t i = 0; i < count; i++) {
        if (ed[i].flow_exit && ed[i].at == at)
            return (KEmExit){ K_EM_EXIT_GOTO,
                { .kind = K_EM_JUMP_BLOCK, .target = ed[i].flow_target } };
    }
    KEmExitKind kind = K_EM_EXIT_NONE;
    if (emit_defers_word(ast, token, "return")) kind = K_EM_EXIT_RETURN;
    else if (emit_defers_word(ast, token, "break")) kind = K_EM_EXIT_BREAK;
    else if (emit_defers_word(ast, token, "continue")) kind = K_EM_EXIT_CONTINUE;
    else if (emit_defers_word(ast, token, "goto")) kind = K_EM_EXIT_GOTO;
    if (kind == K_EM_EXIT_NONE) return (KEmExit){0};
    return (KEmExit){ kind, emit_matches_jump_target(ast, fn, token) };
}

void emit_defers_edits_defer(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (fn->body_first == NO_TOKEN || fn->body_end == NO_TOKEN) return;
    emit_defers_DeferPlan p = emit_defers_plan_of(ast, fn);
    if (!p.ok) { e->ok = false; return; }


    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        size_t kw = is->anchor;
        if (is->kind != K_ISLAND_DEFER || kw < fn->body_first || kw >= fn->body_end) continue;
        size_t at = emit_shared_tok_off(ast, kw);
        if (at >= b) continue;
        emit_defers_Defer d;
        if (!emit_defers_analyze(e, ast, kw, &d)) { e->ok = false; return; }
        if (emit_shared_tok_end(ast, d.semi) <= a) continue;

        bool temp = p.mode == RET_LADDER && !emit_defers_is_void(ast, fn) && emit_defers_defers_before(ast, fn, kw) == 0;
        emit_defers_edit_registration(e, fn, kw, &d, temp, a, b, ed, cnt);
    }






    for (size_t r = fn->body_first; p.any && r < fn->body_end && e->ok; r++) {
        size_t at = emit_shared_tok_off(ast, r);
        if (at < a || at >= b) continue;
        KEmExit exit = emit_defers_lowered_exit(ast, fn, ed, *cnt, r);
        if (exit.kind == K_EM_EXIT_NONE) continue;
        if (emit_defers_in_body(ast, fn, r)) continue;
        bool ret = exit.kind == K_EM_EXIT_RETURN;
        KEmJump jump = exit.jump;
        size_t target = jump.target;
        if (jump.kind == K_EM_JUMP_INVALID || jump.kind == K_EM_JUMP_LOCAL) continue;
        if (emit_defers_pending_count(ast, fn, r, target) == 0) continue;
        if (ret && p.mode == RET_LADDER) {
            size_t j = emit_defers_ladder_label(ast, fn, r);
            if (j == NO_TOKEN) { e->ok = false; return; }
            size_t k = emit_defers_defers_before(ast, fn, j);
            if (emit_defers_inner_pending(ast, fn, r) == 0) emit_defers_ladder_return(e, fn, r, k, a, b, ed, cnt);
            else emit_defers_inline_exit(e, fn, r, target, k, a, b, ed, cnt);
            continue;
        }
        emit_defers_inline_exit(e, fn, r, target, NO_TOKEN, a, b, ed, cnt);
    }


    for (size_t c = fn->body_first; c <= fn->body_end && c < ast->tokens.len && e->ok; c++) {
        if (!emit_defers_word(ast, c, "}") || emit_defers_in_body(ast, fn, c)) continue;
        size_t at = emit_shared_tok_off(ast, c);
        if (at < a || at >= b) continue;
        if (c == fn->body_end && p.mode == RET_INLINE && p.ends_ret) continue;
        if (c == fn->body_end && p.mode == RET_LADDER) emit_defers_close_ladder(e, fn, c, a, b, ed, cnt);
        else emit_defers_close_block(e, fn, c, a, b, ed, cnt);
    }
}

bool emit_defers_handles_defer(Emit *e, const KIsland *is) {
    const KAst *ast = e->ast;
    if (is->kind != K_ISLAND_DEFER) return false;
    const KAstNode *fn = emit_defer_scope_fn_of(ast, is->anchor);
    if (!fn) return false;
    emit_defers_Defer d;
    if (!emit_defers_analyze(e, ast, is->anchor, &d)) return false;
    size_t open = emit_defer_scope_block_open(ast, is->anchor, fn->body_first - 1);
    if (open == NO_TOKEN) return false;
    size_t close = emit_defer_scope_block_close(ast, open);
    if (close == NO_TOKEN || close > fn->body_end) return false;

    if (!emit_defers_first_on_line(ast, close)) return false;
    return emit_defers_plan_of(ast, fn).ok;
}
