/* emit/emit_elses.c — generated from emit/elses.k by cgen, C11 profile. */
#include "emit/emit_elses.h"
#include "emit/emit_shared.h"
#line 1 "emit/elses.k"















































static bool emit_elses_read_parts(const KAst *ast, const KIsland *is, emit_elses_ElseParts *x) {
    const char *t = keel_buffer_char_ptr(&ast->island_text, is->text);
    size_t len = is->text_len, arrow = len;
    for (size_t k = 0; k + 3 <= len; k++)
        if (memcmp(t + k, EMIT_ARROW, 3) == 0) { arrow = k; break; }
    if (arrow == len) return false;
    size_t l = arrow;
    while (l > 0 && t[l - 1] == ' ') l--;

    size_t sp = l;
    while (sp > 0 && t[sp - 1] != ' ') sp--;
    size_t mode_len = l - sp;
    if (mode_len == 4 && memcmp(t + sp, "exit", 4) == 0) x->exit = true;
    else if (mode_len == 7 && memcmp(t + sp, "default", 7) == 0) x->exit = false;
    else return false;

    size_t tg = 0;
    while (tg < l && t[tg] != ' ') tg++;
    x->tgt = t; x->tgt_len = tg;
    if (tg == 0 || sp <= tg) return false;

    size_t s = arrow + 3;
    while (s < len && t[s] == ' ') s++;
    size_t e = s;
    while (e < len && t[e] != ' ') e++;
    if (e == s) return false;
    x->fail = t + s; x->fail_len = e - s;
    x->win = NULL; x->win_len = 0;
    while (e < len && t[e] == ' ') e++;
    if (e < len) {
        size_t w = e;
        while (e < len && t[e] != ' ') e++;
        x->win = t + w; x->win_len = e - w;
        while (e < len && t[e] == ' ') e++;
    }

    size_t marks_len = len - e;
    bool amp = marks_len == 2 && memcmp(t + e, "&1", 2) == 0;
    if (x->exit) return x->win == NULL && marks_len == 0;
    return x->win != NULL && amp;
}


static size_t emit_elses_value_end(const KAst *ast, size_t at) {
    size_t depth = 0;
    for (size_t i = at + 1; i < ast->tokens.len; i++) {
        KToken t = emit_shared_tok(ast, i);
        if (emit_shared_text_is(t, "(") || emit_shared_text_is(t, "[") || emit_shared_text_is(t, "{")) depth++;
        else if (emit_shared_text_is(t, ")") || emit_shared_text_is(t, "]") || emit_shared_text_is(t, "}")) {
            if (depth == 0) return NO_TOKEN;
            depth--;
        } else if (depth == 0 && emit_shared_text_is(t, ";")) return i;
    }
    return NO_TOKEN;
}


static bool emit_elses_same_line(const KAst *ast, size_t i, size_t j) {
    size_t from = emit_shared_tok_end(ast, i), to = emit_shared_tok_off(ast, j);
    return memchr(ast->source.ptr + from, '\n', to - from) == NULL;
}

static bool emit_elses_analyze_else(const KAst *ast, const KIsland *is, emit_elses_ElseParts *x) {
    if (is->kind != K_ISLAND_ELSE || is->anchor + 1 >= ast->tokens.len) return false;
    if (!emit_shared_text_is(emit_shared_tok(ast, is->anchor), "else")) return false;
    if (!emit_elses_read_parts(ast, is, x)) return false;
    x->semi = x->exit ? NO_TOKEN : emit_elses_value_end(ast, is->anchor);
    return x->exit || x->semi != NO_TOKEN;
}

bool emit_elses_handles_else(const KAst *ast, const KIsland *is) {
    emit_elses_ElseParts x;
    return emit_elses_analyze_else(ast, is, &x);
}

static size_t emit_elses_put(char *w, size_t q, const char *s, size_t n) {
    memcpy(w + q, s, n);
    return q + n;
}

void emit_elses_edits_else(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        emit_elses_ElseParts x;
        if (!emit_elses_analyze_else(ast, is, &x)) continue;
        size_t at = is->anchor;
        if (at < fn->first || at >= fn->end) continue;
        size_t at_off = emit_shared_tok_off(ast, at), tail_off = emit_shared_tok_off(ast, at + 1);
        bool else_here = at_off >= a && at_off < b;





        if (else_here) {
            const char *s = ast->source.ptr;
            size_t from = emit_shared_tok_end(ast, at - 1), to = tail_off;
            bool tail_here = to < b;
            if (!tail_here) {
                to = b;
                if (s[to - 1] == '\n') to--;
            }
            size_t need = x.fail_len + x.tgt_len + (x.exit ? 0 : x.win_len + x.tgt_len) + 32;
            char *w = emit_shared_scratch(e, need);
            if (!w) return;
            size_t q = 0;
            q = emit_elses_put(w, q, "; if (", 6);
            q = emit_elses_put(w, q, x.fail, x.fail_len);
            q = emit_elses_put(w, q, "(", 1);
            q = emit_elses_put(w, q, x.tgt, x.tgt_len);
            q = emit_elses_put(w, q, "))", 2);
            if (tail_here) q = emit_elses_put(w, q, " ", 1);
            if (!x.exit && tail_here) {
                q = emit_elses_put(w, q, x.win, x.win_len);
                q = emit_elses_put(w, q, "(&", 2);
                q = emit_elses_put(w, q, x.tgt, x.tgt_len);
                q = emit_elses_put(w, q, ", ", 2);
            }
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = from, .skip = to - from,
                .text = w, .text_len = q });
        }



        if (!x.exit) {
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, x.semi), .skip = 0,
                .text = ")", .text_len = 1 });
        }
    }
}





void emit_elses_edits_else_tail(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        emit_elses_ElseParts x;
        if (!emit_elses_analyze_else(ast, is, &x)) continue;
        size_t at = is->anchor;
        if (at < fn->first || at >= fn->end) continue;
        if (x.exit || emit_elses_same_line(ast, at, at + 1)) continue;
        size_t tail_off = emit_shared_tok_off(ast, at + 1);
        if (tail_off < a || tail_off >= b) continue;
        char *w = emit_shared_scratch(e, x.win_len + x.tgt_len + 8);
        if (!w) return;
        size_t q = 0;
        q = emit_elses_put(w, q, x.win, x.win_len);
        q = emit_elses_put(w, q, "(&", 2);
        q = emit_elses_put(w, q, x.tgt, x.tgt_len);
        q = emit_elses_put(w, q, ", ", 2);
        emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = tail_off, .skip = 0,
            .text = w, .text_len = q });
    }
}
