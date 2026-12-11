/*
   FILE: defers.k
   DESC: `defer` of a function body
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/defers.k — `defer` of a function body (emit_types.h; codegen
 * design E5, backend §5.5, degrees D1 and D2). The registration goes out (an
 * empty line for `defer` and `defer [later]`; a struct copy for `defer [now ...]`),
 * and every exit runs the bodies of the defers registered before it, in reverse
 * order of registration (backend §5.5, rules 1 and 4):
 *
 *   - the natural end of a block: its `}` gets one line per defer, still
 *     pending, that block registered (D1);
 *   - the function's own scope, with a `return` as its only exit (RET_INLINE):
 *     the cleanup goes in the `return`'s own line, between braces (§5.5.2);
 *   - the function's own scope, with two exits or more (RET_LADDER): the
 *     `return` stores its value in keel__rv0 and jumps to a label, and the
 *     labels of that scope's own defers are a ladder before the closing `}` of
 *     the function (§5.5.2, rules 1 and 5). A `void` function has no keel__rv0:
 *     `return;` becomes `goto keel__e<k>;` and the ladder ends in the `}`.
 *   - a `defer` of an inner block: always inline at every exit of that block —
 *     `break`, `continue`, `goto` and `return` alike — never carried by the
 *     ladder (§5.5.2, rule 6). A `return` that also leaves a RET_LADDER
 *     function's own scope runs the inner cleanup inline and then jumps to the
 *     ladder, which runs the outer one.
 *   - `break`, `continue` and `goto`: inline wherever they exit, up to the
 *     target they jump to — the innermost loop (or switch, for `break`) for a
 *     `break`/`continue`, the block holding the label for a `goto` (§5.5, rule
 *     1; §5.5.2, rules 1 and 2). A `goto` into a scope is refused before the
 *     emitter runs (`jump-over-defer`, linguagem §4.6); a `goto` out of one
 *     always has somewhere to land, because the label it names is the walk's
 *     own evidence that the jump leaves to an enclosing block.
 *
 * The body is copied as the author wrote it (backend §5.5, rule 4): a block in
 * braces, a statement over several lines, a comment, an index. Each line of the
 * body is one cleanup line, mapped to its own .k line through EDIT_LINES (D61),
 * and each line of a multi-line `defer` statement leaves its own line. Refused
 * (handles_defer answers false, and the module is refused with
 * implementation-limit): a `defer` outside a function; a `}` that is not the first
 * token of its line; a `break` or `continue` with no loop to leave; a `goto`
 * whose label is not in the function, or whose block does not enclose it; and a
 * `return` that does not fit its mode (multi-line, for the function's own
 * RET_INLINE: its expression is rebuilt, with its indices, by put_expr). The
 * tokens of a defer body are opaque to the scans of exits and blocks (in_body). */
module emit.defers;
import emit.defer_scope;
import emit.indexing;
import emit.matches;
import emit.shared;
import_c <string.h>;
import_c "engine/emit/emit_types.h";
import_c "engine/lexer/lexer.h";

#define NO_TOKEN ((size_t)-1)
#define MAX_CAP 8           /* the entries of one `[now ...]` list */

priv bool word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit.shared.text_is(emit.shared.tok(ast, i), s);
}

/* one entry of `[now T name]`: the type's tokens [type_first, type_end), and the name token */
typedef struct { size_t type_first, type_end, name; } Cap;

/* a `defer` statement, read from the tokens */
typedef struct {
    size_t body;            /* the body's first token */
    size_t semi;            /* the statement's last token: its `;`, or the `}` of a block */
    bool now;               /* a `[now ...]` capture */
    Cap cap[MAX_CAP];
    size_t ncap;
} Defer;

/* how the exits of a function with defers are lowered */
typedef enum { RET_NONE, RET_INLINE, RET_LADDER } RetMode;

typedef struct {
    RetMode mode;
    bool ok;                /* false: the function is refused */
    bool ends_ret;          /* the body ends in a `return`: the natural end is no exit */
    bool any;               /* at least one `defer`, anywhere in the body (own scope or inner) */
} DeferPlan;

/* Whether the defer at token j is still pending at the exit at token p, whose
 * target block is `target` (the function's `{` for a `return`, the loop's `{`
 * for a jump): its block is target or inside it, and encloses p (j < p). */
priv bool pending_at(const KAst *ast, const KAstNode *fn, size_t j, size_t p, size_t target) {
    size_t o = emit.defer_scope.block_open(ast, j, fn->body_first - 1);
    if (o == NO_TOKEN || o < target) return false;
    size_t c = emit.defer_scope.block_close(ast, o);
    return c == NO_TOKEN || c > p;
}

/* the number of defers that are pending at the exit at token p (see pending_at) */
priv size_t pending_count(const KAst *ast, const KAstNode *fn, size_t p, size_t target) {
    size_t n = 0;
    for (size_t j = fn->body_first; j < p; j++)
        if (word(ast, j, "defer") && pending_at(ast, fn, j, p, target)) n++;
    return n;
}

/* The defers of an inner block that are pending at the exit at token p: they go
 * inline even when the function's own scope has a ladder (backend §5.5.2, r6). */
priv size_t inner_pending(const KAst *ast, const KAstNode *fn, size_t p) {
    size_t lo = fn->body_first - 1, n = 0;
    for (size_t j = fn->body_first; j < p; j++)
        if (word(ast, j, "defer") && !emit.defer_scope.at_fn_scope(ast, fn, j) && pending_at(ast, fn, j, p, lo)) n++;
    return n;
}

/* The label of the ladder an exit at token p jumps to: the ordinal of the last
 * defer of the function's own scope registered before it, or NO_TOKEN when none
 * is (the exit precedes every one of them). */
priv size_t ladder_label(const KAst *ast, const KAstNode *fn, size_t p) {
    size_t found = NO_TOKEN;
    for (size_t j = fn->body_first; j < p; j++)
        if (word(ast, j, "defer") && emit.defer_scope.at_fn_scope(ast, fn, j)) found = j;
    return found;
}

/* whether token `tok` is the first token of its line (only blanks before it) */
priv bool first_on_line(const KAst *ast, size_t tok) {
    const char *s = ast->source.ptr;
    size_t p = emit.shared.tok_off(ast, tok);
    while (p > 0 && (s[p - 1] == ' ' || s[p - 1] == '\t')) p--;
    return p == 0 || s[p - 1] == '\n';
}

/* whether the source bytes [from, to) are one line, with no comment in them */
priv bool plain_span(const KAst *ast, size_t from, size_t to) {
    const char *s = ast->source.ptr;
    for (size_t p = from; p < to; p++) {
        if (s[p] == '\n') return false;
        if (s[p] == '/' && p + 1 < to && (s[p + 1] == '/' || s[p + 1] == '*')) return false;
    }
    return true;
}

/* The `;` that ends the statement starting at tok, before the body's `}`; NO_TOKEN
 * when a brace comes first (a block, or a compound literal, is not a simple statement). */
priv size_t stmt_semi(const KAst *ast, const KAstNode *fn, size_t tok) {
    for (size_t j = tok; j < fn->body_end; j++) {
        if (word(ast, j, ";")) return j;
        if (word(ast, j, "{") || word(ast, j, "}")) return NO_TOKEN;
    }
    return NO_TOKEN;
}

/* Reads the `defer` at token kw: `defer [later] body`, `defer body` or
 * `defer [now T1 a, T2 b] body`, where the body is a block `{ ... }` (matched
 * braces) or one simple statement up to its `;`. False for every other form. */
priv bool analyze(Emit *e, const KAst *ast, size_t kw, Defer *d) {
    if (!word(ast, kw, "defer")) return false;
    d->now = false;
    d->ncap = 0;
    size_t body = kw + 1;
    if (word(ast, kw + 1, "[")) {
        size_t close = emit.defer_scope.close_square(ast, kw + 1);
        if (close == NO_TOKEN) return false;
        if (word(ast, kw + 2, "later")) {
            if (close != kw + 3) return false;
        } else if (word(ast, kw + 2, "now")) {
            d->now = true;
            size_t st = kw + 3, depth = 0;
            for (size_t j = kw + 3; j <= close; j++) {
                if (j < close && (word(ast, j, "(") || word(ast, j, "[") || word(ast, j, "{"))) depth++;
                else if (j < close && (word(ast, j, ")") || word(ast, j, "]") || word(ast, j, "}"))) {
                    if (depth == 0) return false;
                    depth--;
                } else if (j == close || (depth == 0 && word(ast, j, ","))) {
                    /* an entry is a type (one or more tokens) and a name, the last token */
                    if (j < st + 2 || !emit.defer_scope.word_like(ast, j - 1)) return false;
                    if (d->ncap == MAX_CAP) { emit.shared.note_cap(e, "!a `defer [now ...]` with more than 8 entries: the emitter holds 8 (MAX_CAP in engine/emit/defers.k); capture fewer names, or one struct"); return false; }
                    d->cap[d->ncap++] = (Cap){ st, j - 1, j - 1 };
                    st = j + 1;
                }
            }
        } else return false;
        body = close + 1;
    }
    size_t semi = NO_TOKEN;
    if (word(ast, body, "{")) {
        /* a block: its matching `}` ends the statement, and no `;` follows it */
        size_t depth = 0;
        for (size_t j = body; j < ast->tokens.len && semi == NO_TOKEN; j++) {
            if (word(ast, j, "{")) depth++;
            else if (word(ast, j, "}")) {
                if (depth == 1) semi = j;
                depth--;
            }
        }
    } else {
        /* a simple statement: up to its `;`, with no brace in it (a compound literal is refused) */
        for (size_t j = body; j < ast->tokens.len; j++) {
            if (word(ast, j, ";")) { semi = j; break; }
            if (word(ast, j, "{") || word(ast, j, "}")) return false;
        }
    }
    if (semi == NO_TOKEN || semi <= body) return false;
    d->body = body;
    d->semi = semi;
    return true;
}

/* Whether token t is inside the body of a `defer` of fn (after its keyword, up to
 * the body's last token). The scans of exits and blocks treat that span as opaque:
 * a `{`, `}`, `break` or `return` in a body is not a statement of the function. */
priv bool in_body(const KAst *ast, const KAstNode *fn, size_t t) {
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->kind != K_ISLAND_DEFER || is->anchor < fn->body_first || is->anchor >= fn->body_end) continue;
        if (t <= is->anchor) continue;
        Defer d;
        if (analyze(NULL, ast, is->anchor, &d) && t >= d.body && t <= d.semi) return true;
    }
    return false;
}

/* the number of blanks (spaces and tabs) right before token kw, on its line */
priv size_t indent_before(const KAst *ast, size_t kw) {
    const char *s = ast->source.ptr;
    size_t p = emit.shared.tok_off(ast, kw), n = 0;
    while (n < p && (s[p - n - 1] == ' ' || s[p - n - 1] == '\t')) n++;
    return n;
}

/* the blanks at the start of the line holding tok: their count, and the offset of the line */
priv size_t line_blanks(const KAst *ast, size_t tok, size_t *start) {
    const char *s = ast->source.ptr;
    size_t p = emit.shared.tok_off(ast, tok), q = p;
    while (q > 0 && s[q - 1] != '\n') q--;
    size_t n = 0;
    while (q + n < p && (s[q + n] == ' ' || s[q + n] == '\t')) n++;
    *start = q;
    return n;
}

/* the .k line of token tok (1-based, as the writer counts) */
priv size_t line_no(const KAst *ast, size_t tok) {
    const char *s = ast->source.ptr;
    size_t p = emit.shared.tok_off(ast, tok), n = 1;
    for (size_t i = 0; i < p; i++) if (s[i] == '\n') n++;
    return n;
}

/* the captures `keel__c<N>` of the function (backend §2.3, rule 2: a counter
 * per function, shared with the `foreach` over a container) */
priv size_t capture_ordinal(const KAst *ast, const KAstNode *fn, size_t kw) {
    return emit.shared.capture_ordinal(ast, fn, kw);
}

/* the number of defers of the body that start before token t: the ordinal of
 * the last one of them is this number minus one (keel__e<N>, backend §5.5.2) */
priv size_t defers_before(const KAst *ast, const KAstNode *fn, size_t t) {
    size_t k = 0;
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind == K_ISLAND_DEFER && is->anchor >= fn->body_first && is->anchor < fn->body_end &&
            is->anchor < t) k++;
    }
    return k;
}

/* the first token of the return type: the visibility word, if any, is not part of it */
priv size_t ret_first(const KAst *ast, const KAstNode *fn) {
    return emit.shared.is_visibility(emit.shared.tok(ast, fn->first)) ? fn->first + 1 : fn->first;
}

priv bool is_void(const KAst *ast, const KAstNode *fn) {
    size_t t = ret_first(ast, fn);
    return t + 1 == fn->name_first && word(ast, t, "void");
}

/* whether the body ends in a `return` that is a statement of the body itself (the
 * natural end is then not an exit); r is the last `return` of the body */
priv bool ends_in_return(const KAst *ast, const KAstNode *fn, size_t r) {
    size_t lo = fn->body_first - 1;
    if (r == NO_TOKEN || emit.defer_scope.block_open(ast, r, lo) != lo) return false;
    if (!(word(ast, r - 1, ";") || word(ast, r - 1, "}") || word(ast, r - 1, "{"))) return false;
    size_t semi = stmt_semi(ast, fn, r);
    return semi != NO_TOKEN && semi + 1 == fn->body_end;
}

/* How the exits of fn are lowered (backend §5.5.2). A `return` is an exit; the
 * natural end is one too unless the body ends in a `return`. One exit is an
 * inline cleanup; two or more are the ladder. Also checks the shape of each
 * `return` for its mode. */
priv DeferPlan plan_of(const KAst *ast, const KAstNode *fn) {
    DeferPlan p = { RET_NONE, true, false, false };
    bool any = false, own = false;
    size_t first_reg = fn->body_end;   /* the first registration of the function's own scope */
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind != K_ISLAND_DEFER || is->anchor < fn->body_first || is->anchor >= fn->body_end) continue;
        any = true;
        if (!emit.defer_scope.at_fn_scope(ast, fn, is->anchor)) continue;   /* an inner block is always inline (rule 6) */
        own = true;
        if (is->anchor < first_reg) first_reg = is->anchor;
    }
    p.any = any;
    if (!any) return p;
    /* a break or continue must leave a loop (or a switch, for break); a goto must
     * leave to a block that encloses it */
    for (size_t i = fn->body_first; i < fn->body_end; i++) {
        if (!word(ast, i, "break") && !word(ast, i, "continue") && !word(ast, i, "goto")) continue;
        if (in_body(ast, fn, i)) continue;
        if (emit.matches.jump_target(ast, fn, i).kind == K_EM_JUMP_INVALID) { p.ok = false; return p; }
    }
    /* The mode is the function's own scope: its exits are the `return`s and the
     * natural end, and a jump never leaves it (backend §5.5.2, rules 1 and 6). */
    size_t nret = 0, last = NO_TOKEN;
    if (own)
        for (size_t i = first_reg; i < fn->body_end; i++)   /* a `return` before the first registration is no exit of it */
            if (word(ast, i, "return") && !in_body(ast, fn, i)) { nret++; last = i; }
    bool void_fn = is_void(ast, fn);
    p.ends_ret = nret > 0 && ends_in_return(ast, fn, last);
    if (!own || nret == 0) p.mode = RET_NONE;   /* only the D1 cleanup at the `}` */
    else if (nret == 1 && p.ends_ret) p.mode = RET_INLINE;
    else p.mode = RET_LADDER;
    for (size_t r = fn->body_first; r < fn->body_end; r++) {
        if (!word(ast, r, "break") && !word(ast, r, "continue") && !word(ast, r, "return")) continue;
        if (in_body(ast, fn, r)) continue;
        if (word(ast, r, "break") || word(ast, r, "continue")) {
            /* the statement is `break;` or `continue;`, nothing else */
            if (stmt_semi(ast, fn, r) != r + 1) { p.ok = false; return p; }
            continue;
        }
        size_t semi = stmt_semi(ast, fn, r);
        if (semi == NO_TOKEN) { p.ok = false; return p; }
        /* `return;` in a void function, `return expr;` in any other */
        if ((semi == r + 1) != void_fn) { p.ok = false; return p; }
        /* a `return` whose cleanup is inline has its expression rebuilt from the
         * tokens (put_expr): it must be one line, without comment */
        if (p.mode != RET_LADDER || inner_pending(ast, fn, r) > 0) {
            if (!plain_span(ast, emit.shared.tok_off(ast, r), emit.shared.tok_end(ast, semi))) { p.ok = false; return p; }
        }
    }
    return p;
}

/* ---- text built into e->buf (the line builder; empty while edits are computed) ---- */

priv void put_uint(Emit *e, size_t v) {
    char dig[24];
    size_t n = 0;
    do { dig[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) emit.shared.put_bytes(e, &dig[--n], 1);
}

priv void put_name(Emit *e, size_t tok) {
    KToken t = emit.shared.tok(e->ast, tok);
    emit.shared.put_bytes(e, t.ptr, t.len);
}

/* the return type of fn, renamed as in the C text (emit.shared.put_range) */
priv void put_rettype(Emit *e, const KAstNode *fn) {
    emit.shared.put_range(e, ret_first(e->ast, fn), fn->name_first);
}

/* one cleanup record of an EDIT_LINES payload: `L<line>|` for the .k line ln; the
 * caller writes the text and then close_record */
priv void open_record_line(Emit *e, size_t ln) {
    emit.shared.put_bytes(e, "L", 1);
    put_uint(e, ln);
    emit.shared.put_bytes(e, "|", 1);
}

/* the record of the defer at kw: its .k line is the line of the keyword */
priv void open_record(Emit *e, size_t kw) { open_record_line(e, line_no(e->ast, kw)); }

priv void close_record(Emit *e) { emit.shared.put_bytes(e, "\n", 1); }

/* The bytes [p, q) of a defer body into e->buf, token by token: the gaps as written
 * (a line break ends the record and starts the next, mapped to the next .k line, ln),
 * and each token whose start is in [p, q) renamed as in the C text (emit.shared.put_range);
 * under [now], a captured name becomes keel__c<n>.<name> (not after `.` or `->`). */
priv void put_body_bytes(Emit *e, const Defer *d, size_t n, size_t p, size_t q, size_t *ln) {
    const KAst *ast = e->ast;
    for (size_t i = d->body; i <= d->semi && e->ok; i++) {
        size_t off = emit.shared.tok_off(ast, i);
        if (i > d->body) {
            size_t g0 = emit.shared.tok_end(ast, i - 1);
            for (size_t b = g0; b < off; b++) {
                if (b < p || b >= q) continue;
                if (ast->source.ptr[b] == '\n') {
                    close_record(e);
                    open_record_line(e, ++*ln);
                } else {
                    emit.shared.put_bytes(e, ast->source.ptr + b, 1);
                }
            }
        }
        if (off < p || off >= q) continue;
        bool member = i > d->body && (word(ast, i - 1, ".") || word(ast, i - 1, "->"));
        bool captured = false;
        if (d->now && !member)
            for (size_t c = 0; c < d->ncap && !captured; c++)
                captured = emit.defer_scope.same_text(emit.shared.tok(ast, i), emit.shared.tok(ast, d->cap[c].name));
        if (captured) {
            emit.shared.put_bytes(e, "keel__c", 7);
            put_uint(e, n);
            emit.shared.put_bytes(e, ".", 1);
            put_name(e, i);
        } else {
            emit.shared.put_range(e, i, i + 1);
        }
    }
}

/* The body of a defer into e->buf: the tokens of the statement, through its last
 * one (the `;`, or the `}` of a block), with the gaps between them as written and
 * every name renamed as in the C text (put_body_bytes). The verified indices of the
 * body are the index edits of the body's bytes (emit.indexing.edits_index, as put_expr does
 * for an inline return): `v[i]` is `v[keel_index(i, 3)]`, a literal index keeps its
 * bracket. A line break of the body ends the record and starts the next one, mapped
 * to the next .k line (kw is the defer's keyword, on the first). */
priv void put_body(Emit *e, const KAstNode *fn, const Defer *d, size_t n, size_t kw) {
    const KAst *ast = e->ast;
    size_t ln = line_no(ast, kw);
    size_t a = emit.shared.tok_off(ast, d->body), b = emit.shared.tok_end(ast, d->semi), pos = a;
    Edit ix[MAX_EDITS];
    size_t cnt = 0;
    emit.indexing.edits_index(e, fn, a, b, ix, &cnt);
    emit.shared.sort_edits(ix, 0, cnt);
    for (size_t k = 0; k < cnt && e->ok; k++) {
        put_body_bytes(e, d, n, pos, ix[k].at, &ln);
        if (ix[k].kind == EDIT_TEXT) emit.shared.put_bytes(e, ix[k].text, ix[k].text_len);
        else if (ix[k].kind == EDIT_TOKS) emit.shared.put_range(e, ix[k].tok_a, ix[k].tok_b);
        else { e->ok = false; return; }
        pos = ix[k].at + ix[k].skip;
    }
    put_body_bytes(e, d, n, pos, b, &ln);
}

/* the defer's cleanup, with the indentation of its `defer`: one record per line
 * of the body (put_body) */
priv void put_cleanup(Emit *e, const KAstNode *fn, size_t kw, const Defer *d) {
    size_t ind = indent_before(e->ast, kw);
    open_record(e, kw);
    emit.shared.put_bytes(e, e->ast->source.ptr + emit.shared.tok_off(e->ast, kw) - ind, ind);
    put_body(e, fn, d, capture_ordinal(e->ast, fn, kw), kw);
    close_record(e);
}

/* Moves the text in e->buf into a scratch copy that the edit points to, and
 * empties the line builder. NULL when the scratch is full (e->ok is false). */
priv char *take_buf(Emit *e, size_t *len) {
    char *s = emit.shared.scratch(e, e->n);
    if (!s) { e->n = 0; return NULL; }
    memcpy(s, e->buf, e->n);
    *len = e->n;
    e->n = 0;
    return s;
}

/* the registration of a defer (its line becomes empty, or a struct copy for
 * [now]); with `temp`, the line also declares keel__rv0 (the ladder's temporary) */
priv void edit_registration(Emit *e, const KAstNode *fn, size_t kw, const Defer *d, bool temp,
                              size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t at = emit.shared.tok_off(ast, kw), semi_end = emit.shared.tok_end(ast, d->semi);
    /* the part of the statement on this line is [pa, pb): the whole statement, or
     * one line of it when it spans lines (each line of it is edited on its own) */
    bool here = at >= a && at < b;
    size_t pb = semi_end < b ? semi_end : b;
    if (!d->now && !temp) {
        /* the statement and its indentation leave the line: the line is empty */
        size_t pa = here ? at - indent_before(ast, kw) : a;
        emit.shared.drop_edits(ed, cnt, pa, pb);
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_DROP, .at = pa, .skip = pb - pa });
        return;
    }
    if (!here) {   /* a continuation line of the statement: it leaves the line */
        emit.shared.drop_edits(ed, cnt, a, pb);
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_DROP, .at = a, .skip = pb - a });
        return;
    }
    /* the statement becomes the registration text, and the indentation stays */
    emit.shared.drop_edits(ed, cnt, at, pb);
    e->n = 0;
    if (d->now) {
        /* struct { T1 a; T2 b; } keel__c<N> = { a, b }; */
        emit.shared.put_bytes(e, "struct { ", 9);
        for (size_t c = 0; c < d->ncap; c++) {
            /* the entry as the capture list writes it: `FILE *fp`, `int h` */
            emit.shared.put_range(e, d->cap[c].type_first, d->cap[c].name + 1);
            emit.shared.put_bytes(e, "; ", 2);
        }
        emit.shared.put_bytes(e, "} keel__c", 9);
        put_uint(e, capture_ordinal(ast, fn, kw));
        emit.shared.put_bytes(e, " = { ", 5);
        for (size_t c = 0; c < d->ncap; c++) {
            if (c) emit.shared.put_bytes(e, ", ", 2);
            put_name(e, d->cap[c].name);
        }
        emit.shared.put_bytes(e, " };", 3);
        if (temp) emit.shared.put_bytes(e, " ", 1);
    }
    if (temp) {
        put_rettype(e, fn);
        emit.shared.put_bytes(e, " keel__rv0;", 11);
    }
    size_t len;
    char *text = take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = pb - at,
        .text = text, .text_len = len });
}

/* A `return` of a ladder function (RET_LADDER): `return expr;` becomes
 * `keel__rv0 = expr; goto keel__e<k>;`, the `return` keyword is replaced, and the
 * goto goes after the `;`. A `return` after `)` or `else` (a body without braces)
 * gets braces. k is the ordinal of the last defer registered before it. */
priv void ladder_return(Emit *e, const KAstNode *fn, size_t r, size_t k, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t semi = stmt_semi(ast, fn, r);
    bool braces = word(ast, r - 1, ")") || word(ast, r - 1, "else");
    bool void_fn = semi == r + 1;       /* `return;` (plan_of: only in a void function) */
    size_t at = emit.shared.tok_off(ast, r), end = emit.shared.tok_end(ast, semi);
    if (braces)
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = "{ ", .text_len = 2 });
    e->n = 0;
    if (void_fn) {
        /* `return;` -> `goto keel__e<k>;`: the keyword is replaced, the `;` stays */
        emit.shared.put_bytes(e, "goto keel__e", 12);
        put_uint(e, k);
        size_t len;
        char *text = take_buf(e, &len);
        if (!e->ok || !text) { e->ok = false; return; }
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit.shared.tok(ast, r).len,
            .text = text, .text_len = len });
        if (braces)
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = end, .skip = 0, .text = " }", .text_len = 2 });
        return;
    }
    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit.shared.tok(ast, r).len,
        .text = "keel__rv0 =", .text_len = 11 });
    emit.shared.put_bytes(e, " goto keel__e", 13);
    put_uint(e, k);
    emit.shared.put_bytes(e, ";", 1);
    if (braces) emit.shared.put_bytes(e, " }", 2);
    size_t len;
    char *text = take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = end, .skip = 0, .text = text, .text_len = len });
}

/* The inline ordinal of a `return expr;` with pending defers: the number of such
 * returns before token r (the temporaries keel__rv<n> are numbered per function). */
priv size_t inline_ordinal(const KAst *ast, const KAstNode *fn, size_t r) {
    size_t lo = fn->body_first - 1, n = 0;
    for (size_t i = fn->body_first; i < r; i++) {
        if (!word(ast, i, "return") || in_body(ast, fn, i) || stmt_semi(ast, fn, i) == i + 1) continue;
        if (pending_count(ast, fn, i, lo) > 0) n++;
    }
    return n;
}

/* The source bytes [p, q), both at token boundaries of [from, to): the tokens that
 * lie in them as put_range writes them, and the blanks between (comments left out). */
priv void put_span(Emit *e, size_t from, size_t to, size_t p, size_t q) {
    const KAst *ast = e->ast;
    size_t ta = from, tb = from;
    while (ta < to && emit.shared.tok_off(ast, ta) < p) ta++;
    while (tb < to && emit.shared.tok_off(ast, tb) < q) tb++;
    if (tb == ta) { emit.shared.put_source(e, p, q); return; }
    if (p < emit.shared.tok_off(ast, ta)) emit.shared.put_source(e, p, emit.shared.tok_off(ast, ta));
    emit.shared.put_range(e, ta, tb);
    if (q > emit.shared.tok_end(ast, tb - 1)) emit.shared.put_source(e, emit.shared.tok_end(ast, tb - 1), q);
}

/* The expression of an inline `return`, tokens [from, to), written into e->buf as the
 * source has it, with the indices verified (indexing.k: keel_index around each index
 * that is not a checked decimal, a comma as `][`) and every name renamed. The index
 * edits are computed here and applied at their token boundaries: the statement is
 * rebuilt whole, so the edits of the line that it spans are dropped (inline_exit). */
priv void put_expr(Emit *e, const KAstNode *fn, size_t from, size_t to) {
    const KAst *ast = e->ast;
    Edit ix[MAX_EDITS];
    size_t n = 0;
    size_t a = emit.shared.tok_off(ast, from), b = emit.shared.tok_end(ast, to - 1), pos = a;
    emit.indexing.edits_index(e, fn, a, b, ix, &n);
    emit.shared.sort_edits(ix, 0, n);
    for (size_t k = 0; k < n && e->ok; k++) {
        put_span(e, from, to, pos, ix[k].at);
        if (ix[k].kind == EDIT_TEXT) emit.shared.put_bytes(e, ix[k].text, ix[k].text_len);
        else if (ix[k].kind == EDIT_TOKS) emit.shared.put_range(e, ix[k].tok_a, ix[k].tok_b);
        else { e->ok = false; return; }
        pos = ix[k].at + ix[k].skip;
    }
    put_span(e, from, to, pos, b);
}

/* An exit that is inline (RET_INLINE, backend §5.5.2): the statement is one
 * edit, split between braces, with the cleanup in between:
 *   return;        ->  { <cleanup> return; }
 *   return expr;   ->  { T keel__rv<n> = expr; <cleanup> return keel__rv<n>; }
 *   break;         ->  { <cleanup> break; }      (and continue, the same)
 * The statement is one line (plan_of); its expression is put_expr's. target is the `{` the
 * exit leaves to: the function's for a return, the loop's (or switch's) for a
 * jump. The defers it runs are the pending ones (pending_at), last first. */
priv void inline_exit(Emit *e, const KAstNode *fn, size_t r, size_t target, size_t ladder_k,
                        size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t semi = stmt_semi(ast, fn, r);
    size_t at = emit.shared.tok_off(ast, r), end = emit.shared.tok_end(ast, semi);
    bool value = word(ast, r, "return") && semi != r + 1;   /* `return expr;` */
    bool to_ladder = ladder_k != NO_TOKEN;                  /* the tail is the jump to the ladder */
    size_t n = value && !to_ladder ? inline_ordinal(ast, fn, r) : 0;
    size_t lb;
    size_t blanks = line_blanks(ast, r, &lb);
    e->n = 0;
    if (value) {
        emit.shared.put_bytes(e, "H|{ ", 4);
        if (to_ladder) {
            /* the ladder's temporary is already declared, on the line of the
             * first defer of the function (backend §5.5, rule 5) */
            emit.shared.put_bytes(e, "keel__rv0", 9);
        } else {
            put_rettype(e, fn);
            emit.shared.put_bytes(e, " keel__rv", 9);
            put_uint(e, n);
        }
        emit.shared.put_bytes(e, " = ", 3);
        put_expr(e, fn, r + 1, semi);
        emit.shared.put_bytes(e, ";\n", 2);
    } else {
        emit.shared.put_bytes(e, "H|{\n", 4);
    }
    for (size_t j = r; j-- > fn->body_first; ) {       /* the pending defers, last first */
        if (!word(ast, j, "defer") || !pending_at(ast, fn, j, r, target)) continue;
        if (to_ladder && emit.defer_scope.at_fn_scope(ast, fn, j)) continue;   /* the ladder carries that one */
        Defer d;
        if (!analyze(e, ast, j, &d)) { e->ok = false; return; }
        put_cleanup(e, fn, j, &d);
    }
    emit.shared.put_bytes(e, "T|", 2);
    emit.shared.put_bytes(e, ast->source.ptr + lb, blanks);
    if (to_ladder) {
        emit.shared.put_bytes(e, "goto keel__e", 12);
        put_uint(e, ladder_k);
        emit.shared.put_bytes(e, "; }", 3);
    } else if (value) {
        emit.shared.put_bytes(e, "return keel__rv", 15);
        put_uint(e, n);
        emit.shared.put_bytes(e, "; }", 3);
    }
    size_t len;
    char *text = take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    if (!value && !to_ladder) {
        /* the statement stays in the second half; the brace closes after its `;` */
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = at, .skip = 0, .text = text, .text_len = len });
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = end, .skip = 0, .text = " }", .text_len = 2 });
    } else {
        emit.shared.drop_edits(ed, cnt, at, end);     /* the expression is copied again, with its renames */
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = at, .skip = end - at,
            .text = text, .text_len = len });
    }
}

/* The ladder of labels at the closing `}` of a RET_LADDER function (backend
 * §5.5.2): one line per defer, last registered first, `keel__e<k>: <body>`,
 * mapped to the defer's line; then the return of the value, with the
 * indentation of the first defer. The `}` follows it on the same line. */
priv void close_ladder(Emit *e, const KAstNode *fn, size_t c, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t first = NO_TOKEN;
    e->n = 0;
    for (size_t j = c; j-- > fn->body_first; ) {
        if (!word(ast, j, "defer") || !emit.defer_scope.at_fn_scope(ast, fn, j)) continue;   /* rule 6 */
        Defer d;
        if (!analyze(e, ast, j, &d)) { e->ok = false; return; }
        open_record(e, j);
        emit.shared.put_bytes(e, "keel__e", 7);
        put_uint(e, defers_before(ast, fn, j));
        emit.shared.put_bytes(e, ": ", 2);
        put_body(e, fn, &d, capture_ordinal(ast, fn, j), j);
        close_record(e);
        first = j;
    }
    if (first == NO_TOKEN) { e->ok = false; return; }
    emit.shared.put_bytes(e, "T|", 2);
    if (is_void(ast, fn)) {                 /* no value to return: the `}` keeps its own indentation */
        size_t lb;
        size_t blanks = line_blanks(ast, c, &lb);
        emit.shared.put_bytes(e, ast->source.ptr + lb, blanks);
    } else {
        size_t ind = indent_before(ast, first);
        emit.shared.put_bytes(e, ast->source.ptr + emit.shared.tok_off(ast, first) - ind, ind);
        emit.shared.put_bytes(e, "return keel__rv0; ", 18);
    }
    size_t len;
    char *text = take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = emit.shared.tok_off(ast, c), .skip = 0,
        .text = text, .text_len = len });
}

/* The natural end of a block (D1, backend §5.5 rule 4): at its `}`, one line per
 * defer of the block that is still pending, last registered first, then the
 * `}` after the blanks it started with. */
priv void close_block(Emit *e, const KAstNode *fn, size_t c, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t open = emit.defer_scope.block_open(ast, c, fn->body_first - 1);
    if (open == NO_TOKEN) { e->ok = false; return; }
    e->n = 0;
    bool any = false;
    for (size_t j = c; j-- > open + 1; ) {
        if (!word(ast, j, "defer")) continue;
        Defer d;
        if (!analyze(e, ast, j, &d)) { e->ok = false; return; }
        if (emit.defer_scope.block_open(ast, j, fn->body_first - 1) != open) continue;
        put_cleanup(e, fn, j, &d);
        any = true;
    }
    if (!any) return;
    size_t lb;
    size_t blanks = line_blanks(ast, c, &lb);
    emit.shared.put_bytes(e, "T|", 2);
    emit.shared.put_bytes(e, ast->source.ptr + lb, blanks);
    size_t len;
    char *text = take_buf(e, &len);
    if (!e->ok || !text) { e->ok = false; return; }
    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = emit.shared.tok_off(ast, c), .skip = 0,
        .text = text, .text_len = len });
}

/* The kind of a flow exit at token: an exit lowered by the edits of the body, or one of the
 * four words. Moved from defer_scope.k (L7): its only caller is this module. */
KEmExit lowered_exit(const KAst *ast, const KAstNode *fn,
                          const Edit *ed, size_t count, size_t token) {
    size_t at = emit.shared.tok_off(ast, token);
    for (size_t i = 0; i < count; i++) {
        if (ed[i].flow_exit && ed[i].at == at)
            return (KEmExit){ K_EM_EXIT_GOTO,
                { .kind = K_EM_JUMP_BLOCK, .target = ed[i].flow_target } };
    }
    KEmExitKind kind = K_EM_EXIT_NONE;
    if (word(ast, token, "return")) kind = K_EM_EXIT_RETURN;
    else if (word(ast, token, "break")) kind = K_EM_EXIT_BREAK;
    else if (word(ast, token, "continue")) kind = K_EM_EXIT_CONTINUE;
    else if (word(ast, token, "goto")) kind = K_EM_EXIT_GOTO;
    if (kind == K_EM_EXIT_NONE) return (KEmExit){0};
    return (KEmExit){ kind, emit.matches.jump_target(ast, fn, token) };
}

void edits_defer(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (fn->body_first == NO_TOKEN || fn->body_end == NO_TOKEN) return;
    DeferPlan p = plan_of(ast, fn);
    if (!p.ok) { e->ok = false; return; }

    /* the registrations that start on this line */
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        size_t kw = is->anchor;
        if (is->kind != K_ISLAND_DEFER || kw < fn->body_first || kw >= fn->body_end) continue;
        size_t at = emit.shared.tok_off(ast, kw);
        if (at >= b) continue;
        Defer d;
        if (!analyze(e, ast, kw, &d)) { e->ok = false; return; }
        if (emit.shared.tok_end(ast, d.semi) <= a) continue;   /* the statement ends before this line */
        /* the first defer declares the ladder's temporary on its line (backend §5.5, rule 5) */
        bool temp = p.mode == RET_LADDER && !is_void(ast, fn) && defers_before(ast, fn, kw) == 0;
        edit_registration(e, fn, kw, &d, temp, a, b, ed, cnt);
    }

    /* The exits that run cleanups: C jumps in the source and jumps produced by
     * the lowering edits above. The function's own
     * scope may have a ladder; an inner block is always inline (§5.5.2, r6), so
     * a `return` of a ladder function with an inner defer pending runs that one
     * inline and then jumps to the ladder. */
    for (size_t r = fn->body_first; p.any && r < fn->body_end && e->ok; r++) {
        size_t at = emit.shared.tok_off(ast, r);
        if (at < a || at >= b) continue;
        KEmExit exit = lowered_exit(ast, fn, ed, *cnt, r);
        if (exit.kind == K_EM_EXIT_NONE) continue;
        if (in_body(ast, fn, r)) continue;
        bool ret = exit.kind == K_EM_EXIT_RETURN;
        KEmJump jump = exit.jump;
        size_t target = jump.target;
        if (jump.kind == K_EM_JUMP_INVALID || jump.kind == K_EM_JUMP_LOCAL) continue;
        if (pending_count(ast, fn, r, target) == 0) continue;   /* nothing pending: the exit stays */
        if (ret && p.mode == RET_LADDER) {
            size_t j = ladder_label(ast, fn, r);
            if (j == NO_TOKEN) { e->ok = false; return; }
            size_t k = defers_before(ast, fn, j);
            if (inner_pending(ast, fn, r) == 0) ladder_return(e, fn, r, k, a, b, ed, cnt);
            else inline_exit(e, fn, r, target, k, a, b, ed, cnt);
            continue;
        }
        inline_exit(e, fn, r, target, NO_TOKEN, a, b, ed, cnt);
    }

    /* the closing braces: the ladder at the function's `}`, the natural end of a block at its `}` */
    for (size_t c = fn->body_first; c <= fn->body_end && c < ast->tokens.len && e->ok; c++) {
        if (!word(ast, c, "}") || in_body(ast, fn, c)) continue;   /* a `}` of a defer body is not a block's end */
        size_t at = emit.shared.tok_off(ast, c);
        if (at < a || at >= b) continue;
        if (c == fn->body_end && p.mode == RET_INLINE && p.ends_ret) continue;   /* the exit is the return */
        if (c == fn->body_end && p.mode == RET_LADDER) close_ladder(e, fn, c, a, b, ed, cnt);
        else close_block(e, fn, c, a, b, ed, cnt);
    }
}

bool handles_defer(Emit *e, const KIsland *is) {
    const KAst *ast = e->ast;
    if (is->kind != K_ISLAND_DEFER) return false;
    const KAstNode *fn = emit.defer_scope.fn_of(ast, is->anchor);
    if (!fn) return false;
    Defer d;
    if (!analyze(e, ast, is->anchor, &d)) return false;
    size_t open = emit.defer_scope.block_open(ast, is->anchor, fn->body_first - 1);
    if (open == NO_TOKEN) return false;
    size_t close = emit.defer_scope.block_close(ast, open);
    if (close == NO_TOKEN || close > fn->body_end) return false;
    /* the cleanup goes before the `}`, on its line: the `}` must start the line */
    if (!first_on_line(ast, close)) return false;
    return plan_of(ast, fn).ok;
}
