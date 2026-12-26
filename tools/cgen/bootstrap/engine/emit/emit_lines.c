/* emit/emit_lines.c — generated from emit/lines.k by cgen, C11 profile. */
#include "emit/emit_lines.h"
#include "emit/emit_constexpr_block.h"
#include "emit/emit_parallels.h"
#include "emit/emit_shared.h"
#include "emit/emit_writer.h"
#line 1 "emit/lines.k"























void emit_lines_comment_edits(Emit *e, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const char *s = ast->source.ptr;
    size_t ntok = ast->tokens.len;
    size_t lo = 0, hi = ntok;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (emit_shared_tok_end(ast, mid) > a) hi = mid; else lo = mid + 1;
    }
    size_t before = *cnt;
    size_t g0 = lo > 0 ? emit_shared_tok_end(ast, lo - 1) : 0;
    for (size_t i = lo; g0 < b; i++) {
        size_t g1 = i < ntok ? emit_shared_tok_off(ast, i) : ast->source.len;


        size_t p0 = g0;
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
            if (end > cs && s[end - 1] == '\n') end--;
            size_t rest = end;
            while (rest < b && (s[rest] == ' ' || s[rest] == '\t')) rest++;
            if (cs0 >= a && (rest >= b || s[rest] == '\n'))
                while (cs > g0 && cs > a && (s[cs - 1] == ' ' || s[cs - 1] == '\t')) cs--;
            if (end > cs) emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = cs, .skip = end - cs, .name_tok = 0, .is_type = false });
            p = ce > p ? ce : p + 1;
        }
        if (i >= ntok) break;
        g0 = emit_shared_tok_end(ast, i);
    }
    emit_shared_sort_edits(ed, before, *cnt);
}



static void emit_lines_split_line(Emit *e, size_t ln, const char *p, size_t len) {
    const char *end = p + len;
    const char *tail = NULL;
    size_t tail_len = 0;
    bool flushed = false;
    while (p < end && e->ok) {
        const char *nl = memchr(p, '\n', (size_t)(end - p));
        const char *rec_end = nl ? nl : end;
        if (*p == 'H') {
            emit_shared_put_bytes(e, p + 2, (size_t)(rec_end - (p + 2)));
        } else {
            if (!flushed) {
                size_t i = 0;
                while (i < e->n && (e->buf[i] == ' ' || e->buf[i] == '\t')) i++;
                if (i < e->n) {
                    emit_shared_put_bytes(e, "\n", 1);
                    if (e->ok && !emit_writer_at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
                }
                e->n = 0;
                flushed = true;
            }
            if (*p == 'L') {
                size_t n = 0;
                const char *q = p + 1;
                while (q < rec_end && *q >= '0' && *q <= '9') n = n * 10 + (size_t)(*q++ - '0');
                e->n = 0;
                emit_shared_put_bytes(e, q + 1, (size_t)(rec_end - (q + 1)));
                emit_shared_put_bytes(e, "\n", 1);
                if (e->ok && !emit_writer_at(&e->w, n, (keel_slice_char){ e->n, e->buf })) e->ok = false;
                e->n = 0;
            } else if (*p == 'T') {
                tail = p + 2;
                tail_len = (size_t)(rec_end - (p + 2));
            }
        }
        p = nl ? nl + 1 : end;
    }
    if (tail) emit_shared_put_bytes(e, tail, tail_len);
}


size_t emit_lines_spanned_end(const Emit *e) { return e->spanned_end; }

void emit_lines_copy_edited(Emit *e, size_t ln, size_t a, size_t b, const Edit *ed, size_t cnt) {
    const char *s = e->ast->source.ptr;
    size_t pos = a;
    for (size_t k = 0; k < cnt && e->ok; k++) {



        if (ed[k].at < pos) { emit_shared_limit(e, K_EMIT_LIMIT_LINE); return; }
        emit_shared_put_bytes(e, s + pos, ed[k].at - pos);
        if (ed[k].kind == EDIT_RENAME) emit_shared_put_mangled(e, ed[k].name_tok, ed[k].is_type);
        else if (ed[k].kind == EDIT_ASSERT) emit_shared_put_bytes(e, "_Static_assert", 14);
        else if (ed[k].kind == EDIT_STATIC) emit_shared_put_bytes(e, "static", 6);
        else if (ed[k].kind == EDIT_TAG) { emit_shared_put_bytes(e, " ", 1); emit_shared_put_mangled(e, ed[k].name_tok, true); }
        else if (ed[k].kind == EDIT_TEXT) emit_shared_put_bytes(e, ed[k].text, ed[k].text_len);
        else if (ed[k].kind == EDIT_TOKS) emit_shared_put_range(e, ed[k].tok_a, ed[k].tok_b);
        else if (ed[k].kind == EDIT_LINES) emit_lines_split_line(e, ln, ed[k].text, ed[k].text_len);
        else if (ed[k].kind == EDIT_ENUMERATOR) {
            emit_shared_put_mangled(e, ed[k].name_tok, true);
            emit_shared_put_bytes(e, "_", 1);
            emit_shared_put_bytes(e, s + ed[k].at, ed[k].skip);
        } else if (ed[k].kind == EDIT_ENUM_CLOSE) {
            emit_shared_put_bytes(e, "} ", 2);
            emit_shared_put_mangled(e, ed[k].name_tok, true);
        }
        pos = ed[k].at + ed[k].skip;
    }
    if (e->ok && pos < b) emit_shared_put_bytes(e, s + pos, b - pos);
    e->spanned_end = pos;
    e->scratch_n = 0;
}







void emit_lines_drop_nested(Edit *ed, size_t *cnt) {
    size_t j = 0, end = 0;
    for (size_t k = 0; k < *cnt; k++) {
        if (j > 0 && ed[k].at < end && (ed[k].at > ed[j - 1].at || ed[k].skip > 0)) continue;
        ed[j++] = ed[k];
        if (ed[k].at + ed[k].skip > end) end = ed[k].at + ed[k].skip;
    }
    *cnt = j;
}



static size_t emit_lines_aggregate_edits(Emit *e, const KAstNode *ty, size_t i, size_t first,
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
        size_t close = emit_shared_tok_end(ast, first - 1);
        if (a < close)
            emit_nodes_node_edits(e, ty, a, b < close ? b : close, ed, cnt);
        if (close >= a && close < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = close, .text = ";", .text_len = 1 });
        from = close;
        to = emit_shared_last_end(e, ty);
    } else {
        size_t declarators = emit_shared_tok_off(ast, first);
        if (declarators < b) {
            size_t start = declarators > a ? declarators : a;
            for (size_t j = i + 1; j < next; j++)
                emit_nodes_node_edits(e, keel_buffer_KAstNode_ptr(&ast->nodes, j), start, b, ed, cnt);
            if (declarators >= a) {
                e->n = 0;
                if (!ty->is_public) emit_shared_put_bytes(e, "static ", 7);
                emit_shared_put_aggregate_ref(e, ty);
                char *prefix = e->ok ? emit_shared_scratch(e, e->n) : NULL;
                if (prefix) {
                    memcpy(prefix, e->buf, e->n);
                    emit_shared_push_edit(e, ed, cnt, (Edit){
                        .kind = EDIT_TEXT, .at = declarators, .text = prefix, .text_len = e->n });
                }
            }
        }
        from = emit_shared_first_off(e, ty);
        to = declarators;
    }
    if (from < a) from = a;
    if (to > line_text_end) to = line_text_end;
    if (from < to)
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = from, .skip = to - from });
    return next - 1;
}

static void emit_lines_write_line(Emit *e, size_t ln, size_t a, size_t b, KEmitFile file) {
    Edit ed[MAX_EDITS];
    size_t cnt = 0;
    e->at_line = ln;
    e->spanned_end = 0;
    bool partitioned = false;
    for (size_t i = emit_shared_nodes_from(e, a); i < e->ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (emit_shared_node_past(e, n, b)) break;
        if (!emit_shared_overlaps(e, n, a, b)) continue;
        size_t first = !e->inst && (file == K_EMIT_C || file == K_EMIT_TYPE_H)
            ? emit_shared_aggregate_declarators(e->ast, n) : SIZE_MAX;
        if (first == SIZE_MAX) emit_nodes_node_edits(e, n, a, b, ed, &cnt);
        else {
            i = emit_lines_aggregate_edits(e, n, i, first, a, b, file, ed, &cnt);
            partitioned = true;
        }
    }
    emit_lines_comment_edits(e, a, b, ed, &cnt);
    if (partitioned) emit_shared_sort_edits(ed, 0, cnt);
    emit_lines_drop_nested(ed, &cnt);
    if (!e->ok) return;
    const char *s = e->ast->source.ptr;
    emit_constexpr_block_pre_lines_constblock(e, ln, a, b);
    if (cnt == 0 && b > a && s[b - 1] == '\n') {
        if (!emit_writer_at(&e->w, ln, (keel_slice_char){ b - a, (char *)s + a })) e->ok = false;
    } else {
        e->n = 0;
        emit_lines_copy_edited(e, ln, a, b, ed, cnt);
        if (e->n == 0 || e->buf[e->n - 1] != '\n') emit_shared_put_bytes(e, "\n", 1);
        if (e->ok && !emit_writer_at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    }
    emit_constexpr_block_post_lines_constblock(e, ln, a, b);
}

void emit_lines_emit_line(Emit *e, size_t ln, size_t a, size_t b) {
    emit_lines_write_line(e, ln, a, b, K_EMIT_H);
}



void emit_lines_emit_split(Emit *e, size_t ln, size_t a, size_t b, KEmitFile file) {
    size_t cut = emit_parallels_parallel_cut(e->ast, a, b);
    if (cut) {
        emit_lines_write_line(e, ln, a, cut, file);
        emit_lines_write_line(e, ln, cut, b, file);
    } else {
        emit_lines_write_line(e, ln, a, b, file);
    }
}




void emit_lines_emit_opaque_range(Emit *e, size_t a, size_t b) {
    const char *s = e->ast->source.ptr;
    for (size_t ln = emit_shared_line_at(e, a); a < b && e->ok; ln++) {
        size_t next = emit_shared_line_end(e, a);
        if (!emit_writer_at(&e->w, ln, (keel_slice_char){ next - a, (char *)s + a })) e->ok = false;
        a = next;
    }
}



size_t emit_lines_left_of_line(const Emit *e, size_t written, size_t a, size_t b) {
    if (written <= a) return a;
    for (size_t p = written; p < b; p++) {
        char c = e->ast->source.ptr[p];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') return written;
    }
    return b;
}


void emit_lines_emit_range(Emit *e, size_t a, size_t b, KEmitFile file) {
    size_t ln = emit_shared_line_at(e, a);
    size_t written = 0;
    while (a < b && e->ok) {
        size_t next = emit_shared_line_end(e, a);
        a = emit_lines_left_of_line(e, written, a, next);
        if (a < next) {
            emit_lines_emit_split(e, ln, a, next, file);
            if (e->spanned_end > next) written = e->spanned_end;
        }
        a = next;
        ln++;
    }
}

