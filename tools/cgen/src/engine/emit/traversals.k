/*
   FILE: traversals.k
   DESC: The `foreach` construction of a function body
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/traversals.k — the `foreach` construction of a function body;
 * codegen design E5: one file per construction; backend §5.7, §5.3 rule 9.
 * Lowered here: `foreach (T b : A..B)` over a literal range, with one binder;
 * `foreach (T v, I i : c)` and `walk (T *p, C c : x)` over a container whose type pass 3 knows
 * (KTraversal): a variable, a path of fields, an element, a view, a call. It goes to a temporary,
 * evaluated once (§5.7, rules 1 to 5 and 8); `foreach (T b : c)` over one that declares
 * `first`/`limit` (Countable, §5.1; rule 6), `range` among them; and two binders over an `array`
 * variable (rule 7). Each with a body that is a braced block or one simple statement. An object
 * with no address (a call that returns by value what the verbs take by pointer) and an `array`
 * that is not a variable stay refused.
 */
module emit.traversals;

import_c <string.h>;
import emit.shared;
import emit.mangle;
import emit.roles;
import emit.common;
import_c "engine/emit/emit_types.h";
import_c "engine/names.h";

#define NO_TOKEN ((size_t)-1)

/* the parts of a `foreach` over a literal range, as token indices */
typedef struct {
    size_t type;        /* `auto`, or the written type of the binder */
    size_t binder;      /* the binder name */
    size_t colon;       /* `:` */
    size_t dots;        /* `..` */
    size_t close;       /* the `)` that ends the header */
    size_t body;        /* the body's first token: `{`, or the statement's first token */
    size_t last;        /* the body's last token: its `}`, or the statement's `;` */
    bool braced;
} Foreach;

priv bool word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit.shared.text_is(emit.shared.tok(ast, i), s);
}

/* an identifier or a keyword-like word (a type name, `auto`, a binder) */
priv bool word_like(const KAst *ast, size_t i) {
    if (i >= ast->tokens.len) return false;
    KToken t = emit.shared.tok(ast, i);
    char c = t.len ? t.ptr[0] : 0;
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

/* the token that closes the bracket at `open`, or NO_TOKEN */
priv size_t closing(const KAst *ast, size_t open, const char *o, const char *c) {
    size_t depth = 0;
    for (size_t i = open; i < ast->tokens.len; i++) {
        if (word(ast, i, o)) depth++;
        else if (word(ast, i, c)) {
            if (--depth == 0) return i;
        }
    }
    return NO_TOKEN;
}

/* the statements that the simple-body form does not take (a body with one of
 * them needs its own braces, which this slice does not add) */
priv bool is_statement_keyword(const KAst *ast, size_t i) {
    static const char *const words[] = { "if", "for", "while", "foreach", "switch", "do", "else" };
    for (size_t k = 0; k < sizeof words / sizeof words[0]; k++)
        if (word(ast, i, words[k])) return true;
    return false;
}

/* Reads the `foreach` at token `kw`: the header is exactly `( T b : A .. B )`,
 * with exactly one `..` and non-empty A and B, and the body is a braced block
 * or one simple statement. False for every other form. */
priv bool analyze(const KAst *ast, size_t kw, Foreach *f) {
    if (!word(ast, kw, "foreach") || !word(ast, kw + 1, "(")) return false;
    size_t close = closing(ast, kw + 1, "(", ")");
    if (close == NO_TOKEN || close < kw + 6) return false;
    f->type = kw + 2;
    f->binder = kw + 3;
    f->colon = kw + 4;
    f->close = close;
    if (!word(ast, f->colon, ":") || !word_like(ast, f->type) || !word_like(ast, f->binder)) return false;

    size_t dots = NO_TOKEN, count = 0, nest = 0;
    for (size_t i = f->colon + 1; i < close; i++) {     /* the `..` of `v[1..]`, in a bound, is an index's */
        if (word(ast, i, "(") || word(ast, i, "[")) nest++;
        else if (word(ast, i, ")") || word(ast, i, "]")) nest--;
        else if (!nest && word(ast, i, "..")) { dots = i; count++; }
    }
    if (count != 1 || dots == f->colon + 1 || dots + 1 == close) return false;
    f->dots = dots;

    size_t b = close + 1;
    if (b >= ast->tokens.len) return false;
    if (word(ast, b, "{")) {
        size_t c = closing(ast, b, "{", "}");
        if (c == NO_TOKEN) return false;
        f->body = b;
        f->last = c;
        f->braced = true;
        return true;
    }
    size_t depth = 0;
    for (size_t i = b; i < ast->tokens.len; i++) {
        /* a `}` here is the function's own: the statement has no `;` before its end */
        if (word(ast, i, "{") || word(ast, i, "}") || is_statement_keyword(ast, i)) return false;
        if (word(ast, i, "(") || word(ast, i, "[")) depth++;
        else if (word(ast, i, ")") || word(ast, i, "]")) {
            if (depth == 0) return false;
            depth--;
        } else if (depth == 0 && word(ast, i, ";")) {
            f->body = b;
            f->last = i;
            f->braced = false;
            return true;
        }
    }
    return false;
}

/* the parts of a `foreach (T v, I i : c)` over a container variable */
typedef struct {
    size_t vtype_a, vtype_b;    /* the value binder's type, tokens [a, b) */
    size_t value;               /* the value binder */
    size_t itype_a, itype_b;    /* the index binder's type */
    size_t index;
    size_t cont;                /* the container's first token */
    size_t close, body, last;
    bool braced;
    bool by_pointer;            /* the container is a pointer: no `&` */
    bool is_const;              /* its declaration is `const`: so is the temporary's pointee */
    bool value_copy;            /* the verbs take the object by value: the temporary is a copy, not a pointer */
    bool walk;                  /* `walk (T *p, C c : x)`: the cursor protocol, not the index one */
    bool ptr_binder;            /* `T *v`: the element's address (`ptr`), not a copy (`get`) */
    bool ptr_overloaded;        /* `ptr` is declared in more than one arity by the container's module: suffix `1` */
    bool arr_var;                 /* the container is an `array` variable: C syntax, no verbs (spec §4.2) */
    size_t cont_end;            /* the container's last token, exclusive: cont + 1 for a variable */
    const char *dim; size_t dim_len; bool dim_binder;   /* its dimension 0 */
    const char *sym; size_t sym_len;   /* the container's instance */
    const char *vsym; size_t vsym_len; /* the prefix of its verbs: the instance, or the module a `typedef` chain stopped at */
    bool vdirect;                      /* the prefix is a module's, not an instance in the closure */
} Over;

/* the body after the `)` at close: a braced block or one simple statement */
priv bool read_body(const KAst *ast, size_t close, size_t *body, size_t *last, bool *braced) {
    size_t b = close + 1;
    if (b >= ast->tokens.len) return false;
    if (word(ast, b, "{")) {
        size_t c = closing(ast, b, "{", "}");
        if (c == NO_TOKEN) return false;
        *body = b; *last = c; *braced = true;
        return true;
    }
    size_t depth = 0;
    for (size_t i = b; i < ast->tokens.len; i++) {
        if (word(ast, i, "{") || word(ast, i, "}") || is_statement_keyword(ast, i)) return false;
        if (word(ast, i, "(") || word(ast, i, "[")) depth++;
        else if (word(ast, i, ")") || word(ast, i, "]")) {
            if (depth == 0) return false;
            depth--;
        } else if (depth == 0 && word(ast, i, ";")) {
            *body = b; *last = i; *braced = false;
            return true;
        }
    }
    return false;
}

/* the bytes at `off` in island_text, `len` long: a string of a KTraversal */
priv const char *trav_text(const KAst *ast, size_t off) {
    return k_text_at(&ast->island_text, off);
}

/* the container type's symbol and its verbs' prefix (KTraversal): false when it has no symbol */
priv bool trav_symbols(const KAst *ast, const KTraversal *tr, const char **sym, size_t *sym_len,
                         const char **vsym, size_t *vsym_len, bool *vdirect) {
    if (tr->container != K_TRAV_TYPED || !tr->sym_len || !tr->verbs_len) return false;
    *sym = trav_text(ast, tr->sym); *sym_len = tr->sym_len;
    *vsym = trav_text(ast, tr->verbs); *vsym_len = tr->verbs_len;
    *vdirect = tr->chain;
    return true;
}

/* the `:` that ends the binders of the header in (open, close), or NO_TOKEN */
priv size_t header_colon(const KAst *ast, size_t open, size_t close) {
    for (size_t i = open + 1; i < close; i++) {
        if (word(ast, i, "(") || word(ast, i, "[")) return NO_TOKEN;
        if (word(ast, i, ":")) return i;
    }
    return NO_TOKEN;
}

/* the container of the header, from KTraversal: its symbols, and what its temporary holds */
priv bool container_of(const KAst *ast, const KTraversal *tr, size_t colon, size_t close, Over *o) {
    if (!trav_symbols(ast, tr, &o->sym, &o->sym_len, &o->vsym, &o->vsym_len, &o->vdirect)) return false;
    o->cont = colon + 1;
    o->cont_end = close;
    o->by_pointer = tr->by_pointer;
    o->value_copy = tr->by_value;
    o->is_const = tr->is_const;
    o->ptr_overloaded = tr->ptr_overloaded;
    return o->cont < o->cont_end;
}

/* `( T v , I i : c )`, over a container (KTraversal) or an `array` variable */
priv bool analyze_over(const KAst *ast, const KIsland *is, size_t kw, Over *o) {
    *o = (Over){ .walk = word(ast, kw, "walk") };
    if ((!word(ast, kw, "foreach") && !o->walk) || !word(ast, kw + 1, "(")) return false;
    size_t close = closing(ast, kw + 1, "(", ")");
    if (close == NO_TOKEN) return false;
    size_t comma = NO_TOKEN, colon = header_colon(ast, kw + 1, close);
    for (size_t i = kw + 2; colon != NO_TOKEN && i < colon && comma == NO_TOKEN; i++) if (word(ast, i, ",")) comma = i;
    if (comma == NO_TOKEN || comma < kw + 4 || colon < comma + 3) return false;
    o->vtype_a = kw + 2; o->vtype_b = comma - 1; o->value = comma - 1;
    o->itype_a = comma + 1; o->itype_b = colon - 1; o->index = colon - 1;
    o->close = close;
    if (!word_like(ast, o->value) || !word_like(ast, o->index)) return false;
    for (size_t i = o->vtype_a; i < o->vtype_b && !o->walk; i++) if (word(ast, i, "*")) o->ptr_binder = true;
    if (!read_body(ast, close, &o->body, &o->last, &o->braced)) return false;
    const KTraversal *tr = traversal(ast, is);
    if (o->walk || tr->container != K_TRAV_UNTYPED) return container_of(ast, tr, colon, close, o);
    /* over an `array` variable, pass 3 knows no keel type: `sl, i : steps` */
    o->cont = colon + 1; o->cont_end = colon + 2;
    if (o->cont_end != close || !word_like(ast, o->cont)) return false;
    o->arr_var = emit.common.array_dim0(ast, o->cont, &o->dim, &o->dim_len, &o->dim_binder);
    return o->arr_var;
}

/* `( T b : c )` over a container that declares `first` and `limit` (spec §5.1, Countable), `range`
 * among them: the one-binder form (§5.7, rule 6). The binder is the index of the loop. */
priv bool analyze_countable(const KAst *ast, const KIsland *is, size_t kw, Over *o) {
    *o = (Over){0};
    if (!word(ast, kw, "foreach") || !word(ast, kw + 1, "(")) return false;
    size_t close = closing(ast, kw + 1, "(", ")");
    size_t colon = close == NO_TOKEN ? NO_TOKEN : header_colon(ast, kw + 1, close);
    if (colon == NO_TOKEN || colon < kw + 4 || !word_like(ast, colon - 1)) return false;
    o->itype_a = kw + 2; o->itype_b = colon - 1; o->index = colon - 1;
    for (size_t i = o->itype_a; i < o->itype_b; i++) if (!word_like(ast, i) && !word(ast, i, ".")) return false;
    o->close = close;
    return container_of(ast, traversal(ast, is), colon, close, o) && read_body(ast, close, &o->body, &o->last, &o->braced);
}

/* the island of the `foreach` at token `kw`, or NULL */
priv const KIsland *island_at(const KAst *ast, size_t kw) {
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if ((is->kind == K_ISLAND_FOREACH || is->kind == K_ISLAND_WALK) && is->anchor == kw) return is;
    }
    return NULL;
}

priv void put_uint(Emit *e, size_t v) {
    char dig[24];
    size_t n = 0;
    do { dig[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) emit.shared.put_bytes(e, &dig[--n], 1);
}

priv void put_tok(Emit *e, size_t i) { KToken t = emit.shared.tok(e->ast, i); emit.shared.put_bytes(e, t.ptr, t.len); }
priv void put_s(Emit *e, const char *s) { emit.shared.put_bytes(e, s, strlen(s)); }

/* the text in e->buf, moved to the scratch of this line */
priv const char *take(Emit *e, size_t *len) {
    char *s = emit.shared.scratch(e, e->n);
    if (!s) { e->n = 0; return NULL; }
    memcpy(s, e->buf, e->n);
    *len = e->n;
    e->n = 0;
    return s;
}

/* the binder's declaration over an `array`: `T v = arr[i];`, or `T *v = &arr[i];` (the scratch) */
priv const char *array_value(Emit *e, const Over *o, size_t *vl) {
    const KAst *ast = e->ast;
    e->n = 0;
    emit.shared.put_range(e, o->vtype_a, o->vtype_b);
    if (!word(ast, o->vtype_b - 1, "*")) put_s(e, " ");
    put_tok(e, o->value);
    put_s(e, o->ptr_binder ? " = &" : " = ");
    emit.shared.put_range(e, o->cont, o->cont + 1);
    put_s(e, "["); put_tok(e, o->index); put_s(e, "];");
    return take(e, vl);
}

/* the binder's declaration over a container: `T v = S_get(keel__c<N>, i);` (the scratch) */
priv const char *container_value(Emit *e, size_t n, const Over *o, size_t *vl) {
    const KAst *ast = e->ast;
    e->n = 0;
    emit.shared.put_range(e, o->vtype_a, o->vtype_b);
    if (!word(ast, o->vtype_b - 1, "*")) emit.shared.put_bytes(e, " ", 1);
    put_tok(e, o->value);
    emit.shared.put_bytes(e, " = ", 3);
    emit.shared.put_bytes(e, o->vsym, o->vsym_len);
    if (o->ptr_binder) {   /* the element's address (rule 3): `ptr(c, i)`, suffixed `1` when overloaded */
        emit.shared.put_bytes(e, "_ptr", 4);
        if (o->ptr_overloaded) emit.shared.put_bytes(e, "1", 1);
        emit.shared.put_bytes(e, "(keel__c", 8);
    } else emit.shared.put_bytes(e, "_get(keel__c", 12);
    put_uint(e, n);
    emit.shared.put_bytes(e, ", ", 2); put_tok(e, o->index);
    emit.shared.put_bytes(e, ");", 2);
    return take(e, vl);
}

/* whether the line [a, b) holds a byte of the header, or an end of the body: the only lines a traversal edits */
priv bool touches(const KAst *ast, size_t kw, const Over *o, size_t a, size_t b) {
    size_t last = emit.shared.tok_end(ast, o->last);
    return (a <= emit.shared.tok_end(ast, o->body) && b > emit.shared.tok_off(ast, kw)) || (last >= a && last < b);
}

/* the header `foreach (binders : cont)`: the binders give way to `pre`, the container stays where it
 * is, with what its own constructions became, and the `)` gives way to `suf`. The tokens before and
 * after the container were renamed by the module's rules: those edits go. */
priv void push_header(Emit *e, size_t kw, const Over *o, const char *pre, size_t pl, const char *suf, size_t sl, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t at = emit.shared.tok_off(ast, kw), cont = emit.shared.tok_off(ast, o->cont), close = emit.shared.tok_off(ast, o->close);
    emit.shared.drop_edits(ed, cnt, at, cont);
    emit.shared.drop_edits(ed, cnt, close, close + 1);
    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = cont - at, .text = pre, .text_len = pl });
    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close, .skip = 1, .text = suf, .text_len = sl });
}

/* the body: `{` -> `{ T v = ...;` (also on a line of its own, Allman: backend §5.7, rule 5), and its `}`
 * closes the outer block too; one statement takes the braces. `val` is NULL when the loop declares the binder */
priv void push_body(Emit *e, const Over *o, const char *val, size_t vl, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t in = o->braced ? emit.shared.tok_end(ast, o->body) : emit.shared.tok_off(ast, o->body);
    const char *open = o->braced ? " " : "{ ";
    if (val || !o->braced) emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = in, .skip = 0, .text = open, .text_len = strlen(open) });
    if (val) emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = in, .skip = 0, .text = val, .text_len = vl });
    if (val && !o->braced) emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = in, .skip = 0, .text = " ", .text_len = 1 });
    const char *close = o->braced ? " }" : " } }";
    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_end(ast, o->last), .skip = 0, .text = close, .text_len = strlen(close) });
}

/* the temporary of the container, up to its value: `S *keel__c<N> = &` (backend §5.7, rules 1 and 8) */
priv void put_temporary(Emit *e, size_t n, const Over *o) {
    if (o->is_const && !o->value_copy) put_s(e, "const ");
    emit.shared.put_bytes(e, o->sym, o->sym_len);
    put_s(e, o->value_copy ? " keel__c" : " *keel__c"); put_uint(e, n);
    put_s(e, " = ");
    if (o->value_copy && o->by_pointer) put_s(e, "*");
    if (!o->value_copy && !o->by_pointer) put_s(e, "&");
}

/* `foreach (T v, I i : arr) body` over an `array` variable (spec §4.2: C syntax, no verbs):
 *   { for (I i = 0; i < N; i++) { T v = arr[i]; body } }       (T *v = &arr[i] for a pointer binder)
 * N is the dimension as the declaration writes it, or `keel__<binder>` for a parameter. */
priv void edits_over_array(Emit *e, const Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t at = emit.shared.tok_off(ast, o->vtype_a - 2), end = emit.shared.tok_end(ast, o->close);   /* from the `foreach` */
    e->n = 0;
    put_s(e, "{ for (");
    emit.shared.put_range(e, o->itype_a, o->itype_b);
    put_s(e, " "); put_tok(e, o->index);
    put_s(e, " = 0; "); put_tok(e, o->index);
    put_s(e, " < ");
    if (o->dim_binder) put_s(e, "keel__");
    emit.shared.put_bytes(e, o->dim, o->dim_len);
    put_s(e, "; "); put_tok(e, o->index);
    put_s(e, "++)");
    size_t hl;
    const char *head = take(e, &hl);
    if (!head) return;
    size_t vl;
    const char *val = array_value(e, o, &vl);
    if (!val) return;
    emit.shared.drop_edits(ed, cnt, at, end);
    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = end - at, .text = head, .text_len = hl });
    push_body(e, o, val, vl, a, b, ed, cnt);
}

/* `foreach (T v, I i : c) body` (§5.7):
 *   { S *keel__c<N> = &c; size_t keel__n<N> = S_length(keel__c<N>); for (I i = 0; i < keel__n<N>; i++) { T v = S_get(keel__c<N>, i); body } }
 * The header is on the line of the `foreach` (rule 5). */
priv void edits_over(Emit *e, size_t n, size_t kw, const Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    if (emit.shared.declared_at(e, o->value) || emit.shared.declared_at(e, o->index)) { e->ok = false; return; }
    if (o->arr_var) { edits_over_array(e, o, a, b, ed, cnt); return; }
    size_t pl, sl, vl;
    e->n = 0;
    put_s(e, "{ ");
    put_temporary(e, n, o);
    const char *pre = take(e, &pl);
    if (!pre) return;
    put_s(e, "; size_t keel__n"); put_uint(e, n);
    put_s(e, " = "); emit.shared.put_bytes(e, o->vsym, o->vsym_len);
    put_s(e, "_length(keel__c"); put_uint(e, n);
    put_s(e, "); for ("); emit.shared.put_range(e, o->itype_a, o->itype_b);
    put_s(e, " "); put_tok(e, o->index);
    put_s(e, " = 0; "); put_tok(e, o->index);
    put_s(e, " < keel__n"); put_uint(e, n);
    put_s(e, "; "); put_tok(e, o->index);
    put_s(e, "++)");
    const char *suf = take(e, &sl);
    const char *val = suf ? container_value(e, n, o, &vl) : NULL;   /* the value binder: `T v = S_get(keel__c<N>, i);` */
    if (!val) return;
    push_header(e, kw, o, pre, pl, suf, sl, a, b, ed, cnt);
    push_body(e, o, val, vl, a, b, ed, cnt);
}

/* the symbol of a verb of the container's protocol: `<instance>_<verb>` for an instance of the
 * closure, else the module's own function of that name (backend §5.11); false when neither */
priv bool verb_symbol(Emit *e, const char *sym, size_t sym_len, bool direct, const char *verb, char *out, size_t cap, size_t *len) {
    const KAst *ast = e->ast;
    size_t vl = strlen(verb);
    if (direct) {   /* the chain of names chose a module: its verbs are `<module>_<verb>` */
        if (sym_len + 1 + vl > cap) return false;
        memcpy(out, sym, sym_len); out[sym_len] = '_'; memcpy(out + sym_len + 1, verb, vl);
        *len = sym_len + 1 + vl;
        return true;
    }
    for (size_t c = 0; c < ast->closure.len; c++) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, c);
        if (k->kind != K_CLOSURE_INSTANCE || k->symbol_len != sym_len || memcmp(k->symbol, sym, sym_len) != 0) continue;
        if (sym_len + 1 + vl > cap) return false;
        memcpy(out, sym, sym_len); out[sym_len] = '_'; memcpy(out + sym_len + 1, verb, vl);
        *len = sym_len + 1 + vl;
        return true;
    }
    for (size_t n = 0; n < ast->nodes.len; n++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, n);
        if (d->kind != K_AST_FUNCTION || d->name_first >= d->name_end) continue;
        KToken t = emit.shared.tok(ast, d->name_first);
        if (t.len != vl || memcmp(t.ptr, verb, vl) != 0) continue;
        size_t q = emit.mangle.decl(e->module, (keel_slice_char){ vl, (char *)verb }, false, (keel_slice_char){ cap, out });
        if (q > cap) return false;
        *len = q;
        return true;
    }
    return false;
}

/* whether the tokens [a, b) spell the module's dotted name (`app.sf`: idents and dots, alternating) */
priv bool names_module(const Emit *e, size_t a, size_t b) {
    size_t pos = 0;
    if (b <= a) return false;
    for (size_t i = a; i < b; i++) {
        if ((i - a) % 2 == 1) {
            if (!word(e->ast, i, ".") || pos >= e->module.len || e->module.ptr[pos] != '.') return false;
            pos++;
            continue;
        }
        KToken t = emit.shared.tok(e->ast, i);
        if (pos + t.len > e->module.len || memcmp(e->module.ptr + pos, t.ptr, t.len) != 0) return false;
        pos += t.len;
    }
    return pos == e->module.len;
}

/* the binder's declaration of a walk: `T *p = S_next(keel__c<N>, &c);` (the scratch); `next` is the
 * symbol of the container's `next` verb */
priv const char *walk_value(Emit *e, size_t n, const Over *o, const char *next, size_t nl, size_t *vl) {
    const KAst *ast = e->ast;
    e->n = 0;
    emit.shared.put_range(e, o->vtype_a, o->vtype_b);
    if (!word(ast, o->vtype_b - 1, "*")) put_s(e, " ");
    put_tok(e, o->value);
    put_s(e, " = "); emit.shared.put_bytes(e, next, nl);
    put_s(e, "(keel__c"); put_uint(e, n);
    put_s(e, ", &"); put_tok(e, o->index);
    put_s(e, ");");
    return take(e, vl);
}

/* `walk (T *p, C c : x) body` (§5.11):
 *   {   S *keel__c<N> = x; C c = S_begin(keel__c<N>); while (S_has_next(keel__c<N>, &c)) { T *p = S_next(keel__c<N>, &c); body } }
 * on the line of the `walk`. The cursor is written with its type; the verbs are the container's. */
priv void edits_walk(Emit *e, size_t n, size_t kw, const Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (emit.shared.declared_at(e, o->value) || emit.shared.declared_at(e, o->index)) { e->ok = false; return; }
    char vb[3][NAME_CAP];
    size_t vl3[3], pl, sl, vl;
    if (!verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "begin", vb[0], NAME_CAP, &vl3[0]) ||
        !verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "has_next", vb[1], NAME_CAP, &vl3[1]) ||
        !verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "next", vb[2], NAME_CAP, &vl3[2])) { e->ok = false; return; }
    e->n = 0;
    put_s(e, "{   ");
    put_temporary(e, n, o);
    const char *pre = take(e, &pl);
    if (!pre) return;
    put_s(e, "; ");
    /* `lst.cursor` and `app.sf.cursor` name the module's own type, as one token or as several: only
     * the name is written, mangled (the qualifier is the module's dotted name, e->module) */
    KToken nm_tok = {0};
    bool own = false;
    size_t ncnt = o->itype_b - o->itype_a;
    if (ncnt >= 3 && ncnt % 2 == 1 && names_module(e, o->itype_a, o->itype_b - 2)) {
        own = true;
        nm_tok = emit.shared.tok(ast, o->itype_b - 1);
    } else if (ncnt == 1) {
        KToken ct = emit.shared.tok(ast, o->itype_a);
        size_t dot = ct.len;
        for (size_t q = 0; q < ct.len; q++) if (ct.ptr[q] == '.') dot = q;
        if (dot < ct.len) {
            KToken qual = { .ptr = ct.ptr, .len = dot };
            own = qual.len == e->module.len && memcmp(qual.ptr, e->module.ptr, qual.len) == 0;
            nm_tok = (KToken){ .ptr = ct.ptr + dot + 1, .len = ct.len - dot - 1 };
        }
    }
    if (own) {
        char nm[NAME_CAP];
        size_t q = emit.mangle.decl(e->module, (keel_slice_char){ nm_tok.len, (char *)nm_tok.ptr }, true, (keel_slice_char){ sizeof nm, nm });
        if (q > sizeof nm) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return; }
        emit.shared.put_bytes(e, nm, q);
    } else {
        emit.shared.put_range(e, o->itype_a, o->itype_b);
    }
    put_s(e, " "); put_tok(e, o->index);
    put_s(e, " = "); emit.shared.put_bytes(e, vb[0], vl3[0]);
    put_s(e, "(keel__c"); put_uint(e, n);
    put_s(e, "); while ("); emit.shared.put_bytes(e, vb[1], vl3[1]);
    put_s(e, "(keel__c"); put_uint(e, n);
    put_s(e, ", &"); put_tok(e, o->index);
    put_s(e, "))");
    const char *suf = take(e, &sl);
    const char *val = suf ? walk_value(e, n, o, vb[2], vl3[2], &vl) : NULL;
    if (!val) return;
    push_header(e, kw, o, pre, pl, suf, sl, a, b, ed, cnt);
    push_body(e, o, val, vl, a, b, ed, cnt);
}

/* `<verb>(c)` of a countable container: of its temporary, or of the variable itself */
priv void put_bound(Emit *e, size_t n, const Over *o, const char *verb, size_t len) {
    emit.shared.put_bytes(e, verb, len);
    put_s(e, "(");
    if (o->cont_end == o->cont + 1) {
        put_s(e, o->value_copy ? (o->by_pointer ? "*" : "") : o->by_pointer ? "" : "&");
        emit.shared.put_range(e, o->cont, o->cont_end);
    } else { put_s(e, "keel__c"); put_uint(e, n); }
    put_s(e, ")");
}

/* `foreach (T b : c) body` over a Countable (§5.7, rule 6), `range` among them:
 *   { size_t keel__f<N> = S_first(c); size_t keel__l<N> = S_limit(c); for (T b = keel__f<N>; b < keel__l<N>; b++) body }
 * A container that is not a variable goes to a temporary first (`S *keel__c<N> = &x->c;`): it is
 * evaluated once. The header is on the line of the `foreach` (rule 5). */
priv void edits_countable(Emit *e, size_t n, size_t kw, const Over *o, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (emit.shared.declared_at(e, o->index)) { e->ok = false; return; }
    char vf[NAME_CAP], vt[NAME_CAP];
    size_t lf, lt, pl = 0, sl;
    if (!verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "first", vf, NAME_CAP, &lf) ||
        !verb_symbol(e, o->vsym, o->vsym_len, o->vdirect, "limit", vt, NAME_CAP, &lt)) { e->ok = false; return; }
    bool variable = o->cont_end == o->cont + 1;
    const char *pre = NULL;
    e->n = 0;
    put_s(e, "{ ");
    if (!variable) {
        put_temporary(e, n, o);
        pre = take(e, &pl);
        if (!pre) return;
        put_s(e, "; ");
    }
    put_s(e, "size_t keel__f"); put_uint(e, n);
    put_s(e, " = "); put_bound(e, n, o, vf, lf);
    put_s(e, "; size_t keel__l"); put_uint(e, n);
    put_s(e, " = "); put_bound(e, n, o, vt, lt);
    put_s(e, "; for (");
    if (o->itype_b == o->itype_a + 1 && word(ast, o->itype_a, "auto")) put_s(e, "size_t");   /* a written type stays */
    else emit.shared.put_range(e, o->itype_a, o->itype_b);
    put_s(e, " "); put_tok(e, o->index);
    put_s(e, " = keel__f"); put_uint(e, n);
    put_s(e, "; "); put_tok(e, o->index);
    put_s(e, " < keel__l"); put_uint(e, n);
    put_s(e, "; "); put_tok(e, o->index);
    put_s(e, "++)");
    const char *suf = take(e, &sl);
    if (!suf) return;
    if (variable) {
        size_t at = emit.shared.tok_off(ast, kw), end = emit.shared.tok_end(ast, o->close);
        emit.shared.drop_edits(ed, cnt, at, end);
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = end - at, .text = suf, .text_len = sl });
    } else push_header(e, kw, o, pre, pl, suf, sl, a, b, ed, cnt);
    push_body(e, o, NULL, 0, a, b, ed, cnt);
}

pub void edits_foreach(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t kw = fn->body_first; kw < fn->body_end; kw++) {
        if (!word(ast, kw, "foreach") && !word(ast, kw, "walk")) continue;
        const KIsland *is = island_at(ast, kw);
        Over o;
        bool over = is && analyze_over(ast, is, kw, &o);
        if (over || (is && analyze_countable(ast, is, kw, &o))) {
            if (!touches(ast, kw, &o, a, b)) continue;
            size_t n = emit.shared.capture_ordinal(ast, fn, kw);
            if (!over) edits_countable(e, n, kw, &o, a, b, ed, cnt);
            else if (o.walk) edits_walk(e, n, kw, &o, a, b, ed, cnt);
            else edits_over(e, n, kw, &o, a, b, ed, cnt);
            continue;
        }
        Foreach f;
        /* Support has validated the island; this plan is the single analysis
         * needed here, rather than calling handles_foreach to build and drop it. */
        if (!is || (is->kind != K_ISLAND_FOREACH && is->kind != K_ISLAND_WALK) ||
            traversal(ast, is)->container != K_TRAV_RANGE_LITERAL || !analyze(ast, kw, &f)) continue;
        /* the binder's name is written again in the C text; a binder that is also
         * a module name would be renamed in the copied tokens only, so refuse it */
        if (emit.shared.declared_at(e, f.binder)) { e->ok = false; return; }

        KToken name = emit.shared.tok(ast, f.binder);
        size_t nlen = name.len;
        /* `; i < ` and `; i++)`: the binder's name, in the scratch of this line */
        /* `a..=b`: the bound is `keel_inclusive(b)` (spec §4.5), which `..<` and `..` do not have */
        bool inclusive = token_is_inclusive_dots(emit.shared.tok(ast, f.dots));
        size_t slen = nlen + 5 + (inclusive ? 15 : 0), tlen = nlen + 5 + (inclusive ? 1 : 0);
        char *s = emit.shared.scratch(e, slen);
        if (!s) return;
        s[0] = ';'; s[1] = ' ';
        memcpy(s + 2, name.ptr, nlen);
        memcpy(s + 2 + nlen, " < ", 3);
        if (inclusive) memcpy(s + 5 + nlen, "keel_inclusive(", 15);
        char *t = emit.shared.scratch(e, tlen);
        if (!t) return;
        size_t tp = 0;
        if (inclusive) t[tp++] = ')';
        t[tp++] = ';'; t[tp++] = ' ';
        memcpy(t + tp, name.ptr, nlen);
        memcpy(t + tp + nlen, "++)", 3);

        /* foreach -> `{ for` */
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, kw),
            .skip = emit.shared.tok(ast, kw).len, .text = "{ for", .text_len = 5 });
        /* auto -> size_t; a written type stays */
        if (word(ast, f.type, "auto"))
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, f.type),
                .skip = emit.shared.tok(ast, f.type).len, .text = "size_t", .text_len = 6 });
        /* `:` -> `=` */
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, f.colon),
            .skip = 1, .text = "=", .text_len = 1 });
        /* `..` -> `; i < ` */
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, f.dots),
            .skip = emit.shared.tok(ast, f.dots).len, .text = s, .text_len = slen });
        /* the `)` of the header -> `; i++)` */
        emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, f.close),
            .skip = 1, .text = t, .text_len = tlen });
        if (f.braced) {
            /* the block's `}` closes the `for` as well */
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_end(ast, f.last),
                .skip = 0, .text = " }", .text_len = 2 });
        } else {
            /* one statement: a block around it, closed after its `;` */
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, f.body),
                .skip = 0, .text = "{ ", .text_len = 2 });
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_end(ast, f.last),
                .skip = 0, .text = " } }", .text_len = 4 });
        }
    }
}

pub const KTraversal *traversal(const KAst *ast, const KIsland *is) {
    return keel_buffer_KTraversal_ptr(&ast->traversals, is->trav);
}

pub bool handles_foreach(const KAst *ast, const KIsland *is) {
    if (is->kind != K_ISLAND_FOREACH && is->kind != K_ISLAND_WALK) return false;
    if (traversal(ast, is)->container != K_TRAV_RANGE_LITERAL) {
        Over o;
        return analyze_over(ast, is, is->anchor, &o) || analyze_countable(ast, is, is->anchor, &o);
    }
    Foreach f;
    return analyze(ast, is->anchor, &f);
}
