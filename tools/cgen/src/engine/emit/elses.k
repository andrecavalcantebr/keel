/*
   FILE: elses.k
   DESC: The `else` of a result
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/elses.k — the `else` of a result (emit_internal.h; codegen design E5:
 * one file per construction; spec §4.10, backend §5.12). The statement goes out as
 * written, and the test follows it on the same line:
 *
 *   exit:     `T x = e else tail;`  ->  `T x = e; if (F(x)) tail;`
 *   default:  `T x = e else v;`    ->  `T x = e; if (F(x)) W(&x, v);`
 *
 * where F is the `failed` symbol of the island's detail, and W its `win` symbol
 * (marked `&1`: the first argument takes `&`). The `else` token is the island's
 * anchor. The edits are: the bytes from the end of the token before `else` up to
 * the tail (`else`, its blanks) become `; if (F(x)) ` (and `W(&x, ` for default);
 * the `;` that ends a default value gets the `)` that closes W.
 *
 * A tail on a line after the `else` (backend §5.12 r2) is not joined to it: the
 * edit stops at the end of the `else` line, the line break stays, and the tail is
 * emitted as its own line. The header is then `; if (F(x))`, with no blank after.
 * A default's W(&x, then goes in front of the value on that line (edits_else_tail),
 * with the value's indentation as written; a `;` on a later line gets its `)` there too.
 *
 * Refused (handles_else answers false, and the module is refused with
 * implementation-limit): a detail that does not read as the form above, a win
 * without `&1`, an `else` with no token after it, and a default with no `;` that
 * ends it. */
module emit.elses;
import_c <string.h>;
import emit.shared;
import_c "engine/emit/emit_types.h";

#define NO_TOKEN ((size_t)-1)
#define EMIT_ARROW "\xE2\x86\x92"

/* the parts of an `else` detail: `<target> (<type>) exit|default → <F> [<W> [&1]]` */
typedef struct {
    const char *tgt; size_t tgt_len;    /* the written target: `v`, `s` */
    bool exit;                          /* `exit`: the tail is a statement */
    const char *fail; size_t fail_len;  /* the `failed` symbol */
    const char *win; size_t win_len;    /* the `win` symbol (default only) */
    size_t semi;                        /* the end of a default value */
} ElseParts;

priv bool read_parts(const KAst *ast, const KIsland *is, ElseParts *x) {
    const char *t = keel_buffer_char_ptr(&ast->island_text, is->text);
    size_t len = is->text_len, arrow = len;
    for (size_t k = 0; k + 3 <= len; k++)
        if (memcmp(t + k, EMIT_ARROW, 3) == 0) { arrow = k; break; }
    if (arrow == len) return false;
    size_t l = arrow;
    while (l > 0 && t[l - 1] == ' ') l--;
    /* the mode is the last word before the arrow */
    size_t sp = l;
    while (sp > 0 && t[sp - 1] != ' ') sp--;
    size_t mode_len = l - sp;
    if (mode_len == 4 && memcmp(t + sp, "exit", 4) == 0) x->exit = true;
    else if (mode_len == 7 && memcmp(t + sp, "default", 7) == 0) x->exit = false;
    else return false;
    /* the target is the first word */
    size_t tg = 0;
    while (tg < l && t[tg] != ' ') tg++;
    x->tgt = t; x->tgt_len = tg;
    if (tg == 0 || sp <= tg) return false;
    /* the symbols after the arrow */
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
    /* what follows the win symbol: nothing, or `&1` (the first argument, the target, by address) */
    size_t marks_len = len - e;
    bool amp = marks_len == 2 && memcmp(t + e, "&1", 2) == 0;
    if (x->exit) return x->win == NULL && marks_len == 0;
    return x->win != NULL && amp;
}

/* the `;` that ends the default value after `else` (token at + 1), at depth 0, or NO_TOKEN */
priv size_t value_end(const KAst *ast, size_t at) {
    size_t depth = 0;
    for (size_t i = at + 1; i < ast->tokens.len; i++) {
        KToken t = emit.shared.tok(ast, i);
        if (emit.shared.text_is(t, "(") || emit.shared.text_is(t, "[") || emit.shared.text_is(t, "{")) depth++;
        else if (emit.shared.text_is(t, ")") || emit.shared.text_is(t, "]") || emit.shared.text_is(t, "}")) {
            if (depth == 0) return NO_TOKEN;
            depth--;
        } else if (depth == 0 && emit.shared.text_is(t, ";")) return i;
    }
    return NO_TOKEN;
}

/* true when no line break lies between token i and token j (i before j) */
priv bool same_line(const KAst *ast, size_t i, size_t j) {
    size_t from = emit.shared.tok_end(ast, i), to = emit.shared.tok_off(ast, j);
    return memchr(ast->source.ptr + from, '\n', to - from) == NULL;
}

priv bool analyze_else(const KAst *ast, const KIsland *is, ElseParts *x) {
    if (is->kind != K_ISLAND_ELSE || is->anchor + 1 >= ast->tokens.len) return false;
    if (!emit.shared.text_is(emit.shared.tok(ast, is->anchor), "else")) return false;
    if (!read_parts(ast, is, x)) return false;
    x->semi = x->exit ? NO_TOKEN : value_end(ast, is->anchor);
    return x->exit || x->semi != NO_TOKEN;
}

bool handles_else(const KAst *ast, const KIsland *is) {
    ElseParts x;
    return analyze_else(ast, is, &x);
}

priv size_t put(char *w, size_t q, const char *s, size_t n) {
    memcpy(w + q, s, n);
    return q + n;
}

void edits_else(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        ElseParts x;
        if (!analyze_else(ast, is, &x)) continue;
        size_t at = is->anchor;
        if (at < fn->first || at >= fn->end) continue;
        size_t at_off = emit.shared.tok_off(ast, at), tail_off = emit.shared.tok_off(ast, at + 1);
        bool else_here = at_off >= a && at_off < b;

        /* the header, on the `else` line: from the end of the token before `else` up to
         * the tail, or to the end of the `else` line when the tail is on a later line
         * (then the edit must not span the line break: emit_range would skip the tail's
         * line). The tail's W(&x, goes on the tail's line, below. */
        if (else_here) {
            const char *s = ast->source.ptr;
            size_t from = emit.shared.tok_end(ast, at - 1), to = tail_off;
            bool tail_here = to < b;
            if (!tail_here) {
                to = b;
                if (s[to - 1] == '\n') to--;
            }
            size_t need = x.fail_len + x.tgt_len + (x.exit ? 0 : x.win_len + x.tgt_len) + 32;
            char *w = emit.shared.scratch(e, need);
            if (!w) return;
            size_t q = 0;
            q = put(w, q, "; if (", 6);
            q = put(w, q, x.fail, x.fail_len);
            q = put(w, q, "(", 1);
            q = put(w, q, x.tgt, x.tgt_len);
            q = put(w, q, "))", 2);
            if (tail_here) q = put(w, q, " ", 1);
            if (!x.exit && tail_here) {
                q = put(w, q, x.win, x.win_len);
                q = put(w, q, "(&", 2);
                q = put(w, q, x.tgt, x.tgt_len);
                q = put(w, q, ", ", 2);
            }
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = from, .skip = to - from,
                .text = w, .text_len = q });
        }

        /* the default value ends with the `;` of the statement: W's `)` goes before it,
         * on whichever line the `;` is */
        if (!x.exit) {
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, x.semi), .skip = 0,
                .text = ")", .text_len = 1 });
        }
    }
}

/* The W(&x, of a default whose value starts a line of its own (the tail is on a later line
 * than the `else`): written here, on the tail's line, in front of the value. It is a separate
 * pass, run after uses.k (emit/core.k): uses.k drops the edits inside a foreign call it rewrites,
 * and an insertion at the call's first token is one of them. */
void edits_else_tail(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        ElseParts x;
        if (!analyze_else(ast, is, &x)) continue;
        size_t at = is->anchor;
        if (at < fn->first || at >= fn->end) continue;
        if (x.exit || same_line(ast, at, at + 1)) continue;
        size_t tail_off = emit.shared.tok_off(ast, at + 1);
        if (tail_off < a || tail_off >= b) continue;
        char *w = emit.shared.scratch(e, x.win_len + x.tgt_len + 8);
        if (!w) return;
        size_t q = 0;
        q = put(w, q, x.win, x.win_len);
        q = put(w, q, "(&", 2);
        q = put(w, q, x.tgt, x.tgt_len);
        q = put(w, q, ", ", 2);
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = tail_off, .skip = 0,
            .text = w, .text_len = q });
    }
}
