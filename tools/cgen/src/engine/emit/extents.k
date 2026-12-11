/*
   FILE: extents.k
   DESC: Emitter: the `extent` declaration
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/extents.k — `extent` (emit_internal.h; codegen design E5: one file
 * per construction; backend §5.15, spec §4.11).
 *
 * The declaration comes out as the author wrote it, minus what is keel's: the
 * word `extent`, the group brackets, and the `array` of each column (§5.15,
 * rule 1). No `typedef` is written: the program spells `struct NAME`.
 *
 *   pub extent struct grid [rows, rcap] [cols, ccap] {    struct app_pos_grid {
 *       array i32 *v;                                         i32 *v;
 *       size_t rows, cols, rcap, ccap;                         size_t rows, cols, rcap, ccap;
 *   };                                                    };
 *
 * An embedded column keeps its dimensions, each comma becoming a bracket pair
 * as in any `array` (§5.3): `array u8 r[H, W]` is `u8 r[app_pos_H][app_pos_W]`.
 *
 * One `static inline` accessor per column (§5.15, rules 2, 4 and 6) carries the
 * `#line` of the column it belongs to, and holds one `KEEL_CHECK` per index with
 * the group's whole invariant. The address is Horner over the inner capacities
 * for a column by pointer, and successive brackets for an embedded one.
 *
 * At the use point, `P.col[…]` is `*f(&P, …)` and `P->col[…]` is `*f(P, …)`
 * (rule 5), by the column island the parser leaves there. */
module emit.extents;
import emit.shared;
import emit.writer;
import_c <string.h>;
import_c "engine/names.h";
import_c "engine/emit/emit_types.h";

#define NO_TOKEN ((size_t)-1)



bool extent_column_uses(const KAst *ast, const KAstNode *n, KToken ty) {
    Extent x;
    if (!emit.shared.extent_at(ast, n, &x)) return false;
    for (size_t k = 0; k < x.columns; k++)
        for (size_t i = x.type_a[k]; i < x.type_b[k]; i++) {
            KToken token = emit.shared.tok(ast, i);
            if (token.len == ty.len && memcmp(token.ptr, ty.ptr, ty.len) == 0) return true;
        }
    return false;
}

/* whether the extent holds a field named like token `tok` */
priv bool is_field(const KAst *ast, const Extent *x, size_t tok) {
    KToken t = emit.shared.tok(ast, tok);
    for (size_t k = 0; k < x->fields; k++) {
        KToken f = emit.shared.tok(ast, x->field[k]);
        if (f.len == t.len && memcmp(f.ptr, t.ptr, t.len) == 0) return true;
    }
    return false;
}

/* The declaration's edits (rule 1): the word `extent`, the group brackets and
 * each column's `array` leave; an embedded column's commas become brackets. */
void edits_extent(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    Extent x;
    if (!emit.shared.extent_at(ast, n, &x)) return;
    size_t at = emit.shared.tok_off(ast, x.kw);
    if (at >= a && at < b)
        emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at,
            .skip = emit.shared.tok(ast, x.kw).len + emit.shared.blanks_after(ast, x.kw) });
    /* each group: from the blanks before its `[` to its `]` */
    for (size_t g = 0; g < x.groups; g++) {
        size_t from = emit.shared.tok_end(ast, x.lbr[g] - 1), to = emit.shared.tok_end(ast, x.rbr[g]);
        if (from >= a && from < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = from, .skip = to - from });
    }
    for (size_t c = 0; c < x.columns; c++) {
        at = emit.shared.tok_off(ast, x.arr[c]);
        if (at >= a && at < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at,
                .skip = emit.shared.tok(ast, x.arr[c]).len + emit.shared.blanks_after(ast, x.arr[c]) });
        if (!x.embedded[c]) continue;
        /* `[H, W]` -> `[H][W]`: each comma of the dimensions, with its blanks */
        int depth = 0;
        for (size_t i = x.dlbr[c] + 1; i < x.drbr[c]; i++) {
            if (emit.shared.opens(ast, i)) { depth++; continue; }
            if (emit.shared.closes(ast, i)) { depth--; continue; }
            if (depth != 0 || !emit.shared.tok_is(ast, i, ",")) continue;
            size_t p = emit.shared.tok_off(ast, i);
            if (p >= a && p < b)
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p,
                    .skip = 1 + emit.shared.blanks_after(ast, i), .text = "][", .text_len = 2 });
        }
        /* a dimension that names a declaration of the module takes its C name */
        for (size_t i = x.dlbr[c] + 1; i < x.drbr[c]; i++) {
            if (!emit.shared.ident(ast, i)) continue;
            const KAstNode *d = emit.shared.declared_at(e, i);
            if (!d) continue;
            size_t p = emit.shared.tok_off(ast, i);
            if (p >= a && p < b)
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_RENAME, .at = p,
                    .skip = emit.shared.tok(ast, i).len, .name_tok = d->name_first,
                    .is_type = d->kind == K_AST_TYPE || d->kind == K_AST_TAGS });
        }
    }
}

/* ---- the column accessors (rules 2, 4 and 6) ---- */

priv void put_s(Emit *e, const char *s) { emit.shared.put_bytes(e, s, strlen(s)); }

priv void put_index(Emit *e, size_t g) {
    char d[8];
    size_t n = 0;
    size_t v = g;
    do { d[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    put_s(e, "i");
    while (n) emit.shared.put_bytes(e, &d[--n], 1);
}

/* The group's capacity as C writes it: `p->ccap` for a field, the mangled name
 * for a declaration of the module, the token as written otherwise (rule 4). */
priv void put_cap(Emit *e, const Extent *x, size_t g) {
    const KAst *ast = e->ast;
    size_t tok = x->cap[g];
    if (is_field(ast, x, tok)) {
        put_s(e, "p->");
        KToken t = emit.shared.tok(ast, tok);
        emit.shared.put_bytes(e, t.ptr, t.len);
        return;
    }
    emit.shared.put_range(e, tok, tok + 1);
}

/* `static inline <T> *<symbol>_<col>_ptr(struct <tag> *p, size_t i0, ...)` */
priv void put_signature(Emit *e, const Extent *x, size_t c) {
    const KAst *ast = e->ast;
    put_s(e, "static inline ");
    emit.shared.put_range(e, x->type_a[c], x->type_b[c]);
    if (x->embedded[c]) put_s(e, " *");   /* a pointer column already writes its own `*` */
    emit.shared.put_mangled(e, x->name, true);
    put_s(e, "_");
    KToken col = emit.shared.tok(ast, x->col[c]);
    emit.shared.put_bytes(e, col.ptr, col.len);
    put_s(e, "_ptr(struct ");
    emit.shared.put_mangled(e, x->name, true);
    put_s(e, " *p");
    for (size_t g = 0; g < x->groups; g++) {
        put_s(e, ", size_t ");
        put_index(e, g);
    }
    put_s(e, ")");
}

/* the .k line a column's accessor carries: the line of its declaration */
priv size_t column_line(Emit *e, const Extent *x, size_t c) {
    return emit.shared.line_at(e, emit.shared.tok_off(e->ast, x->arr[c]));
}

/* One prototype per column, each on the line of its column (§6). */
void extent_protos(Emit *e, const KAstNode *n) {
    Extent x;
    if (!emit.shared.extent_at(e->ast, n, &x)) return;
    for (size_t c = 0; c < x.columns && e->ok; c++) {
        e->n = 0;
        put_signature(e, &x, c);
        put_s(e, ";\n");
        if (e->ok && !emit.writer.at(&e->w, column_line(e, &x, c), (keel_slice_char){ e->n, e->buf })) e->ok = false;
    }
}

/* Writes the pending text as lines of the column's own .k line: the signature
 * and each KEEL_CHECK carry the line of the column, so the abort reports it
 * (§5.17, rule 4) and not the line after it. */
priv void flush_at(Emit *e, size_t line) {
    if (e->ok && !emit.writer.at(&e->w, line, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    e->n = 0;
}

/* One accessor per column: the signature, a KEEL_CHECK per index with the
 * group's whole invariant (rule 6), and the address (rule 4). */
void extent_bodies(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    Extent x;
    if (!emit.shared.extent_at(ast, n, &x)) return;
    for (size_t c = 0; c < x.columns && e->ok; c++) {
        e->n = 0;
        size_t line = column_line(e, &x, c);
        put_signature(e, &x, c);
        put_s(e, " {\n");
        flush_at(e, line);
        for (size_t g = 0; g < x.groups; g++) {
            KToken count = emit.shared.tok(ast, x.count[g]);
            put_s(e, "    KEEL_CHECK(");
            put_index(e, g);
            put_s(e, " < p->");
            emit.shared.put_bytes(e, count.ptr, count.len);
            put_s(e, " && p->");
            emit.shared.put_bytes(e, count.ptr, count.len);
            put_s(e, " <= ");
            put_cap(e, &x, g);
            put_s(e, ", \"extent-index-out-of-bounds\");\n");
            flush_at(e, line);
        }
        put_s(e, "    return &p->");
        KToken col = emit.shared.tok(ast, x.col[c]);
        emit.shared.put_bytes(e, col.ptr, col.len);
        if (x.embedded[c]) {
            for (size_t g = 0; g < x.groups; g++) { put_s(e, "["); put_index(e, g); put_s(e, "]"); }
        } else {
            /* Horner over the inner capacities: ((i0 * c1 + i1) * c2 + i2) */
            put_s(e, "[");
            for (size_t g = 1; g < x.groups; g++) if (g > 1) put_s(e, "(");
            put_index(e, 0);
            for (size_t g = 1; g < x.groups; g++) {
                if (g > 1) put_s(e, ")");
                put_s(e, " * ");
                put_cap(e, &x, g);
                put_s(e, " + ");
                put_index(e, g);
            }
            put_s(e, "]");
        }
        put_s(e, ";\n}\n");
        if (e->ok && !emit.writer.at(&e->w, line + 1, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    }
}

/* ---- the use point (rule 5) ---- */

#define EMIT_ARROW "\xE2\x86\x92"

/* The accessor's symbol, from the island's detail (`p->x rank 1 -> <symbol>`),
 * and the `[` of the indices. False when the island is not a column access this
 * file lowers: the path must be a chain of names (`p`, `a.b`, `s->c`), the form
 * every golden writes; an expression path, which rule 5 parenthesizes, is not
 * lowered yet. */
priv bool column_at(const KAst *ast, const KIsland *is, const char **sym, size_t *sym_len,
                      size_t *open, size_t *close) {
    if (is->kind != K_ISLAND_COLUMN) return false;
    const char *t = keel_buffer_char_ptr(&ast->island_text, is->text);
    size_t len = is->text_len, arrow = len;
    for (size_t k = 0; k + 3 <= len; k++)
        if (memcmp(t + k, EMIT_ARROW, 3) == 0) { arrow = k; break; }
    if (arrow == len) return false;
    size_t s = arrow + 3;
    while (s < len && t[s] == ' ') s++;
    size_t q = s;
    while (q < len && t[q] != ' ') q++;
    if (q == s) return false;
    *sym = t + s;
    *sym_len = q - s;
    /* the tokens: `<name> (('.'|'->') <name>)+ '['` from the anchor */
    size_t i = is->anchor;
    if (!emit.shared.ident(ast, i)) return false;
    size_t links = 0;
    for (i++; emit.shared.tok_is(ast, i, ".") || emit.shared.tok_is(ast, i, "->"); i += 2) {
        if (!emit.shared.ident(ast, i + 1)) return false;
        links++;
    }
    if (links == 0 || !emit.shared.tok_is(ast, i, "[")) return false;
    size_t c = emit.shared.closer(ast, i, ast->tokens.len);
    if (c == NO_TOKEN) return false;
    *open = i;
    *close = c;
    return true;
}

bool handles_column(const KAst *ast, const KIsland *is) {
    const char *sym;
    size_t sym_len, open, close;
    return column_at(ast, is, &sym, &sym_len, &open, &close);
}

/* The `tags` set a column holds, for a `match` whose operand is that column
 * (backend §5.6, rule 3): the mangled name of the element type, found among the
 * extents of this module by the accessor's symbol. False for a column of another
 * module, or one whose elements are not a set. */
bool column_set(const KAst *ast, const KIsland *is, char *out, size_t cap, size_t *len, size_t *close_tok) {
    const char *sym;
    size_t sym_len, open, close;
    if (!ast->symbols || !column_at(ast, is, &sym, &sym_len, &open, &close)) return false;
    *close_tok = close;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        Extent x;
        if (!emit.shared.extent_at(ast, n, &x)) continue;
        KToken tag = emit.shared.tok(ast, x.name);
        for (size_t c = 0; c < x.columns; c++) {
            KToken col = emit.shared.tok(ast, x.col[c]);
            size_t want = tag.len + 1 + col.len + 4;   /* `<tag>_<col>_ptr` */
            if (sym_len < want + 1 || sym[sym_len - want - 1] != '_') continue;
            const char *w = sym + sym_len - want;
            if (memcmp(w, tag.ptr, tag.len) != 0 || w[tag.len] != '_' ||
                memcmp(w + tag.len + 1, col.ptr, col.len) != 0 || memcmp(w + tag.len + 1 + col.len, "_ptr", 4) != 0) continue;
            if (x.type_b[c] - x.type_a[c] > 2) return false;   /* `Kind` or `Kind *` */
            KToken ty = emit.shared.tok(ast, x.type_a[c]);
            const KSymbol *ts = names_resolve(ast->symbols, (keel_slice_char){ ty.len, (char *)ty.ptr });
            if (!ts || ts->kind != K_SYM_TAGS) return false;
            *len = names_mangle(ts, (keel_slice_char){ cap, out });
            return *len > 0 && *len <= cap;
        }
    }
    return false;
}

/* `P->col[i, j]` -> `*f(P, i, j)`, `P.col[i]` -> `*f(&P, i)`, and `&P.col[i]`
 * -> `f(&P, i)`: the `&*` collapses (rule 5). The path's bytes do not move, so
 * the renames of its names stay where they are. */
void edits_column(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor < n->first || is->anchor >= n->end) continue;
        const char *sym;
        size_t sym_len, open, close;
        if (!column_at(ast, is, &sym, &sym_len, &open, &close)) continue;
        bool by_value = emit.shared.tok_is(ast, open - 2, ".");
        /* an `&` right before the path: it and the accessor's `*` cancel */
        bool addressed = is->anchor > n->first && emit.shared.tok_is(ast, is->anchor - 1, "&");
        size_t at = emit.shared.tok_off(ast, is->anchor);
        if (at >= a && at < b) {
            char *w = emit.shared.scratch(e, sym_len + 3);
            if (!w) return;
            size_t q = 0;
            if (!addressed) w[q++] = '*';
            memcpy(w + q, sym, sym_len); q += sym_len;
            w[q++] = '(';
            if (by_value) w[q++] = '&';
            size_t from = at, skip = 0;
            if (addressed) { from = emit.shared.tok_off(ast, is->anchor - 1); skip = 1; }
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = from, .skip = skip, .text = w, .text_len = q });
        }
        /* `->col[` (or `.col[`) becomes the argument separator */
        size_t sep = emit.shared.tok_end(ast, open - 3);
        if (sep >= a && sep < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = sep,
                .skip = emit.shared.tok_end(ast, open) - sep, .text = ", ", .text_len = 2 });
        at = emit.shared.tok_off(ast, close);
        if (at >= a && at < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 1, .text = ")", .text_len = 1 });
    }
}
