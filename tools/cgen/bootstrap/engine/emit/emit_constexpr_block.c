/* emit/emit_constexpr_block.c — generated from emit/constexpr_block.k by cgen, C11 profile. */
#include "emit/emit_constexpr_block.h"
#include "emit/emit_shared.h"
#include "emit/emit_writer.h"
#line 1 "emit/constexpr_block.k"


























static void emit_constexpr_block_put_define(Emit *e, const KAstNode *fn, size_t c) {
    const KAst *ast = e->ast;
    CbParts p;
    char name[NAME_CAP];
    size_t len;
    if (!emit_shared_cb_parts(ast, fn->body_end, c, &p) || !emit_shared_cb_name(ast, fn->body_end, c, name, sizeof name, &len)) {
        e->ok = false;
        return;
    }
    bool paren = p.semi > p.eq + 2;
    emit_shared_put_bytes(e, "#define ", 8);
    emit_shared_put_bytes(e, name, len);
    emit_shared_put_bytes(e, " ((", 3);
    emit_shared_put_range(e, c + 1, p.name);
    emit_shared_put_bytes(e, ")", 1);
    if (paren) emit_shared_put_bytes(e, "(", 1);
    emit_shared_put_continued(e, p.eq + 1, p.semi);
    if (paren) emit_shared_put_bytes(e, ")", 1);
    emit_shared_put_bytes(e, ")\n", 2);
}



static void emit_constexpr_block_put_undefs(Emit *e, const KAstNode *fn, size_t close) {
    const KAst *ast = e->ast;
    size_t depth = 0, open = close;
    for (size_t j = close; j-- > fn->body_first - 1; ) {
        if (emit_shared_text_is(emit_shared_tok(ast, j), "}")) depth++;
        else if (emit_shared_text_is(emit_shared_tok(ast, j), "{")) {
            if (depth == 0) { open = j; break; }
            depth--;
        }
    }
    depth = 0;
    for (size_t j = open + 1; j < close && e->ok; j++) {
        if (emit_shared_text_is(emit_shared_tok(ast, j), "{")) depth++;
        else if (emit_shared_text_is(emit_shared_tok(ast, j), "}")) depth--;
        else if (depth == 0 && emit_shared_text_is(emit_shared_tok(ast, j), "constexpr")) {
            char name[NAME_CAP];
            size_t len;
            if (!emit_shared_cb_name(ast, fn->body_end, j, name, sizeof name, &len)) { e->ok = false; return; }
            emit_shared_put_bytes(e, "#undef ", 7);
            emit_shared_put_bytes(e, name, len);
            emit_shared_put_bytes(e, "\n", 1);
        }
    }
}


static size_t emit_constexpr_block_first_tok_from(const KAst *ast, size_t off) {
    size_t lo = 0, hi = ast->tokens.len;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (emit_shared_tok_off(ast, mid) < off) lo = mid + 1; else hi = mid;
    }
    return lo;
}






static void emit_constexpr_block_lines_constblock(Emit *e, size_t ln, size_t a, size_t b, bool pre) {
    if (e->opt.c23 || !e->ok) return;
    const KAst *ast = e->ast;
    size_t ntok = ast->tokens.len;
    e->n = 0;
    for (size_t i = emit_constexpr_block_first_tok_from(ast, a); i < ntok && emit_shared_tok_off(ast, i) < b && e->ok; i++) {
        if (!emit_shared_text_is(emit_shared_tok(ast, i), "}")) continue;
        const KAstNode *fn = emit_shared_body_of(ast, i, true);
        if (!fn) continue;
        bool first = i == 0 || emit_shared_tok_end(ast, i - 1) <= emit_shared_line_start(e, emit_shared_tok_off(ast, i));
        if (first == pre) emit_constexpr_block_put_undefs(e, fn, i);
    }
    if (pre) {
        for (size_t i = emit_constexpr_block_first_tok_from(ast, a); i < ntok && emit_shared_tok_off(ast, i) < b && e->ok; i++) {
            if (!emit_shared_text_is(emit_shared_tok(ast, i), "constexpr")) continue;
            const KAstNode *fn = emit_shared_body_of(ast, i, false);
            if (fn) emit_constexpr_block_put_define(e, fn, i);
        }
    }
    if (e->ok && e->n > 0 && !emit_writer_at(&e->w, pre ? ln : ln + 1, (keel_slice_char){ e->n, e->buf }))
        e->ok = false;
}

void emit_constexpr_block_edits_constblock(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    if (e->opt.c23) return;
    const KAst *ast = e->ast;
    size_t c = fn->body_first;
    while (c < fn->body_end && !emit_shared_text_is(emit_shared_tok(ast, c), "constexpr")) c++;
    if (c >= fn->body_end) return;
    for (size_t i = fn->body_first; i < fn->body_end && e->ok; i++) {
        size_t at = emit_shared_tok_off(ast, i);
        bool here = at >= a && at < b;
        if (!here && !emit_shared_text_is(emit_shared_tok(ast, i), "constexpr")) continue;
        if (emit_shared_text_is(emit_shared_tok(ast, i), "constexpr")) {

            CbParts p;
            char name[NAME_CAP];
            size_t len;
            if (!emit_shared_cb_parts(ast, fn->body_end, i, &p) || !emit_shared_cb_name(ast, fn->body_end, i, name, sizeof name, &len)) {
                e->ok = false;
                return;
            }
            if (here)
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok(ast, i).len,
                    .name_tok = 0, .is_type = false, .text = "static const", .text_len = 12 });
            char *s = emit_shared_scratch(e, len + 5);
            if (!s) return;
            memcpy(s, name, len);
            memcpy(s + len, "__chk", 5);
            size_t name_at = emit_shared_tok_off(ast, p.name);
            if (name_at >= a && name_at < b)
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = name_at,
                    .skip = emit_shared_tok(ast, p.name).len, .name_tok = 0, .is_type = false, .text = s, .text_len = len + 5 });
            if (p.semi > p.eq + 2) {
                size_t open = emit_shared_tok_off(ast, p.eq + 1), close = emit_shared_tok_end(ast, p.semi - 1);
                if (open >= a && open < b)
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = open, .skip = 0,
                        .name_tok = 0, .is_type = false, .text = "(", .text_len = 1 });
                if (close >= a && close < b)
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = close, .skip = 0,
                        .name_tok = 0, .is_type = false, .text = ")", .text_len = 1 });
            }
            char *t = emit_shared_scratch(e, len + 13);
            if (!t) return;
            memcpy(t, " (void)", 7);
            memcpy(t + 7, name, len);
            memcpy(t + 7 + len, "__chk;", 6);
            size_t semi_end = emit_shared_tok_end(ast, p.semi);
            if (semi_end >= a && semi_end <= b)
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = semi_end,
                    .skip = 0, .name_tok = 0, .is_type = false, .text = t, .text_len = len + 13 });
        } else if (emit_shared_is_ident(emit_shared_tok(ast, i))) {
            size_t decl;
            if (!emit_shared_cb_use(ast, fn, i, &decl)) continue;

            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TOKS, .at = at, .skip = emit_shared_tok(ast, i).len,
                .name_tok = 0, .is_type = false, .tok_a = i, .tok_b = i + 1 });
        }
    }
}

bool emit_constexpr_block_handles_constblock(const KAst *ast, const KIsland *is) {
    (void)ast; (void)is;
    return false;
}

void emit_constexpr_block_pre_lines_constblock(Emit *e, size_t ln, size_t a, size_t b) {
    emit_constexpr_block_lines_constblock(e, ln, a, b, true);
}

void emit_constexpr_block_post_lines_constblock(Emit *e, size_t ln, size_t a, size_t b) {
    emit_constexpr_block_lines_constblock(e, ln, a, b, false);
}




bool emit_constexpr_block_supported_constblock(const Emit *e, const KAstNode *fn) {
    if (e->opt.c23) return true;
    CbParts p;
    for (size_t i = fn->body_first; i < fn->body_end; i++)
        if (emit_shared_text_is(emit_shared_tok(e->ast, i), "constexpr") && !emit_shared_cb_parts(e->ast, fn->body_end, i, &p))
            return false;
    return true;
}
