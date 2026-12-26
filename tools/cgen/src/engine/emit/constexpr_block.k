/*
   FILE: constexpr_block.k
   DESC: The block-scope `constexpr` of a function body
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/constexpr_block.k — the block-scope `constexpr` of a function body
 * (emit_internal.h; codegen design E5, backend §9.2, rules 4 to 6). Under C23 the
 * declaration goes out verbatim and nothing here runs. Under C11 each
 * `constexpr T N = INIT;` of a body becomes `static const T keel__N_<k>__chk =
 * INIT; (void)keel__N_<k>__chk;` on its own line (INIT parenthesized when it has
 * more than one token), the uses of N up to the `}` of its block become
 * keel__N_<k>, a `#define` of that macro goes on the lines before, and a
 * `#undef` after the block. The ordinal <k> counts the block constexprs of the
 * function in token order and restarts at each function (backend §2.3, rule 2). */
module emit.constexpr_block;
import emit.shared;
import emit.writer;
import_c <string.h>;
import_c "engine/emit/emit_types.h";



/* The `#define` of the constexpr at token c, with the cast binding tighter than
 * an initializer of more than one token (backend §9.2, rule 1). */
priv void put_define(Emit *e, const KAstNode *fn, size_t c) {
    const KAst *ast = e->ast;
    CbParts p;
    char name[NAME_CAP];
    size_t len;
    if (!emit.shared.cb_parts(ast, fn->body_end, c, &p) || !emit.shared.cb_name(ast, fn->body_end, c, name, sizeof name, &len)) {
        e->ok = false;
        return;
    }
    bool paren = p.semi > p.eq + 2;     /* more than one token of INIT */
    emit.shared.put_bytes(e, "#define ", 8);
    emit.shared.put_bytes(e, name, len);
    emit.shared.put_bytes(e, " ((", 3);
    emit.shared.put_range(e, c + 1, p.name);   /* T: the tokens between `constexpr` and N */
    emit.shared.put_bytes(e, ")", 1);
    if (paren) emit.shared.put_bytes(e, "(", 1);
    emit.shared.put_continued(e, p.eq + 1, p.semi);
    if (paren) emit.shared.put_bytes(e, ")", 1);
    emit.shared.put_bytes(e, ")\n", 2);
}

/* The `#undef` of every block constexpr that the `}` at token `close` ends: those
 * directly in its block (not in a nested one). */
priv void put_undefs(Emit *e, const KAstNode *fn, size_t close) {
    const KAst *ast = e->ast;
    size_t depth = 0, open = close;
    for (size_t j = close; j-- > fn->body_first - 1; ) {    /* the `{` that matches */
        if (emit.shared.text_is(emit.shared.tok(ast, j), "}")) depth++;
        else if (emit.shared.text_is(emit.shared.tok(ast, j), "{")) {
            if (depth == 0) { open = j; break; }
            depth--;
        }
    }
    depth = 0;
    for (size_t j = open + 1; j < close && e->ok; j++) {
        if (emit.shared.text_is(emit.shared.tok(ast, j), "{")) depth++;
        else if (emit.shared.text_is(emit.shared.tok(ast, j), "}")) depth--;
        else if (depth == 0 && emit.shared.text_is(emit.shared.tok(ast, j), "constexpr")) {
            char name[NAME_CAP];
            size_t len;
            if (!emit.shared.cb_name(ast, fn->body_end, j, name, sizeof name, &len)) { e->ok = false; return; }
            emit.shared.put_bytes(e, "#undef ", 7);
            emit.shared.put_bytes(e, name, len);
            emit.shared.put_bytes(e, "\n", 1);
        }
    }
}

/* the first token whose source offset is at least `off` (the tokens are in order) */
priv size_t first_tok_from(const KAst *ast, size_t off) {
    size_t lo = 0, hi = ast->tokens.len;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (emit.shared.tok_off(ast, mid) < off) lo = mid + 1; else hi = mid;
    }
    return lo;
}

/* The lines written before (pre) or after (post) the .k line `ln`, bytes [a, b):
 * the `#undef`s of the `}` that opens or closes a line, as a `}` that is the first
 * token of its line sits before it (pre) and any other after it (post, `ln + 1`);
 * the `#define`s of the constexprs on the line go before it. One call writes one
 * text, so the lines of a line are a single #line run. */
priv void lines_constblock(Emit *e, size_t ln, size_t a, size_t b, bool pre) {
    if (e->opt.c23 || !e->ok) return;
    const KAst *ast = e->ast;
    size_t ntok = ast->tokens.len;
    e->n = 0;
    for (size_t i = first_tok_from(ast, a); i < ntok && emit.shared.tok_off(ast, i) < b && e->ok; i++) {
        if (!emit.shared.text_is(emit.shared.tok(ast, i), "}")) continue;
        const KAstNode *fn = emit.shared.body_of(ast, i, true);
        if (!fn) continue;
        bool first = i == 0 || emit.shared.tok_end(ast, i - 1) <= emit.shared.line_start(e, emit.shared.tok_off(ast, i));
        if (first == pre) put_undefs(e, fn, i);
    }
    if (pre) {
        for (size_t i = first_tok_from(ast, a); i < ntok && emit.shared.tok_off(ast, i) < b && e->ok; i++) {
            if (!emit.shared.text_is(emit.shared.tok(ast, i), "constexpr")) continue;
            const KAstNode *fn = emit.shared.body_of(ast, i, false);
            if (fn) put_define(e, fn, i);
        }
    }
    if (e->ok && e->n > 0 && !emit.writer.at(&e->w, pre ? ln : ln + 1, (keel_slice_char){ e->n, e->buf }))
        e->ok = false;
}

void edits_constblock(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    if (e->opt.c23) return;
    const KAst *ast = e->ast;
    size_t c = fn->body_first;   /* with no `constexpr` in the body, no name in it is a use of one */
    while (c < fn->body_end && !emit.shared.text_is(emit.shared.tok(ast, c), "constexpr")) c++;
    if (c >= fn->body_end) return;
    for (size_t i = fn->body_first; i < fn->body_end && e->ok; i++) {
        size_t at = emit.shared.tok_off(ast, i);
        bool here = at >= a && at < b;
        if (!here && !emit.shared.text_is(emit.shared.tok(ast, i), "constexpr")) continue;
        if (emit.shared.text_is(emit.shared.tok(ast, i), "constexpr")) {
            /* the statement: `static const`, the checked name, the check after `;` */
            CbParts p;
            char name[NAME_CAP];
            size_t len;
            if (!emit.shared.cb_parts(ast, fn->body_end, i, &p) || !emit.shared.cb_name(ast, fn->body_end, i, name, sizeof name, &len)) {
                e->ok = false;
                return;
            }
            if (here)
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit.shared.tok(ast, i).len,
                    .name_tok = 0, .is_type = false, .text = "static const", .text_len = 12 });
            char *s = emit.shared.scratch(e, len + 5);
            if (!s) return;
            memcpy(s, name, len);
            memcpy(s + len, "__chk", 5);
            size_t name_at = emit.shared.tok_off(ast, p.name);
            if (name_at >= a && name_at < b)   /* the statement may span lines: each edit goes to its own */
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = name_at,
                    .skip = emit.shared.tok(ast, p.name).len, .name_tok = 0, .is_type = false, .text = s, .text_len = len + 5 });
            if (p.semi > p.eq + 2) {   /* more than one token of INIT: parenthesized (backend §9.2, rule 2) */
                size_t open = emit.shared.tok_off(ast, p.eq + 1), close = emit.shared.tok_end(ast, p.semi - 1);
                if (open >= a && open < b)
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = open, .skip = 0,
                        .name_tok = 0, .is_type = false, .text = "(", .text_len = 1 });
                if (close >= a && close < b)
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = close, .skip = 0,
                        .name_tok = 0, .is_type = false, .text = ")", .text_len = 1 });
            }
            char *t = emit.shared.scratch(e, len + 13);
            if (!t) return;
            memcpy(t, " (void)", 7);
            memcpy(t + 7, name, len);
            memcpy(t + 7 + len, "__chk;", 6);
            size_t semi_end = emit.shared.tok_end(ast, p.semi);
            if (semi_end >= a && semi_end <= b)
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = semi_end,
                    .skip = 0, .name_tok = 0, .is_type = false, .text = t, .text_len = len + 13 });
        } else if (emit.shared.is_ident(emit.shared.tok(ast, i))) {
            size_t decl;
            if (!emit.shared.cb_use(ast, fn, i, &decl)) continue;
            /* a use: the token is copied by emit.shared.put_range, which renames it */
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TOKS, .at = at, .skip = emit.shared.tok(ast, i).len,
                .name_tok = 0, .is_type = false, .tok_a = i, .tok_b = i + 1 });
        }
    }
}

bool handles_constblock(const KAst *ast, const KIsland *is) {
    (void)ast; (void)is;
    return false;
}

void pre_lines_constblock(Emit *e, size_t ln, size_t a, size_t b) {
    lines_constblock(e, ln, a, b, true);
}

void post_lines_constblock(Emit *e, size_t ln, size_t a, size_t b) {
    lines_constblock(e, ln, a, b, false);
}

/* C23 takes the block constexpr verbatim, so every function is supported. C11
 * lowers the form `constexpr T N = INIT;`, INIT over one line or more; any other form makes the
 * call UNSUPPORTED (refused, not copied into invalid C). */
bool supported_constblock(const Emit *e, const KAstNode *fn) {
    if (e->opt.c23) return true;
    CbParts p;
    for (size_t i = fn->body_first; i < fn->body_end; i++)
        if (emit.shared.text_is(emit.shared.tok(e->ast, i), "constexpr") && !emit.shared.cb_parts(e->ast, fn->body_end, i, &p))
            return false;
    return true;
}
