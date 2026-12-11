/* emit/emit_extents.c — generated from emit/extents.k by cgen, C11 profile. */
#include "emit/emit_extents.h"
#include "emit/emit_shared.h"
#include "emit/emit_writer.h"
#line 1 "emit/extents.k"








































bool emit_extents_extent_column_uses(const KAst *ast, const KAstNode *n, KToken ty) {
    Extent x;
    if (!emit_shared_extent_at(ast, n, &x)) return false;
    for (size_t k = 0; k < x.columns; k++)
        for (size_t i = x.type_a[k]; i < x.type_b[k]; i++) {
            KToken token = emit_shared_tok(ast, i);
            if (token.len == ty.len && memcmp(token.ptr, ty.ptr, ty.len) == 0) return true;
        }
    return false;
}


static bool emit_extents_is_field(const KAst *ast, const Extent *x, size_t tok) {
    KToken t = emit_shared_tok(ast, tok);
    for (size_t k = 0; k < x->fields; k++) {
        KToken f = emit_shared_tok(ast, x->field[k]);
        if (f.len == t.len && memcmp(f.ptr, t.ptr, t.len) == 0) return true;
    }
    return false;
}



void emit_extents_edits_extent(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    Extent x;
    if (!emit_shared_extent_at(ast, n, &x)) return;
    size_t at = emit_shared_tok_off(ast, x.kw);
    if (at >= a && at < b)
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at,
            .skip = emit_shared_tok(ast, x.kw).len + emit_shared_blanks_after(ast, x.kw) });

    for (size_t g = 0; g < x.groups; g++) {
        size_t from = emit_shared_tok_end(ast, x.lbr[g] - 1), to = emit_shared_tok_end(ast, x.rbr[g]);
        if (from >= a && from < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = from, .skip = to - from });
    }
    for (size_t c = 0; c < x.columns; c++) {
        at = emit_shared_tok_off(ast, x.arr[c]);
        if (at >= a && at < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at,
                .skip = emit_shared_tok(ast, x.arr[c]).len + emit_shared_blanks_after(ast, x.arr[c]) });
        if (!x.embedded[c]) continue;

        int depth = 0;
        for (size_t i = x.dlbr[c] + 1; i < x.drbr[c]; i++) {
            if (emit_shared_opens(ast, i)) { depth++; continue; }
            if (emit_shared_closes(ast, i)) { depth--; continue; }
            if (depth != 0 || !emit_shared_tok_is(ast, i, ",")) continue;
            size_t p = emit_shared_tok_off(ast, i);
            if (p >= a && p < b)
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p,
                    .skip = 1 + emit_shared_blanks_after(ast, i), .text = "][", .text_len = 2 });
        }

        for (size_t i = x.dlbr[c] + 1; i < x.drbr[c]; i++) {
            if (!emit_shared_ident(ast, i)) continue;
            const KAstNode *d = emit_shared_declared_at(e, i);
            if (!d) continue;
            size_t p = emit_shared_tok_off(ast, i);
            if (p >= a && p < b)
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_RENAME, .at = p,
                    .skip = emit_shared_tok(ast, i).len, .name_tok = d->name_first,
                    .is_type = d->kind == K_AST_TYPE || d->kind == K_AST_TAGS });
        }
    }
}



static void emit_extents_put_s(Emit *e, const char *s) { emit_shared_put_bytes(e, s, strlen(s)); }

static void emit_extents_put_index(Emit *e, size_t g) {
    char d[8];
    size_t n = 0;
    size_t v = g;
    do { d[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    emit_extents_put_s(e, "i");
    while (n) emit_shared_put_bytes(e, &d[--n], 1);
}



static void emit_extents_put_cap(Emit *e, const Extent *x, size_t g) {
    const KAst *ast = e->ast;
    size_t tok = x->cap[g];
    if (emit_extents_is_field(ast, x, tok)) {
        emit_extents_put_s(e, "p->");
        KToken t = emit_shared_tok(ast, tok);
        emit_shared_put_bytes(e, t.ptr, t.len);
        return;
    }
    emit_shared_put_range(e, tok, tok + 1);
}


static void emit_extents_put_signature(Emit *e, const Extent *x, size_t c) {
    const KAst *ast = e->ast;
    emit_extents_put_s(e, "static inline ");
    emit_shared_put_range(e, x->type_a[c], x->type_b[c]);
    if (x->embedded[c]) emit_extents_put_s(e, " *");
    emit_shared_put_mangled(e, x->name, true);
    emit_extents_put_s(e, "_");
    KToken col = emit_shared_tok(ast, x->col[c]);
    emit_shared_put_bytes(e, col.ptr, col.len);
    emit_extents_put_s(e, "_ptr(struct ");
    emit_shared_put_mangled(e, x->name, true);
    emit_extents_put_s(e, " *p");
    for (size_t g = 0; g < x->groups; g++) {
        emit_extents_put_s(e, ", size_t ");
        emit_extents_put_index(e, g);
    }
    emit_extents_put_s(e, ")");
}


static size_t emit_extents_column_line(Emit *e, const Extent *x, size_t c) {
    return emit_shared_line_at(e, emit_shared_tok_off(e->ast, x->arr[c]));
}


void emit_extents_extent_protos(Emit *e, const KAstNode *n) {
    Extent x;
    if (!emit_shared_extent_at(e->ast, n, &x)) return;
    for (size_t c = 0; c < x.columns && e->ok; c++) {
        e->n = 0;
        emit_extents_put_signature(e, &x, c);
        emit_extents_put_s(e, ";\n");
        if (e->ok && !emit_writer_at(&e->w, emit_extents_column_line(e, &x, c), (keel_slice_char){ e->n, e->buf })) e->ok = false;
    }
}




static void emit_extents_flush_at(Emit *e, size_t line) {
    if (e->ok && !emit_writer_at(&e->w, line, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    e->n = 0;
}



void emit_extents_extent_bodies(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    Extent x;
    if (!emit_shared_extent_at(ast, n, &x)) return;
    for (size_t c = 0; c < x.columns && e->ok; c++) {
        e->n = 0;
        size_t line = emit_extents_column_line(e, &x, c);
        emit_extents_put_signature(e, &x, c);
        emit_extents_put_s(e, " {\n");
        emit_extents_flush_at(e, line);
        for (size_t g = 0; g < x.groups; g++) {
            KToken count = emit_shared_tok(ast, x.count[g]);
            emit_extents_put_s(e, "    KEEL_CHECK(");
            emit_extents_put_index(e, g);
            emit_extents_put_s(e, " < p->");
            emit_shared_put_bytes(e, count.ptr, count.len);
            emit_extents_put_s(e, " && p->");
            emit_shared_put_bytes(e, count.ptr, count.len);
            emit_extents_put_s(e, " <= ");
            emit_extents_put_cap(e, &x, g);
            emit_extents_put_s(e, ", \"extent-index-out-of-bounds\");\n");
            emit_extents_flush_at(e, line);
        }
        emit_extents_put_s(e, "    return &p->");
        KToken col = emit_shared_tok(ast, x.col[c]);
        emit_shared_put_bytes(e, col.ptr, col.len);
        if (x.embedded[c]) {
            for (size_t g = 0; g < x.groups; g++) { emit_extents_put_s(e, "["); emit_extents_put_index(e, g); emit_extents_put_s(e, "]"); }
        } else {

            emit_extents_put_s(e, "[");
            for (size_t g = 1; g < x.groups; g++) if (g > 1) emit_extents_put_s(e, "(");
            emit_extents_put_index(e, 0);
            for (size_t g = 1; g < x.groups; g++) {
                if (g > 1) emit_extents_put_s(e, ")");
                emit_extents_put_s(e, " * ");
                emit_extents_put_cap(e, &x, g);
                emit_extents_put_s(e, " + ");
                emit_extents_put_index(e, g);
            }
            emit_extents_put_s(e, "]");
        }
        emit_extents_put_s(e, ";\n}\n");
        if (e->ok && !emit_writer_at(&e->w, line + 1, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    }
}










static bool emit_extents_column_at(const KAst *ast, const KIsland *is, const char **sym, size_t *sym_len,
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

    size_t i = is->anchor;
    if (!emit_shared_ident(ast, i)) return false;
    size_t links = 0;
    for (i++; emit_shared_tok_is(ast, i, ".") || emit_shared_tok_is(ast, i, "->"); i += 2) {
        if (!emit_shared_ident(ast, i + 1)) return false;
        links++;
    }
    if (links == 0 || !emit_shared_tok_is(ast, i, "[")) return false;
    size_t c = emit_shared_closer(ast, i, ast->tokens.len);
    if (c == NO_TOKEN) return false;
    *open = i;
    *close = c;
    return true;
}

bool emit_extents_handles_column(const KAst *ast, const KIsland *is) {
    const char *sym;
    size_t sym_len, open, close;
    return emit_extents_column_at(ast, is, &sym, &sym_len, &open, &close);
}





bool emit_extents_column_set(const KAst *ast, const KIsland *is, char *out, size_t cap, size_t *len, size_t *close_tok) {
    const char *sym;
    size_t sym_len, open, close;
    if (!ast->symbols || !emit_extents_column_at(ast, is, &sym, &sym_len, &open, &close)) return false;
    *close_tok = close;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        Extent x;
        if (!emit_shared_extent_at(ast, n, &x)) continue;
        KToken tag = emit_shared_tok(ast, x.name);
        for (size_t c = 0; c < x.columns; c++) {
            KToken col = emit_shared_tok(ast, x.col[c]);
            size_t want = tag.len + 1 + col.len + 4;
            if (sym_len < want + 1 || sym[sym_len - want - 1] != '_') continue;
            const char *w = sym + sym_len - want;
            if (memcmp(w, tag.ptr, tag.len) != 0 || w[tag.len] != '_' ||
                memcmp(w + tag.len + 1, col.ptr, col.len) != 0 || memcmp(w + tag.len + 1 + col.len, "_ptr", 4) != 0) continue;
            if (x.type_b[c] - x.type_a[c] > 2) return false;
            KToken ty = emit_shared_tok(ast, x.type_a[c]);
            const KSymbol *ts = names_resolve(ast->symbols, (keel_slice_char){ ty.len, (char *)ty.ptr });
            if (!ts || ts->kind != K_SYM_TAGS) return false;
            *len = names_mangle(ts, (keel_slice_char){ cap, out });
            return *len > 0 && *len <= cap;
        }
    }
    return false;
}




void emit_extents_edits_column(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor < n->first || is->anchor >= n->end) continue;
        const char *sym;
        size_t sym_len, open, close;
        if (!emit_extents_column_at(ast, is, &sym, &sym_len, &open, &close)) continue;
        bool by_value = emit_shared_tok_is(ast, open - 2, ".");

        bool addressed = is->anchor > n->first && emit_shared_tok_is(ast, is->anchor - 1, "&");
        size_t at = emit_shared_tok_off(ast, is->anchor);
        if (at >= a && at < b) {
            char *w = emit_shared_scratch(e, sym_len + 3);
            if (!w) return;
            size_t q = 0;
            if (!addressed) w[q++] = '*';
            memcpy(w + q, sym, sym_len); q += sym_len;
            w[q++] = '(';
            if (by_value) w[q++] = '&';
            size_t from = at, skip = 0;
            if (addressed) { from = emit_shared_tok_off(ast, is->anchor - 1); skip = 1; }
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = from, .skip = skip, .text = w, .text_len = q });
        }

        size_t sep = emit_shared_tok_end(ast, open - 3);
        if (sep >= a && sep < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = sep,
                .skip = emit_shared_tok_end(ast, open) - sep, .text = ", ", .text_len = 2 });
        at = emit_shared_tok_off(ast, close);
        if (at >= a && at < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 1, .text = ")", .text_len = 1 });
    }
}
