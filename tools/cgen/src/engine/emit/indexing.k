/*
   FILE: indexing.k
   DESC: The verified index of a function body
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/indexing.k — the verified index of a function body (emit_internal.h;
 * codegen design E5: one file per construction; backend §5.3, rules 4 and 6).
 * An index over an `array` (`v[i]`, `m[i,j]`, `m[1][j]`) passes each index
 * through keel_index(i, d) against the declared dimension d of its position,
 * except when the index and the dimension are both decimal numbers that the
 * translator has already checked: then the bracket stays simple (rule 6). A
 * dimension is decimal when it is a literal, or the name of a constexpr whose
 * initializer is a decimal literal (block scope or module level, found here
 * from the tokens). A comma between two indices of one bracket becomes `][`.
 * Over a parameter with a binder (`array T v[size_t n]`), dimension 0 is the
 * extent that arrived, keel__n (backend §5.18, rule 4).
 * Refused (handles_index answers false): a use with no declaration of its
 * array in the function, more indices than dimensions, or a declaration that
 * arrays.k does not lower. */
module emit.indexing;
import_c <string.h>;
import emit.shared;
import_c "engine/emit/emit_types.h";

#define NO_TOKEN ((size_t)-1)
#define MAX_RANK 8          /* the indices of one use, and the dimensions of one array */
#define DIGITS_MAX 9        /* the length of a decimal, as the parser's own check (isl_digits) */

/* [first, end): a run of tokens */
typedef struct { size_t first, end; } Span;

/* a use `v[..][..]`: the spans of its indices, and the commas between the
 * indices of one bracket (token indices) */
typedef struct {
    Span idx[MAX_RANK];
    size_t count;
    size_t comma[MAX_RANK];
    size_t ncomma;
} Use;

/* the declaration of the array a use names: `array T name[d0, d1]` */
typedef struct {
    size_t arr;             /* the word `array`: the island's anchor */
    size_t lbr, rbr;        /* the dimension brackets: `[` and its `]` */
    Span dim[MAX_RANK];     /* the dimensions, in order */
    size_t ndims;
    bool simple;            /* dimensions fit, a binder only in dimension 0 */
    bool binder;            /* dimension 0 is `T n` of a parameter: it is keel__n (backend §5.18) */
} Decl;

priv bool word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit.shared.text_is(emit.shared.tok(ast, i), s);
}

/* an identifier or a keyword-like word (not a number, not punctuation) */
priv bool is_word(const KAst *ast, size_t i) {
    if (i >= ast->tokens.len) return false;
    KToken t = emit.shared.tok(ast, i);
    char c = t.len ? t.ptr[0] : 0;
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

priv bool same_text(KToken a, KToken b) {
    return a.len == b.len && memcmp(a.ptr, b.ptr, a.len) == 0;
}

priv bool opens(const KAst *ast, size_t i) {
    return word(ast, i, "(") || word(ast, i, "[") || word(ast, i, "{");
}

priv bool closes(const KAst *ast, size_t i) {
    return word(ast, i, ")") || word(ast, i, "]") || word(ast, i, "}");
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

/* the number of blanks (spaces and tabs) that follow token i, up to the next token */
priv size_t blanks_after(const KAst *ast, size_t i) {
    size_t p = emit.shared.tok_end(ast, i), lim = emit.shared.tok_off(ast, i + 1);
    const char *s = ast->source.ptr;
    while (p < lim && (s[p] == ' ' || s[p] == '\t')) p++;
    return p - emit.shared.tok_end(ast, i);
}

/* the value of token i when it is a decimal literal (digits only) */
priv bool decimal_token(const KAst *ast, size_t i, long *v) {
    if (i >= ast->tokens.len) return false;
    KToken t = emit.shared.tok(ast, i);
    if (t.len == 0 || t.len > DIGITS_MAX) return false;
    long n = 0;
    for (size_t k = 0; k < t.len; k++) {
        if (t.ptr[k] < '0' || t.ptr[k] > '9') return false;
        n = n * 10 + (t.ptr[k] - '0');
    }
    *v = n;
    return true;
}

priv bool single_decimal(const KAst *ast, Span s, long *v) {
    return s.end == s.first + 1 && decimal_token(ast, s.first, v);
}

/* Splits [first, end) at its outer commas into `out` (at most MAX_RANK spans);
 * the commas go to `commas` when it is not NULL. False when a part is empty,
 * there are too many, or the brackets do not balance. */
priv bool split_outer(const KAst *ast, size_t first, size_t end, Span *out, size_t *n,
                        size_t *commas, size_t *ncommas) {
    size_t st = first, depth = 0;
    *n = 0;
    if (ncommas) *ncommas = 0;
    for (size_t i = first; i <= end; i++) {
        if (i < end) {
            if (opens(ast, i)) { depth++; continue; }
            if (closes(ast, i)) {
                if (depth == 0) return false;
                depth--;
                continue;
            }
            if (depth != 0 || !word(ast, i, ",")) continue;
            if (commas) {
                if (*ncommas >= MAX_RANK) return false;
                commas[(*ncommas)++] = i;
            }
        }
        if (*n >= MAX_RANK || i == st) return false;
        out[(*n)++] = (Span){ st, i };
        st = i + 1;
    }
    return depth == 0;
}

/* Reads the declarator of the declaration whose word `array` is token `arr` and
 * whose dimension brackets open at token lbr. False when the tokens do not read
 * as `array T name[...]` at all; d->simple says whether arrays.k lowers it (no
 * binder in the dimensions). */
priv bool read_decl_at(const KAst *ast, const KAstNode *fn, size_t arr, size_t lbr, Decl *d) {
    if (!word(ast, arr, "array") || lbr < arr + 3 || !word(ast, lbr, "[") || !is_word(ast, lbr - 1))
        return false;                                               /* a type, then the name */
    size_t rbr = closing_of(ast, lbr, fn->end);
    if (rbr == NO_TOKEN) return false;
    d->arr = arr;
    d->lbr = lbr;
    d->rbr = rbr;
    d->simple = rbr != lbr + 1;
    d->binder = false;
    size_t n = 0;
    /* WORKAROUND: achado L5 (campo-vetor C passado como argumento sai como &d->dim; repro em relatorio) */
    if (d->simple && !split_outer(ast, lbr + 1, rbr, &d->dim[0], &n, NULL, NULL)) d->simple = false;
    /* a binder (§5.18): two words, in dimension 0 of a parameter, and nowhere else */
    for (size_t k = 0; k < n && d->simple; k++)
        for (size_t i = d->dim[k].first; i + 1 < d->dim[k].end; i++)
            if (is_word(ast, i) && is_word(ast, i + 1)) {
                if (k == 0 && arr < fn->body_first && i + 2 == d->dim[k].end) d->binder = true;
                else d->simple = false;
            }
    d->ndims = n;
    return true;
}

/* Reads the first declarator of the declaration whose word `array` is token `arr`. */
priv bool read_decl(const KAst *ast, const KAstNode *fn, size_t arr, Decl *d) {
    if (!word(ast, arr, "array")) return false;
    size_t lbr = arr + 1;
    for (;; lbr++) {
        if (lbr >= fn->end) return false;
        if (word(ast, lbr, "[")) break;
        if (word(ast, lbr, ";") || word(ast, lbr, ",") || word(ast, lbr, ")") ||
            word(ast, lbr, "{") || word(ast, lbr, "}")) return false;
    }
    return read_decl_at(ast, fn, arr, lbr, d);
}

/* The token after the declarator that ends at token rbr: its initializer (`= INIT`,
 * with the braces of a list) is skipped, up to the `,` or `;` at depth 0 (or fn->end). */
priv size_t after_declarator(const KAst *ast, const KAstNode *fn, size_t rbr) {
    if (!word(ast, rbr + 1, "=")) return rbr + 1;
    size_t depth = 0;
    for (size_t i = rbr + 2; i < fn->end; i++) {
        if (opens(ast, i)) depth++;
        else if (closes(ast, i)) depth--;
        else if (depth == 0 && (word(ast, i, ",") || word(ast, i, ";"))) return i;
    }
    return fn->end;
}

/* The declarator of the declaration at `arr` that is named by token `name`. The
 * declarators are read in order (`array i32 a[3], b[4];`), in a local of a function
 * body and in a module variable; a parameter's `,` separates parameters, and a
 * struct field declares one. */
priv bool declarator_named(const KAst *ast, const KAstNode *fn, size_t arr, size_t name, Decl *out) {
    Decl c;
    if (!read_decl(ast, fn, arr, &c)) return false;
    for (;;) {
        if (same_text(emit.shared.tok(ast, c.lbr - 1), emit.shared.tok(ast, name))) {
            *out = c;
            return true;
        }
        if (fn->kind == K_AST_FUNCTION && arr < fn->body_first) return false;
        size_t nx = after_declarator(ast, fn, c.rbr);
        if (!word(ast, nx, ",") || !is_word(ast, nx + 1) || !word(ast, nx + 2, "[")) return false;
        if (!read_decl_at(ast, fn, arr, nx + 2, &c)) return false;
    }
}

/* the name token of the first declarator of the `array` at token arr: the token before its
 * first `[` (arr + 1 when there is none, which an element type check refuses) */
priv size_t name_of_first(const KAst *ast, const KAstNode *fn, size_t arr) {
    size_t i = arr + 1;
    while (i < fn->end && !word(ast, i, "[")) i++;
    return i > arr + 1 && i < fn->end ? i - 1 : arr + 1;
}

/* The name a use spells: `v` in `v[i]`, and `v` in `b->v[i]` or `b.v[i]`, where
 * the island is anchored at the container `b`. */
priv size_t use_name(const KAst *ast, size_t anchor) {
    if (anchor + 2 < ast->tokens.len && (word(ast, anchor + 1, "->") || word(ast, anchor + 1, ".")) &&
        is_word(ast, anchor + 2))
        return anchor + 2;
    return anchor;
}

/* The module type (a `typedef struct`, a K_AST_TYPE with a name) that token t spells, or NULL. */
priv const KAstNode *module_type(const KAst *ast, size_t t) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_TYPE && n->name_first < n->name_end && same_text(emit.shared.tok(ast, n->name_first), emit.shared.tok(ast, t)))
            return n;
    }
    return NULL;
}

/* The type of the container at token c (`b` in `b->v`): the nearest declaration of
 * the name in the function, a parameter or a local, `T b` or `T *b`, where T is a
 * module type. Its token is *tt. False when there is none. */
priv bool container_type(const KAst *ast, const KAstNode *fn, size_t c, size_t *tt) {
    for (size_t j = c; j > fn->first; ) {
        j--;
        if (j == c || !is_word(ast, j) || !same_text(emit.shared.tok(ast, j), emit.shared.tok(ast, c))) continue;
        size_t t = j;
        if (t > fn->first && word(ast, t - 1, "*")) t--;
        if (t == fn->first || !is_word(ast, t - 1)) continue;
        t--;
        if (!word(ast, j + 1, ",") && !word(ast, j + 1, ")") && !word(ast, j + 1, "=") && !word(ast, j + 1, ";"))
            continue;
        if (!module_type(ast, t)) continue;
        *tt = t;
        return true;
    }
    return false;
}

/* The declaration of the field `c->f` (anchor c is the container, f its name): the
 * `array` field named f in the struct of the container's type. Refused when the
 * container's type is not known, or the struct has two fields of that name. */
priv bool field_decl(const KAst *ast, const KAstNode *fn, size_t c, Decl *out) {
    size_t f = c + 2, tt;
    if (!container_type(ast, fn, c, &tt)) return false;
    const KAstNode *t = module_type(ast, tt);
    if (!t) return false;
    bool found = false;
    for (size_t i = t->first; i < t->end && i < ast->tokens.len; i++) {
        if (!word(ast, i, "array")) continue;
        Decl d;
        if (!declarator_named(ast, t, i, f, &d)) continue;   /* the field may be a later declarator */
        if (found) return false;
        *out = d;
        found = true;
    }
    return found && out->simple && !out->binder;
}

/* The declaration of the array that the use at anchor names: the nearest
 * `array` before it, in this function, with the same name. False when there is
 * none, or the nearest one is not a form this file lowers. A use through a
 * container (`b->v`) names the field of the container's type. */
priv bool find_decl(const KAst *ast, const KAstNode *fn, size_t anchor, Decl *out) {
    if (use_name(ast, anchor) != anchor) return field_decl(ast, fn, anchor, out);
    size_t u = anchor;
    bool found = false;
    size_t best = 0;
    Decl d;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        size_t arr = is->anchor;
        if (is->kind != K_ISLAND_ARRAY || arr < fn->first || arr >= u) continue;
        if (found && arr < best) continue;
        Decl c;
        if (!declarator_named(ast, fn, arr, u, &c)) continue;
        best = arr;
        d = c;
        found = true;
    }
    if (!found) {
        /* not declared in the function: an `array` of the file (spec §4.2), the
         * variable whose declaration holds the island */
        for (size_t k = 0; k < ast->islands.len && !found; k++) {
            const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
            if (is->kind != K_ISLAND_ARRAY) continue;
            for (size_t q = 0; q < ast->nodes.len && !found; q++) {
                const KAstNode *v = keel_buffer_KAstNode_ptr(&ast->nodes, q);
                if (v->kind != K_AST_VARIABLE || is->anchor < v->first || is->anchor >= v->end) continue;
                Decl c;
                if (!declarator_named(ast, v, is->anchor, u, &c)) continue;
                d = c;
                found = true;
            }
        }
    }
    if (!found || !d.simple) return false;
    *out = d;
    return true;
}

/* 0: the constexpr at token j does not declare the name at token t; 1: it does,
 * with a decimal literal (*v is set); -1: it does, with anything else. Its
 * declaration is `constexpr T N = INIT;`, read up to `lim`. */
priv int constexpr_at(const KAst *ast, size_t j, size_t lim, size_t t, long *v) {
    size_t eq = j + 1;
    while (eq < lim && !word(ast, eq, "=") && !word(ast, eq, ";")) eq++;
    if (eq >= lim || eq < j + 3 || !word(ast, eq, "=")) return 0;
    if (!is_word(ast, eq - 1) || !same_text(emit.shared.tok(ast, eq - 1), emit.shared.tok(ast, t))) return 0;
    if (decimal_token(ast, eq + 1, v) && word(ast, eq + 2, ";")) return 1;
    return -1;
}

/* The value of the name at token t, as a constexpr of a decimal literal, seen
 * from token `at` (the array's declaration): the nearest block constexpr in the
 * body before it, read as constexpr_block.k reads uses (a sibling block is
 * skipped), and otherwise the module's constexpr of that name. */
priv bool constexpr_of(const KAst *ast, const KAstNode *fn, size_t at, size_t t, long *v) {
    if (at >= fn->body_first) {
        size_t depth = 0;
        for (size_t j = at; j > fn->body_first; ) {
            j--;
            if (word(ast, j, "}")) depth++;
            else if (word(ast, j, "{")) { if (depth) depth--; }
            else if (depth == 0 && word(ast, j, "constexpr")) {
                int r = constexpr_at(ast, j, fn->end, t, v);
                if (r != 0) return r > 0;
            }
        }
    }
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_CONSTEXPR || n->name_first >= n->name_end) continue;
        if (!same_text(emit.shared.tok(ast, n->name_first), emit.shared.tok(ast, t))) continue;
        size_t eq = n->name_first + 1;
        return word(ast, eq, "=") && eq + 1 < n->end && decimal_token(ast, eq + 1, v) &&
               (word(ast, eq + 2, ";") || eq + 2 == n->end);
    }
    return false;
}

/* The value of a dimension (a span of the declaration), when it is decimal. */
priv bool dim_value(const KAst *ast, const KAstNode *fn, const Decl *d, Span s, long *v) {
    if (s.end != s.first + 1) return false;
    if (decimal_token(ast, s.first, v)) return true;
    if (!is_word(ast, s.first)) return false;
    return constexpr_of(ast, fn, d->arr, s.first, v);
}

/* Reads the use whose name is token u: the brackets that follow it, while they
 * are brackets (`v[i]`, `m[i,j]`, `m[1][j]`). False when they do not read. */
priv bool read_use(const KAst *ast, size_t u, size_t lim, size_t rank, Use *x) {
    x->count = 0;
    x->ncomma = 0;
    size_t o = u + 1;
    while (x->count < rank && word(ast, o, "[")) {     /* the brackets past the rank are the element's */
        size_t cl = closing_of(ast, o, lim);
        if (cl == NO_TOKEN) return false;
        Span tmp[MAX_RANK];
        size_t nt = 0, tc[MAX_RANK], ntc = 0;
        if (!split_outer(ast, o + 1, cl, tmp, &nt, tc, &ntc)) return false;
        if (x->count + nt > MAX_RANK) return false;
        for (size_t k = 0; k < nt; k++) x->idx[x->count++] = tmp[k];
        for (size_t k = 0; k < ntc; k++) x->comma[x->ncomma++] = tc[k];
        o = cl + 1;
    }
    return x->count > 0;
}

/* appends x when its position is in the line [a, b) */
priv void push_in(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, Edit x) {
    if (x.at >= a && x.at < b) emit.shared.push_edit(e, ed, cnt, x);
}

void edits_index(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        size_t u = is->anchor;
        if (is->kind != K_ISLAND_ARRAY_INDEX || u < fn->first || u >= fn->end) continue;
        Use x;
        Decl d;
        if (!find_decl(ast, fn, u, &d) || !read_use(ast, use_name(ast, u), fn->end, d.ndims, &x) || x.count > d.ndims) continue;

        /* the indices: each one passes through keel_index, unless it and its
         * dimension are both known decimals (rule 6) */
        for (size_t j = 0; j < x.count; j++) {
            long iv = 0, dv = 0;
            if (single_decimal(ast, x.idx[j], &iv) && dim_value(ast, fn, &d, d.dim[j], &dv) && iv < dv)
                continue;
            Span ix = x.idx[j];
            size_t open_at = emit.shared.tok_off(ast, ix.first);
            size_t close_at = emit.shared.tok_end(ast, ix.end - 1);
            push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = open_at, .skip = 0,
                .text = "keel_index(", .text_len = 11 });
            push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close_at, .skip = 0,
                .text = ", ", .text_len = 2 });
            if (j == 0 && d.binder) {
                push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close_at, .skip = 0,
                    .text = "keel__", .text_len = 6 });
                push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TOKS, .at = close_at, .skip = 0,
                    .tok_a = d.dim[0].end - 1, .tok_b = d.dim[0].end });
            } else
            push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TOKS, .at = close_at, .skip = 0,
                .tok_a = d.dim[j].first, .tok_b = d.dim[j].end });
            push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close_at, .skip = 0,
                .text = ")", .text_len = 1 });
        }

        /* the commas between indices of one bracket become `][` (`m[i,j]` is
         * `m[i][j]`), whatever the indices are */
        for (size_t c = 0; c < x.ncomma; c++)
            push_in(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, x.comma[c]),
                .skip = 1 + blanks_after(ast, x.comma[c]), .text = "][", .text_len = 2 });
    }
}

/* the decimal value of the name at token t, a constexpr of a decimal literal, seen from
 * token `at` (constexpr_value; parallels.k reads the count of its workers with it) */
bool constexpr_value(const KAst *ast, const KAstNode *fn, size_t at, size_t t, long *v) {
    return constexpr_of(ast, fn, at, t, v);
}

bool handles_index(const KAst *ast, const KIsland *is) {
    if (is->kind != K_ISLAND_ARRAY_INDEX || is->anchor >= ast->tokens.len) return false;
    const KAstNode *fn = enclosing_fn(ast, is->anchor);
    if (!fn) return false;
    Use x;
    Decl d;
    return find_decl(ast, fn, is->anchor, &d) && read_use(ast, use_name(ast, is->anchor), fn->end, d.ndims, &x) &&
           x.count <= d.ndims;
}

bool array_of(const KAst *ast, const KAstNode *fn, size_t name, KArrayRef *out) {
    Decl d;
    if (!find_decl(ast, fn, name, &d)) return false;
    out->arr = d.arr;
    out->lbr = d.lbr;
    /* the element type ends at the first declarator's name, which a later declarator of
     * the same word does not repeat (`array i32 p[3] = {1}, q[2];`: `i32` is the type of both) */
    size_t first = name_of_first(ast, fn, d.arr);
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

bool array_dim(const KAst *ast, const KAstNode *fn, const KArrayRef *r, size_t k, long *v) {
    if (k >= r->ndims) return false;
    Decl d = { .arr = r->arr };
    Span s = { r->dim_first[k], r->dim_end[k] };
    return dim_value(ast, fn, &d, s, v);
}
