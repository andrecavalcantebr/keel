/*
   FILE: subscript.k
   DESC: The index sugar over a container
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/subscript.k — the index sugar over a container (emit_internal.h;
 * codegen design E5: one file per construction; backend §5.3, rules 1 and 7).
 * `x[i]` over a modifier instance is `*ptr(x, i)`, and `x[a..b]` with its open
 * forms is `as_slice(x, a, b)`, the open ends reading `length(x)`. The island's
 * detail gives the C symbols: `<name> → <ptr>` (an index), or
 * `<name> <a..b> → <as_slice> [<length>]` (a range-index), and a trailing `&1`
 * when the container goes by address. The indices and the bounds stay as
 * written; the edits wrap the container's name and replace the brackets.
 * Over an `array` (the detail's `dim:1`, backend §5.3 r7 and §5.18), the range
 * takes the array's dimension 0 after the container: `v[1..4]` is
 * `keel_array_i32_as_slice2(v, 6, 1, 4)`, the 6 read from the declaration (a
 * decimal, or keel__n for a parameter with a binder), and `v[..3]` passes 0 as
 * the start. An open end reads the array's length, which takes the same
 * dimension after the name: `v[2..]` is `keel_array_i32_as_slice2(v, 6, 2,
 * keel_array_i32_length(v, 6))`, and `v[..]` passes 0 and that length.
 * An array field is the same range over the container's name: `b->v[1..4]` is
 * `keel_array_i32_as_slice2(b->v, 5, 1, 4)`, the 5 the field's dimension 0.
 * A field that holds a modifier instance is its container as well, by any path of `.` and `->`:
 * `x->in.v[0]` is `*keel_slice_i32_ptr1(x->in.v, 0)`. So is an element or the result of a call:
 * `bb[0][1]` nests the two calls, and the outer one opens first.
 * Refused (handles_subscript answers false): a comma between the bounds of a range, a name preceded by
 * `&` (rule 2 collapses `&*`, not lowered yet), a bracket group over two lines,
 * an island outside a function body, and an array range whose dimension is not
 * known. */
module emit.subscript;
import_c <string.h>;
import emit.indexing;
import emit.shared;
import_c "engine/emit/emit_types.h";

#define NO_TOKEN ((size_t)-1)
#define NO_WORDS ((size_t)-1)
#define MAX_WORDS 3             /* the detail's words after the arrow: symbol, length, &1 */
#define EMIT_ARROW "\xE2\x86\x92"    /* the UTF-8 of the arrow the parser prints */

/* one word of a detail: the bytes [p, p + n) of island_text */
typedef struct { const char *p; size_t n; } Word;

/* the bracket group after a container's name, and what its island says */
typedef struct {
    size_t open, close;         /* the `[` (the name's next token, or the field's after `b->v`) and its `]` */
    size_t dots;                /* range-index: its `..`; NO_TOKEN for an index */
    bool low, high;             /* range-index: a bound before the `..`, and after it */
    size_t indices;             /* an index: how many are written (more than one: the full-rank accessor, §5.3.1) */
    bool addr;                  /* the detail's `&1`: the container goes by address */
    bool dim;                   /* the detail's `dim:1`: an array, its dimension 0 goes after it */
    KArrayRef ref;              /* dim: the declaration of the array */
    long dimv;                  /* dim: dimension 0 as a decimal (not for a binder) */
    Word verb, length;          /* the symbol, and the `length` of an open end */
} Sugar;

priv bool word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit.shared.text_is(emit.shared.tok(ast, i), s);
}

priv bool opens(const KAst *ast, size_t i) {
    return word(ast, i, "(") || word(ast, i, "[") || word(ast, i, "{");
}

priv bool closes(const KAst *ast, size_t i) {
    return word(ast, i, ")") || word(ast, i, "]") || word(ast, i, "}");
}

/* whether a postfix operator follows token `close`: it would bind to the call and not to the element,
 * so the `*` of the element takes parentheses (`v[i].a` is `(*ptr(v, i)).a`, spec §4.5) */
priv bool postfix_after(const KAst *ast, size_t close) {
    static const char *const ops[] = { ".", "->", "[", "(", "++", "--" };
    for (size_t k = 0; k < sizeof ops / sizeof ops[0]; k++)
        if (word(ast, close + 1, ops[k])) return true;
    return false;
}

/* the token that closes the bracket at `open`, before `lim`, or NO_TOKEN */
priv size_t closing_of(const KAst *ast, size_t open, size_t lim) {
    size_t depth = 0;
    for (size_t i = open; i < lim && i < ast->tokens.len; i++) {
        if (opens(ast, i)) depth++;
        else if (closes(ast, i) && --depth == 0) return i;
    }
    return NO_TOKEN;
}

/* the function node whose tokens hold token `tok`, or NULL */
priv const KAstNode *enclosing_fn(const KAst *ast, size_t tok) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->first <= tok && tok < n->end) return n;
    }
    return NULL;
}

priv bool one_line(const KAst *ast, size_t from, size_t to) {
    for (size_t p = from; p < to; p++)
        if (ast->source.ptr[p] == '\n') return false;
    return true;
}

/* The words after the arrow of the island's detail, into w. Returns their
 * number, or NO_WORDS when there is no arrow or more than MAX_WORDS words. */
priv size_t detail_words(const KAst *ast, const KIsland *is, Word *w) {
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
        w[n++] = (Word){ d + s, p - s };
    }
    return n;
}

priv bool is_addr(Word w) {
    return w.n == 2 && w.p[0] == '&' && w.p[1] == '1';
}

priv bool is_dim(Word w) {
    return w.n == 5 && memcmp(w.p, "dim:1", 5) == 0;
}

/* the open end of an array's detail: `core`, the length of the core (parser/islands.k) */
priv bool is_core(Word w) {
    return w.n == 4 && memcmp(w.p, "core", 4) == 0;
}

/* the length of the prefix of an as_slice symbol, the `_as_slice` excluded:
 * `keel_array_i32_as_slice2` gives 14, for `keel_array_i32`, whose length is
 * `keel_array_i32_length`; NO_WORDS when the symbol has no `_as_slice` */
priv size_t length_prefix(Word verb) {
    for (size_t k = 0; k + 9 <= verb.n; k++)
        if (memcmp(verb.p + k, "_as_slice", 9) == 0) return k;
    return NO_WORDS;
}

/* The `[` of the island: the one that follows the container, which the detail writes first, as the source
 * does (`bb[0]` of `bb[0][1]`). A path goes by fields, indices and calls. NO_TOKEN when none matches. */
priv size_t open_of(const KAst *ast, const KIsland *is) {
    const char *d = k_text_at(&ast->island_text, is->text), *src = ast->source.ptr;
    size_t t = is->anchor, from = emit.shared.tok_off(ast, t);
    for (size_t i = t + 1; i < ast->tokens.len; ) {
        if ((word(ast, i, "->") || word(ast, i, ".")) && i + 1 < ast->tokens.len && token_is_ident(emit.shared.tok(ast, i + 1))) { i += 2; continue; }
        bool square = word(ast, i, "[");
        if (!square && !word(ast, i, "(")) return NO_TOKEN;
        size_t close = closing_of(ast, i, ast->tokens.len), len = emit.shared.tok_end(ast, i - 1) - from;
        if (close == NO_TOKEN) return NO_TOKEN;
        if (square && len + 1 < is->text_len && memcmp(d, src + from, len) == 0 && d[len] == ' ') {
            /* an index: the arrow comes next; a range-index: what its brackets hold, and then the arrow */
            size_t in = emit.shared.tok_end(ast, i), n = emit.shared.tok_off(ast, close) - in, p = len + 1;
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

/* Reads the island at `is` as one of the two forms this file lowers: an index
 * over a plain name (`x[i]`) or a range-index (`x[a..b]`, `x[a..]`, `x[..b]`,
 * `x[..]`). False for any other island, and for a form this file refuses. */
priv bool read_sugar(const KAst *ast, const KIsland *is, Sugar *s) {
    bool range = is->kind == K_ISLAND_RANGE_INDEX;
    size_t t = is->anchor;
    if (!range && is->kind != K_ISLAND_INDEX) return false;
    /* the bracket follows the name, or a field reached from it (`b->v[1..4]`, `x->in.v[0]`) */
    size_t lb = open_of(ast, is);
    if (lb == NO_TOKEN || (t > 0 && word(ast, t - 1, "&"))) return false;
    const KAstNode *fn = enclosing_fn(ast, t);
    if (!fn) return false;
    size_t close = closing_of(ast, lb, fn->end);
    if (close == NO_TOKEN || !one_line(ast, emit.shared.tok_off(ast, t), emit.shared.tok_end(ast, close))) return false;

    /* the `..` of a range-index, and no `..` in an index; the commas of an index
     * count its indices (the full-rank accessor, §5.3.1), and a range-index has none */
    size_t dots = NO_TOKEN, depth = 0, commas = 0;
    for (size_t i = lb + 1; i < close; i++) {
        if (opens(ast, i)) depth++;
        else if (closes(ast, i)) depth--;
        else if (depth == 0 && word(ast, i, ",")) commas++;
        else if (depth == 0 && word(ast, i, "..") && dots == NO_TOKEN) dots = i;
    }
    if (range != (dots != NO_TOKEN) || (range && commas)) return false;
    s->indices = commas + 1;

    Word w[MAX_WORDS];
    size_t nw = detail_words(ast, is, w);
    if (nw == NO_WORDS || nw == 0) return false;
    s->dim = nw > 1 && is_dim(w[nw - 1]);
    if (s->dim) nw--;
    s->addr = nw > 1 && is_addr(w[nw - 1]);
    if (s->addr) nw--;
    /* the dimension of an array is read from the field of a name, not from a longer path */
    if (s->dim && lb > t + 3) return false;
    s->verb = w[0];
    s->open = lb;
    s->close = close;
    s->dots = dots;
    s->low = range && dots > lb + 1;
    s->high = range && close > dots + 1;
    /* an index: the symbol; a range-index: the symbol, and `length` when the end is open */
    size_t want = !range || s->high ? 1 : 2;
    if (nw != want) return false;
    if (range && !s->high) s->length = w[1];
    if (s->dim) {
        /* an array's range: dimension 0 from the declaration, and its open ends read
         * the array's length, which takes the dimension too (backend §5.18) */
        if (!range) return false;
        if (!emit.indexing.array_of(ast, fn, t, &s->ref) || s->ref.ndims == 0) return false;
        if (!s->ref.binder && !emit.indexing.array_dim(ast, fn, &s->ref, 0, &s->dimv)) return false;
        /* an open end of an array is the `core` of the detail, and its length is keel.array's */
        if (!s->high && (!is_core(s->length) || length_prefix(s->verb) == NO_WORDS)) return false;
    }
    return true;
}

/* The dimension 0 of the array of a range, as the argument text: its decimal, or
 * keel__ and the binder's name (backend §5.18). NULL (and e->ok false) when the
 * scratch is full. */
priv const char *dim_arg(Emit *e, const KAst *ast, const Sugar *s, size_t *len) {
    char *p;
    if (s->ref.binder) {
        KToken nm = emit.shared.tok(ast, s->ref.dim_end[0] - 1);
        p = emit.shared.scratch(e, 6 + nm.len);
        if (!p) return NULL;
        memcpy(p, "keel__", 6);
        memcpy(p + 6, nm.ptr, nm.len);
        *len = 6 + nm.len;
        return p;
    }
    /* the decimal, written from the last digit (dimv is a token's value: never negative) */
    p = emit.shared.scratch(e, 24);
    if (!p) return NULL;
    char tmp[24];
    size_t n = 0;
    long v = s->dimv;
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v > 0 && n < sizeof tmp);
    for (size_t i = 0; i < n; i++) p[i] = tmp[n - 1 - i];
    *len = n;
    return p;
}

bool handles_subscript(const KAst *ast, const KIsland *is) {
    Sugar s;
    return read_sugar(ast, is, &s);
}

/* appends x when its position is in the line [a, b) */
priv void push_in(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, Edit x) {
    if (x.at >= a && x.at < b) emit.shared.push_edit(e, ed, cnt, x);
}

priv void put_text(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, size_t at, size_t skip,
                     const char *text, size_t len) {
    push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = skip, .text = text, .text_len = len });
}

/* the island to lower after `k` of the islands [0, n): the ones of one path (`bb[0][1]`) have the same
 * anchor and open at the same place, and the last bracket, which holds the others, opens first */
priv size_t outer_first(const KAst *ast, size_t k) {
    size_t at = keel_buffer_KIsland_ptr(&ast->islands, k)->anchor, first = k, last = k;
    while (first > 0 && keel_buffer_KIsland_ptr(&ast->islands, first - 1)->anchor == at) first--;
    while (last + 1 < ast->islands.len && keel_buffer_KIsland_ptr(&ast->islands, last + 1)->anchor == at) last++;
    return last - (k - first);
}

void edits_subscript(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t step = 0; step < ast->islands.len; step++) {
        size_t k = outer_first(ast, step);
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor < fn->first || is->anchor >= fn->end) continue;
        Sugar s;
        if (!read_sugar(ast, is, &s)) continue;

        size_t t = is->anchor;
        size_t name = emit.shared.tok_off(ast, t);
        size_t open = emit.shared.tok_off(ast, s.open), close = emit.shared.tok_off(ast, s.close);

        bool wrap = is->kind == K_ISLAND_INDEX && postfix_after(ast, s.close);
        if (is->kind == K_ISLAND_INDEX && s.indices > 1) {
            /* x[i, j] is *ptr_N(x, (size_t[N]){i, j}): the `[` opens the literal, the `]` closes it and the call;
               the indices stay as written, the commas between them too (backend §5.3.1) */
            char *lit = emit.shared.scratch(e, 20);
            if (!lit) { e->ok = false; return; }
            size_t ll = 0;
            memcpy(lit, ", (size_t[", 10); ll = 10;
            char tmp[8]; size_t n = 0, v = s.indices;
            do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v > 0 && n < sizeof tmp);
            for (size_t q = 0; q < n; q++) lit[ll++] = tmp[n - 1 - q];
            memcpy(lit + ll, "]){", 3); ll += 3;
            put_text(e, ed, cnt, a, b, name, 0, wrap ? "(*" : "*", wrap ? 2 : 1);
            put_text(e, ed, cnt, a, b, name, 0, s.verb.p, s.verb.n);
            put_text(e, ed, cnt, a, b, name, 0, "(", 1);
            if (s.addr) put_text(e, ed, cnt, a, b, name, 0, "&", 1);
            put_text(e, ed, cnt, a, b, open, 1, lit, ll);
            put_text(e, ed, cnt, a, b, close, 1, wrap ? "}))" : "})", wrap ? 3 : 2);
            continue;
        }
        if (is->kind == K_ISLAND_INDEX) {
            /* x[i] is *ptr(x, i): the call opens at the name, the `[` is the comma, the `]` the paren */
            put_text(e, ed, cnt, a, b, name, 0, wrap ? "(*" : "*", wrap ? 2 : 1);
            put_text(e, ed, cnt, a, b, name, 0, s.verb.p, s.verb.n);
            put_text(e, ed, cnt, a, b, name, 0, "(", 1);
            if (s.addr) put_text(e, ed, cnt, a, b, name, 0, "&", 1);
            put_text(e, ed, cnt, a, b, open, 1, ", ", 2);
            put_text(e, ed, cnt, a, b, close, 1, wrap ? "))" : ")", wrap ? 2 : 1);
            continue;
        }

        /* x[a..b] is as_slice(x, a, b); an open start is 0, an open end is length(x) */
        put_text(e, ed, cnt, a, b, name, 0, s.verb.p, s.verb.n);
        put_text(e, ed, cnt, a, b, name, 0, "(", 1);
        if (s.addr) put_text(e, ed, cnt, a, b, name, 0, "&", 1);
        if (s.dim) {
            /* an array: `, <dim0>, a` after the container (backend §5.18) */
            size_t dl = 0;
            const char *dp = dim_arg(e, ast, &s, &dl);
            size_t tl = s.low ? 2 : 3;
            char *ot = dp ? emit.shared.scratch(e, 2 + dl + tl) : NULL;
            if (!ot) { e->ok = false; return; }
            ot[0] = ','; ot[1] = ' ';
            memcpy(ot + 2, dp, dl);
            memcpy(ot + 2 + dl, s.low ? ", " : ", 0", tl);
            put_text(e, ed, cnt, a, b, open, 1, ot, 2 + dl + tl);
        } else if (s.low) put_text(e, ed, cnt, a, b, open, 1, ", ", 2);
        else put_text(e, ed, cnt, a, b, open, 1, ", 0", 3);
        size_t dots = emit.shared.tok_off(ast, s.dots), dots_end = emit.shared.tok_end(ast, s.dots);
        /* the dots may carry the marker of the bound (`..<`, `..=`): the token is what is replaced; `..=` with an
           upper bound closes the bound with `keel_inclusive(...)` (spec §4.5), and with an open end is `..` */
        bool inclusive = s.high && token_is_inclusive_dots(emit.shared.tok(ast, s.dots));
        put_text(e, ed, cnt, a, b, dots, dots_end - dots, ", ", 2);
        if (inclusive) put_text(e, ed, cnt, a, b, dots_end, 0, "keel_inclusive(", 15);
        if (!s.high) {
            /* the open end: `length(x)`, with the container's name copied as written */
            if (s.dim) {
                /* keel.array's length: the prefix of the as_slice, and `_length` */
                size_t pre = length_prefix(s.verb);
                char *L = emit.shared.scratch(e, pre + 7);
                if (!L) { e->ok = false; return; }
                memcpy(L, s.verb.p, pre);
                memcpy(L + pre, "_length", 7);
                put_text(e, ed, cnt, a, b, dots_end, 0, L, pre + 7);
            } else put_text(e, ed, cnt, a, b, dots_end, 0, s.length.p, s.length.n);
            put_text(e, ed, cnt, a, b, dots_end, 0, "(", 1);
            if (s.addr) put_text(e, ed, cnt, a, b, dots_end, 0, "&", 1);
            push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TOKS, .at = dots_end, .skip = 0, .tok_a = t, .tok_b = s.open });
            if (s.dim) {
                /* the array's length takes its dimension 0 after the name, as the range does */
                size_t dl = 0;
                const char *dp = dim_arg(e, ast, &s, &dl);
                char *ot = dp ? emit.shared.scratch(e, 2 + dl) : NULL;
                if (!ot) { e->ok = false; return; }
                ot[0] = ','; ot[1] = ' ';
                memcpy(ot + 2, dp, dl);
                put_text(e, ed, cnt, a, b, dots_end, 0, ot, 2 + dl);
            }
            put_text(e, ed, cnt, a, b, close, 1, "))", 2);
        } else {
            put_text(e, ed, cnt, a, b, close, 1, inclusive ? "))" : ")", inclusive ? 2 : 1);
        }
    }
}
