/*
   FILE: lines.k
   DESC: The lines of a module file
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/lines.k — the lines of a module file (emit_types.h; backend §6,
 * rule 3; §5.5, rule 4): the edits of a source line are applied to its text, and
 * each line is written with its own .k number. No I/O, no allocation. */
module emit.lines;
import_c <string.h>;
import emit.shared;
import emit.constexpr_block;
import emit.writer;
import emit.parallels;
import_c "engine/emit/emit_types.h";

/* Comments leave the generated text and their lines stay (backend §6, rule 3):
 * a comment is dropped, and so are the blanks before it when it ended the
 * line. Tokens do not include comments, so they sit in the gaps between
 * tokens, which hold nothing else; that is where they are found. The edits
 * are merged into `ed` in source order. */
pub void comment_edits(Emit *e, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const char *s = ast->source.ptr;
    size_t ntok = ast->tokens.len;
    size_t lo = 0, hi = ntok;
    while (lo < hi) {   /* the first token that ends after a */
        size_t mid = (lo + hi) / 2;
        if (emit.shared.tok_end(ast, mid) > a) hi = mid; else lo = mid + 1;
    }
    size_t before = *cnt;
    size_t g0 = lo > 0 ? emit.shared.tok_end(ast, lo - 1) : 0;
    for (size_t i = lo; g0 < b; i++) {
        size_t g1 = i < ntok ? emit.shared.tok_off(ast, i) : ast->source.len;
        /* the scan starts at the gap's start, not at the line's: a block comment
         * that began on an earlier line still covers the start of this one */
        size_t p0 = g0;   /* resume where an earlier line of this gap left off: a gap of many spliced lines is scanned once */
        if (e->cmt_gap == g0 && e->cmt_resume <= a && e->cmt_resume > g0) p0 = e->cmt_resume;
        for (size_t p = p0; p < g1 && p < b; ) {
            if (p <= a) { e->cmt_gap = g0; e->cmt_resume = p; }
            size_t ce;
            if (s[p] == '/' && p + 1 < g1 && s[p + 1] == '/') {
                ce = p;
                while (ce < g1 && s[ce] != '\n') ce++;
            } else if (s[p] == '/' && p + 1 < g1 && s[p + 1] == '*') {
                ce = p + 2;
                while (ce + 1 < g1 && !(s[ce] == '*' && s[ce + 1] == '/')) ce++;
                ce = ce + 2 < g1 ? ce + 2 : g1;
            } else { p++; continue; }
            size_t cs0 = p, cs = cs0 < a ? a : cs0, end = ce < b ? ce : b;
            if (end > cs && s[end - 1] == '\n') end--;     /* the break stays */
            size_t rest = end;
            while (rest < b && (s[rest] == ' ' || s[rest] == '\t')) rest++;
            if (cs0 >= a && (rest >= b || s[rest] == '\n'))   /* it began here and ended the line */
                while (cs > g0 && cs > a && (s[cs - 1] == ' ' || s[cs - 1] == '\t')) cs--;
            if (end > cs) emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = cs, .skip = end - cs, .name_tok = 0, .is_type = false });
            p = ce > p ? ce : p + 1;
        }
        if (i >= ntok) break;
        g0 = emit.shared.tok_end(ast, i);
    }
    emit.shared.sort_edits(ed, before, *cnt);
}

/* Copies source [a, b) into buf, applying the edits (sorted by position). */
/* EDIT_LINES: the line is cut here (see emit_types.h for the payload) */
priv void split_line(Emit *e, size_t ln, const char *p, size_t len) {
    const char *end = p + len;
    const char *tail = NULL;
    size_t tail_len = 0;
    bool flushed = false;
    while (p < end && e->ok) {
        const char *nl = memchr(p, '\n', (size_t)(end - p));
        const char *rec_end = nl ? nl : end;
        if (*p == 'H') {
            emit.shared.put_bytes(e, p + 2, (size_t)(rec_end - (p + 2)));
        } else {
            if (!flushed) {   /* the first half goes out now, unless it is only blanks */
                size_t i = 0;
                while (i < e->n && (e->buf[i] == ' ' || e->buf[i] == '\t')) i++;
                if (i < e->n) {
                    emit.shared.put_bytes(e, "\n", 1);
                    if (e->ok && !emit.writer.at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
                }
                e->n = 0;
                flushed = true;
            }
            if (*p == 'L') {
                size_t n = 0;
                const char *q = p + 1;
                while (q < rec_end && *q >= '0' && *q <= '9') n = n * 10 + (size_t)(*q++ - '0');
                e->n = 0;             /* e->buf is free: the first half was written */
                emit.shared.put_bytes(e, q + 1, (size_t)(rec_end - (q + 1)));
                emit.shared.put_bytes(e, "\n", 1);
                if (e->ok && !emit.writer.at(&e->w, n, (keel_slice_char){ e->n, e->buf })) e->ok = false;
                e->n = 0;
            } else if (*p == 'T') {
                tail = p + 2;
                tail_len = (size_t)(rec_end - (p + 2));
            }
        }
        p = nl ? nl + 1 : end;
    }
    if (tail) emit.shared.put_bytes(e, tail, tail_len);
}

/* what the last copy_edited consumed (Emit.spanned_end): the file writers (files.k) read it */
pub size_t spanned_end(const Emit *e) { return e->spanned_end; }

pub void copy_edited(Emit *e, size_t ln, size_t a, size_t b, const Edit *ed, size_t cnt) {
    const char *s = e->ast->source.ptr;
    size_t pos = a;
    for (size_t k = 0; k < cnt && e->ok; k++) {
        /* emit.shared.push_edit/emit.shared.sort_edits promise edits sorted and non-overlapping;
         * a violation here would underflow `at - pos` into a huge copy, reading
         * past the source. Refuse cleanly instead of trusting the invariant. */
        if (ed[k].at < pos) { emit.shared.limit(e, K_EMIT_LIMIT_LINE); return; }
        emit.shared.put_bytes(e, s + pos, ed[k].at - pos);
        if (ed[k].kind == EDIT_RENAME) emit.shared.put_mangled(e, ed[k].name_tok, ed[k].is_type);
        else if (ed[k].kind == EDIT_ASSERT) emit.shared.put_bytes(e, "_Static_assert", 14);
        else if (ed[k].kind == EDIT_STATIC) emit.shared.put_bytes(e, "static", 6);
        else if (ed[k].kind == EDIT_TAG) { emit.shared.put_bytes(e, " ", 1); emit.shared.put_mangled(e, ed[k].name_tok, true); }
        else if (ed[k].kind == EDIT_TEXT) emit.shared.put_bytes(e, ed[k].text, ed[k].text_len);
        else if (ed[k].kind == EDIT_TOKS) emit.shared.put_range(e, ed[k].tok_a, ed[k].tok_b);
        else if (ed[k].kind == EDIT_LINES) split_line(e, ln, ed[k].text, ed[k].text_len);
        else if (ed[k].kind == EDIT_ENUMERATOR) {
            emit.shared.put_mangled(e, ed[k].name_tok, true);
            emit.shared.put_bytes(e, "_", 1);
            emit.shared.put_bytes(e, s + ed[k].at, ed[k].skip);
        } else if (ed[k].kind == EDIT_ENUM_CLOSE) {
            emit.shared.put_bytes(e, "} ", 2);
            emit.shared.put_mangled(e, ed[k].name_tok, true);
        }
        pos = ed[k].at + ed[k].skip;
    }
    if (e->ok && pos < b) emit.shared.put_bytes(e, s + pos, b - pos);
    e->spanned_end = pos;
    e->scratch_n = 0;   /* the edits' text is spent */
}

/* Writes the source lines [a, b) as the .k line `ln` (one call: a changed
 * line is one text, and the writer owns its #line). */
/* A construction that rewrites a span whole (the `return` of an inline `defer`
 * cleanup, a use of another module) rebuilds its text with the renames already
 * applied (emit.shared.put_range): an edit another construction made inside that span
 * is dropped, as uses.k does for its own (drop_edits). The edits are sorted. */
pub void drop_nested(Edit *ed, size_t *cnt) {
    size_t j = 0, end = 0;
    for (size_t k = 0; k < *cnt; k++) {
        if (j > 0 && ed[k].at < end && (ed[k].at > ed[j - 1].at || ed[k].skip > 0)) continue;   /* inside the previous replacement (a replacement at the same place too) */
        ed[j++] = ed[k];
        if (ed[k].at + ed[k].skip > end) end = ed[k].at + ed[k].skip;
    }
    *cnt = j;
}

/* A combined aggregate belongs to both layers. Apply only the edits of the
 * part this file retains and preserve the source line breaks in either part. */
priv size_t aggregate_edits(Emit *e, const KAstNode *ty, size_t i, size_t first,
                              size_t a, size_t b, KEmitFile file, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    size_t next = i + 1;
    while (next < ast->nodes.len) {
        const KAstNode *var = keel_buffer_KAstNode_ptr(&ast->nodes, next);
        if (var->first != ty->first || var->kind != K_AST_VARIABLE) break;
        next++;
    }
    size_t line_text_end = b;
    if (line_text_end > a && ast->source.ptr[line_text_end - 1] == '\n') line_text_end--;
    size_t from, to;
    if (file == K_EMIT_TYPE_H) {
        size_t close = emit.shared.tok_end(ast, first - 1);
        if (a < close)
            emit_nodes_node_edits(e, ty, a, b < close ? b : close, ed, cnt);
        if (close >= a && close < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = close, .text = ";", .text_len = 1 });
        from = close;
        to = emit.shared.last_end(e, ty);
    } else {
        size_t declarators = emit.shared.tok_off(ast, first);
        if (declarators < b) {
            size_t start = declarators > a ? declarators : a;
            for (size_t j = i + 1; j < next; j++)
                emit_nodes_node_edits(e, keel_buffer_KAstNode_ptr(&ast->nodes, j), start, b, ed, cnt);
            if (declarators >= a) {
                e->n = 0;
                if (!ty->is_public) emit.shared.put_bytes(e, "static ", 7);
                emit.shared.put_aggregate_ref(e, ty);
                char *prefix = e->ok ? emit.shared.scratch(e, e->n) : NULL;
                if (prefix) {
                    memcpy(prefix, e->buf, e->n);
                    emit.shared.push_edit(e, ed, cnt, (Edit){
                        .kind = EDIT_TEXT, .at = declarators, .text = prefix, .text_len = e->n });
                }
            }
        }
        from = emit.shared.first_off(e, ty);
        to = declarators;
    }
    if (from < a) from = a;
    if (to > line_text_end) to = line_text_end;
    if (from < to)
        emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = from, .skip = to - from });
    return next - 1;
}

priv void write_line(Emit *e, size_t ln, size_t a, size_t b, KEmitFile file) {
    Edit ed[MAX_EDITS];
    size_t cnt = 0;
    e->at_line = ln;
    e->spanned_end = 0;
    bool partitioned = false;
    for (size_t i = emit.shared.nodes_from(e, a); i < e->ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (emit.shared.node_past(e, n, b)) break;
        if (!emit.shared.overlaps(e, n, a, b)) continue;
        size_t first = !e->inst && (file == K_EMIT_C || file == K_EMIT_TYPE_H)
            ? emit.shared.aggregate_declarators(e->ast, n) : SIZE_MAX;
        if (first == SIZE_MAX) emit_nodes_node_edits(e, n, a, b, ed, &cnt);
        else {
            i = aggregate_edits(e, n, i, first, a, b, file, ed, &cnt);
            partitioned = true;
        }
    }
    comment_edits(e, a, b, ed, &cnt);
    if (partitioned) emit.shared.sort_edits(ed, 0, cnt);
    drop_nested(ed, &cnt);
    if (!e->ok) return;
    const char *s = e->ast->source.ptr;
    emit.constexpr_block.pre_lines_constblock(e, ln, a, b);
    if (cnt == 0 && b > a && s[b - 1] == '\n') {
        if (!emit.writer.at(&e->w, ln, (keel_slice_char){ b - a, (char *)s + a })) e->ok = false;
    } else {
        e->n = 0;
        copy_edited(e, ln, a, b, ed, cnt);
        if (e->n == 0 || e->buf[e->n - 1] != '\n') emit.shared.put_bytes(e, "\n", 1);
        if (e->ok && !emit.writer.at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    }
    emit.constexpr_block.post_lines_constblock(e, ln, a, b);
}

pub void emit_line(Emit *e, size_t ln, size_t a, size_t b) {
    write_line(e, ln, a, b, K_EMIT_H);
}

/* one source line [a, b) with its .k number; a one-line parallel block is written as two
 * parts (its header, and its body from the cut on), so the body gets its own #line */
pub void emit_split(Emit *e, size_t ln, size_t a, size_t b, KEmitFile file) {
    size_t cut = emit.parallels.parallel_cut(e->ast, a, b);
    if (cut) {
        write_line(e, ln, a, cut, file);
        write_line(e, ln, cut, b, file);
    } else {
        write_line(e, ln, a, b, file);
    }
}

/* the whole lines [a, b), each with its own .k number, byte for byte: no comment
 * stripping and no node edit — the content of extern_c (backend §4.3.2, rules 9, 10),
 * where keel does not look inside (keel-spec §2.1) */
pub void emit_opaque_range(Emit *e, size_t a, size_t b) {
    const char *s = e->ast->source.ptr;
    for (size_t ln = emit.shared.line_at(e, a); a < b && e->ok; ln++) {
        size_t next = emit.shared.line_end(e, a);
        if (!emit.writer.at(&e->w, ln, (keel_slice_char){ next - a, (char *)s + a })) e->ok = false;
        a = next;
    }
}

/* The line [a, b) when an edit of an earlier line went on to `written`: where what is left of it starts,
 * or b when nothing is (the edit took the line, or left blanks) */
pub size_t left_of_line(const Emit *e, size_t written, size_t a, size_t b) {
    if (written <= a) return a;
    for (size_t p = written; p < b; p++) {
        char c = e->ast->source.ptr[p];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') return written;
    }
    return b;
}

/* the whole lines [a, b), each with its own .k number */
pub void emit_range(Emit *e, size_t a, size_t b, KEmitFile file) {
    size_t ln = emit.shared.line_at(e, a);
    size_t written = 0;   /* the lines before this offset went out with an edit that spans them */
    while (a < b && e->ok) {
        size_t next = emit.shared.line_end(e, a);
        a = left_of_line(e, written, a, next);
        if (a < next) {
            emit_split(e, ln, a, next, file);
            if (e->spanned_end > next) written = e->spanned_end;
        }
        a = next;
        ln++;
    }
}

