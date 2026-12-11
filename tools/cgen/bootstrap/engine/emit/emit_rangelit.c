/* emit/emit_rangelit.c — generated from emit/rangelit.k by cgen, C11 profile. */
#include "emit/emit_rangelit.h"
#include "emit/emit_shared.h"
#line 1 "emit/rangelit.k"























static bool emit_rangelit_word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}

static bool emit_rangelit_opens(const KAst *ast, size_t i) {
    return emit_rangelit_word(ast, i, "(") || emit_rangelit_word(ast, i, "[") || emit_rangelit_word(ast, i, "{");
}

static bool emit_rangelit_closes(const KAst *ast, size_t i) {
    return emit_rangelit_word(ast, i, ")") || emit_rangelit_word(ast, i, "]") || emit_rangelit_word(ast, i, "}");
}


static bool emit_rangelit_inside_square(const KAst *ast, size_t i, size_t lo) {
    size_t depth = 0;
    for (size_t j = i; j-- > lo; ) {
        if (emit_rangelit_closes(ast, j)) depth++;
        else if (emit_rangelit_opens(ast, j)) { if (!depth) return emit_rangelit_word(ast, j, "["); depth--; }
    }
    return false;
}



static size_t emit_rangelit_left_start(const KAst *ast, size_t dots, size_t lo) {
    size_t depth = 0, j = dots;
    while (j-- > lo) {
        if (emit_rangelit_closes(ast, j)) { depth++; continue; }
        if (emit_rangelit_opens(ast, j)) { if (!depth) return j + 1 < dots ? j + 1 : NO_TOKEN; depth--; continue; }
        if (depth) continue;
        if (emit_rangelit_word(ast, j, ":") || emit_rangelit_word(ast, j, ";") || emit_rangelit_word(ast, j, "?")) return NO_TOKEN;
        if (emit_rangelit_word(ast, j, "=") || emit_rangelit_word(ast, j, ",") || emit_rangelit_word(ast, j, "return")) return j + 1 < dots ? j + 1 : NO_TOKEN;
    }
    return NO_TOKEN;
}


static size_t emit_rangelit_right_end(const KAst *ast, size_t dots, size_t hi) {
    size_t depth = 0, j = dots + 1;
    for (; j < hi; j++) {
        if (emit_rangelit_opens(ast, j)) { depth++; continue; }
        if (emit_rangelit_closes(ast, j)) { if (!depth) break; depth--; continue; }
        if (!depth && (emit_rangelit_word(ast, j, ";") || emit_rangelit_word(ast, j, ","))) break;
    }
    return j > dots + 1 && j <= hi ? j - 1 : NO_TOKEN;
}

static bool emit_rangelit_one_line(const KAst *ast, size_t from, size_t to) {
    for (size_t p = from; p < to; p++)
        if (ast->source.ptr[p] == '\n') return false;
    return true;
}


static bool emit_rangelit_read_literal(const KAst *ast, const KAstNode *fn, size_t dots, size_t *l, size_t *r) {
    if (!emit_rangelit_word(ast, dots, "..") || dots < fn->body_first || dots >= fn->body_end) return false;
    if (emit_rangelit_inside_square(ast, dots, fn->body_first)) return false;
    *l = emit_rangelit_left_start(ast, dots, fn->body_first);
    *r = emit_rangelit_right_end(ast, dots, fn->body_end);
    if (*l == NO_TOKEN || *r == NO_TOKEN) return false;
    return emit_rangelit_one_line(ast, emit_shared_tok_off(ast, *l), emit_shared_tok_end(ast, *r));
}

static void emit_rangelit_put_text(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, size_t at, size_t skip,
                     const char *text, size_t len) {
    if (at >= a && at < b)
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = skip, .text = text, .text_len = len });
}

void emit_rangelit_edits_rangelit(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t i = fn->body_first; i < fn->body_end; i++) {
        size_t l, r;
        if (!emit_rangelit_read_literal(ast, fn, i, &l, &r)) continue;
        emit_rangelit_put_text(e, ed, cnt, a, b, emit_shared_tok_off(ast, l), 0, "keel_range_of(", 14);

        bool inclusive = token_is_inclusive_dots(emit_shared_tok(ast, i));
        emit_rangelit_put_text(e, ed, cnt, a, b, emit_shared_tok_off(ast, i), emit_shared_tok(ast, i).len, inclusive ? ", keel_inclusive(" : ", ", inclusive ? 17 : 2);
        emit_rangelit_put_text(e, ed, cnt, a, b, emit_shared_tok_end(ast, r), 0, inclusive ? "))" : ")", inclusive ? 2 : 1);
    }
}
