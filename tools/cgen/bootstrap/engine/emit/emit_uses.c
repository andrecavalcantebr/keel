/* emit/emit_uses.c — generated from emit/uses.k by cgen, C11 profile. */
#include "emit/emit_uses.h"
#include "emit/emit_common.h"
#include "emit/emit_decls.h"
#include "emit/emit_extents.h"
#include "emit/emit_generic.h"
#include "emit/emit_mangle.h"
#include "emit/emit_parallels.h"
#include "emit/emit_shared.h"
#include "emit/emit_use_paths.h"
#include "emit/emit_writer.h"
#line 1 "emit/uses.k"










































static size_t emit_uses_span_end(const KAst *ast, size_t anchor, const Detail *d) {
    size_t q = 0, i = anchor;
    while (q < d->left_len) {
        if (d->left[q] == ' ') { q++; continue; }
        if (i >= ast->tokens.len) return NO_TOKEN;
        KToken t = emit_shared_tok(ast, i);
        if (t.len == 0 || q + t.len > d->left_len || memcmp(d->left + q, t.ptr, t.len) != 0) return NO_TOKEN;
        q += t.len;
        i++;
    }
    return i;
}


static const KModule *emit_uses_qualifier_at(const KAst *ast, size_t first, size_t last, bool published) {
    KToken start = emit_shared_tok(ast, first), end = emit_shared_tok(ast, last);
    keel_slice_char name = { (size_t)(end.ptr + end.len - start.ptr), start.ptr };
    return names_module_qualifier(ast->symbols, name, published);
}



static size_t emit_uses_header_of_use(const KAst *ast, const KIsland *is, const Detail *d,
                            const char *ext, char *path, size_t cap) {
    const KModule *owner = NULL;
    size_t i = is->anchor;
    KToken first = emit_shared_tok(ast, i);
    if (is->kind == K_ISLAND_TYPE &&
        (emit_shared_text_is(first, "struct") || emit_shared_text_is(first, "union") || emit_shared_text_is(first, "enum")))
        first = emit_shared_tok(ast, ++i);

    if (ast->symbols && token_is_ident(first)) {
        size_t last = i;
        while (emit_shared_text_is(emit_shared_tok(ast, last + 1), ".") && token_is_ident(emit_shared_tok(ast, last + 2)))
            last += 2;

        for (size_t q = last; q >= i + 4 && !owner; q -= 2)
            owner = emit_uses_qualifier_at(ast, i, q - 2, true);
    }
    return emit_use_paths_header_of_module(ast, owner, d->sym, d->sym_len, ext, path, cap);
}


static bool emit_uses_declared_here(const KAst *ast, const Detail *d) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->name_first >= n->name_end) continue;


        if (n->kind == K_AST_IMPORT || n->kind == K_AST_IMPORT_C || k == ast->module) continue;
        KToken t = emit_shared_tok(ast, n->name_first);
        size_t nm = 0;
        while (nm < d->left_len && d->left[nm] != ' ') nm++;
        if (t.len == nm && memcmp(t.ptr, d->left, nm) == 0) return true;
    }
    return false;
}




static bool emit_uses_own_protocol_call(const KAst *ast, const Detail *d) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end) continue;
        KToken t = emit_shared_tok(ast, n->name_first);
        size_t nm = 0;
        while (nm < d->left_len && d->left[nm] != ' ') nm++;
        if (t.len == nm && memcmp(t.ptr, d->left, nm) == 0) return emit_generic_over_protocol(ast, n);
    }
    return false;
}








static bool emit_uses_marks_of3(const Detail *d, unsigned *amp, unsigned *tyk, unsigned *dmk, unsigned *deref) {
    *amp = 0;
    *tyk = 0;
    *dmk = 0;
    *deref = 0;
    size_t p = 0;
    while (p < d->marks_len) {
        if (d->marks[p] == ' ') { p++; continue; }
        unsigned *set = amp;
        if (d->marks[p] == '&') p++;
        else if (d->marks[p] == '*') { p++; set = deref; }
        else if (p + 5 <= d->marks_len && memcmp(d->marks + p, "type:", 5) == 0) { p += 5; set = tyk; }
        else if (p + 4 <= d->marks_len && memcmp(d->marks + p, "dim:", 4) == 0) { p += 4; set = dmk; }
        else return false;
        unsigned k = 0;
        size_t digits = 0;
        while (p < d->marks_len && d->marks[p] >= '0' && d->marks[p] <= '9') { k = k * 10 + (unsigned)(d->marks[p++] - '0'); digits++; }
        if (!digits || k == 0 || k > 16) return false;
        *set |= 1u << k;
    }
    return true;
}



static bool emit_uses_call_args(const KAst *ast, size_t open, size_t first[17], size_t last[17], size_t *argc) {
    if (open >= ast->tokens.len || !emit_shared_text_is(emit_shared_tok(ast, open), "(")) return false;
    size_t depth = 0, start = open + 1;
    *argc = 0;
    for (size_t j = open + 1; j < ast->tokens.len; j++) {
        KToken t = emit_shared_tok(ast, j);
        if (emit_shared_text_is(t, "(") || emit_shared_text_is(t, "[") || emit_shared_text_is(t, "{")) depth++;
        else if (depth > 0 && (emit_shared_text_is(t, ")") || emit_shared_text_is(t, "]") || emit_shared_text_is(t, "}"))) depth--;
        else if (depth == 0 && (emit_shared_text_is(t, ",") || emit_shared_text_is(t, ")"))) {
            if (j > start) {
                if (*argc == 16) return false;
                first[++*argc] = start;
                last[*argc] = j;
            }
            start = j + 1;
            if (emit_shared_text_is(t, ")")) return true;
        }
    }
    return false;
}




static bool emit_uses_own_call_rewritten(const Detail *d) {
    for (size_t k = 0; k + 5 <= d->marks_len; k++)
        if (memcmp(d->marks + k, "type:", 5) == 0) return true;
    for (size_t k = 0; k + 4 <= d->marks_len; k++)
        if (memcmp(d->marks + k, "dim:", 4) == 0) return true;
    size_t n = d->sym_len;
    while (n > 0 && d->sym[n - 1] >= '0' && d->sym[n - 1] <= '9') n--;
    return n < d->sym_len && n >= d->left_len && memcmp(d->sym + n - d->left_len, d->left, d->left_len) == 0;
}

bool emit_uses_foreign_island(const KAst *ast, const KIsland *is) {
    if (is->kind != K_ISLAND_TYPE && is->kind != K_ISLAND_NAME && is->kind != K_ISLAND_CALL) return false;
    Detail d;
    if (!emit_common_detail_of(ast, is, &d)) return false;


    if (emit_generic_module_is_generic(ast) && (is->kind == K_ISLAND_TYPE || is->kind == K_ISLAND_CALL)) return true;
    if (!emit_uses_declared_here(ast, &d)) return true;
    return is->kind == K_ISLAND_CALL && (emit_uses_own_call_rewritten(&d) || emit_uses_own_protocol_call(ast, &d));
}


static const KAst *emit_uses_callee_module(const KAst *ast, size_t anchor, size_t end, size_t *name) {
    if (!ast->symbols) return NULL;
    *name = end - 1;
    if (end - anchor >= 3 && emit_shared_text_is(emit_shared_tok(ast, end - 2), ".")) {
        const KModule *mod = emit_uses_qualifier_at(ast, anchor, end - 3, false);
        return mod ? mod->ast : NULL;
    }
    if (end - anchor != 1) return NULL;
    KToken f = emit_shared_tok(ast, anchor);
    const KSymbol *s = names_resolve(ast->symbols, (keel_slice_char){ f.len, (char *)f.ptr });
    if (s && s->kind == K_SYM_FUNCTION && s->origin) return s->origin->ast;
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->name_first < n->name_end) {
            KToken t = emit_shared_tok(ast, n->name_first);
            if (t.len == f.len && memcmp(t.ptr, f.ptr, f.len) == 0) return ast;
        }
    }
    return NULL;
}




static int emit_uses_returns_type_pointer(const KAst *m, KToken name, size_t argc, size_t k) {
    for (size_t i = 0; i < m->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&m->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end || n->name_first < 2) continue;
        KToken t = emit_shared_tok(m, n->name_first);
        if (t.len != name.len || memcmp(t.ptr, name.ptr, t.len) != 0) continue;
        size_t open = n->name_first + 1;
        if (open >= n->end || !emit_shared_text_is(emit_shared_tok(m, open), "(")) continue;

        size_t pf[17], count = 0, depth = 0, start = open + 1;
        for (size_t j = open + 1; j < n->end; j++) {
            KToken x = emit_shared_tok(m, j);
            if (emit_shared_text_is(x, "(") || emit_shared_text_is(x, "[")) depth++;
            else if (depth > 0 && (emit_shared_text_is(x, ")") || emit_shared_text_is(x, "]"))) depth--;
            else if (depth == 0 && (emit_shared_text_is(x, ",") || emit_shared_text_is(x, ")"))) {
                if (j > start && !(j == start + 1 && emit_shared_text_is(emit_shared_tok(m, start), "void"))) {
                    if (count == 16) break;
                    pf[++count] = start;
                }
                start = j + 1;
                if (emit_shared_text_is(x, ")")) break;
            }
        }
        if (count != argc || k > count) continue;
        if (!emit_shared_text_is(emit_shared_tok(m, pf[k]), "type")) continue;
        KToken x = emit_shared_tok(m, pf[k] + 1);
        bool ptr = emit_shared_text_is(emit_shared_tok(m, n->name_first - 1), "*");
        KToken r = emit_shared_tok(m, n->name_first - 2);
        return ptr && r.len == x.len && memcmp(r.ptr, x.ptr, x.len) == 0;
    }
    return -1;
}





static unsigned emit_uses_selection_mask(const KAst *m, KToken name, size_t argc) {
    const KAstNode *mn = keel_buffer_KAstNode_ptr(&m->nodes, m->module);
    unsigned mask = 0;
    for (size_t i = 0; i < m->nodes.len && !mask; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&m->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end) continue;
        KToken t = emit_shared_tok(m, n->name_first);
        if (t.len != name.len || memcmp(t.ptr, name.ptr, t.len) != 0) continue;
        size_t open = n->name_first + 1;
        if (open >= n->end || !emit_shared_text_is(emit_shared_tok(m, open), "(")) continue;
        size_t pf[17], count = 0, depth = 0, start = open + 1;
        for (size_t j = open + 1; j < n->end; j++) {
            KToken x = emit_shared_tok(m, j);
            if (emit_shared_text_is(x, "(") || emit_shared_text_is(x, "[")) depth++;
            else if (depth > 0 && (emit_shared_text_is(x, ")") || emit_shared_text_is(x, "]"))) depth--;
            else if (depth == 0 && (emit_shared_text_is(x, ",") || emit_shared_text_is(x, ")"))) {
                if (j > start && count < 16) pf[++count] = start;
                start = j + 1;
                if (emit_shared_text_is(x, ")")) break;
            }
        }
        if (count != argc) continue;
        for (size_t k = 1; k <= count; k++) {
            if (!emit_shared_text_is(emit_shared_tok(m, pf[k]), "type")) continue;
            KToken x = emit_shared_tok(m, pf[k] + 1);
            for (size_t b = mn->type_first; b < mn->type_end; b++) {
                KToken y = emit_shared_tok(m, b);
                if (token_is_ident(y) && y.len == x.len && memcmp(y.ptr, x.ptr, x.len) == 0) mask |= 1u << k;
            }
        }
    }
    return mask;
}


static bool emit_uses_foreign_in(const KAst *ast, size_t a, size_t b) {
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->anchor >= a && is->anchor < b && emit_uses_foreign_island(ast, is)) return true;
    }
    return false;
}

bool emit_uses_handles_use(const KAst *ast, const KIsland *is) {
    Detail d;
    if (!emit_uses_foreign_island(ast, is) || !emit_common_detail_of(ast, is, &d)) return false;
    if (d.sym_len == 4 && memcmp(d.sym, "core", 4) == 0) return false;
    unsigned amp, tyk, dmk, deref;
    if (!emit_uses_marks_of3(&d, &amp, &tyk, &dmk, &deref)) return false;
    size_t end = emit_uses_span_end(ast, is->anchor, &d);
    if (end == NO_TOKEN) return false;
    if (is->kind != K_ISLAND_CALL) return amp == 0 && tyk == 0 && dmk == 0 && deref == 0;
    size_t first[17], last[17], argc;
    if (!emit_uses_call_args(ast, end, first, last, &argc)) return false;
    for (unsigned k = 1; k <= 16; k++) {
        if (((amp | tyk | dmk | deref) & (1u << k)) && k > argc) return false;
        const char *dp;
        size_t dl;
        if ((dmk & (1u << k)) && (last[k] != first[k] + 1 || !emit_common_array_dim0(ast, first[k], &dp, &dl, NULL))) return false;
        if (!(tyk & (1u << k))) continue;

        if (emit_uses_foreign_in(ast, first[k], last[k])) return false;
        size_t name;
        const KAst *m = emit_uses_callee_module(ast, is->anchor, end, &name);
        if (!m || emit_uses_returns_type_pointer(m, emit_shared_tok(ast, name), argc, k) < 0) return false;
    }
    return true;
}



bool emit_uses_handles_implicit_init(const KAst *ast, const KIsland *is) {
    if (is->kind != K_ISLAND_IMPLICIT_INIT || is->anchor + 1 >= ast->tokens.len) return false;
    KToken next = emit_shared_tok(ast, is->anchor + 1);
    return emit_shared_text_is(next, ";") || emit_shared_text_is(next, ",");
}



bool emit_uses_handles_ref(const KAst *ast, const KIsland *is) {
    return is->kind == K_ISLAND_REF && is->anchor + 1 < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, is->anchor), "ref");
}



static bool emit_uses_reaches(const KAst *ast, const KIsland *is, size_t a, size_t b) {
    size_t at = emit_shared_tok_off(ast, is->anchor);
    if (at >= b) return false;
    if (at >= a) return true;
    if (is->kind != K_ISLAND_CALL) return false;
    size_t depth = 0;
    for (size_t i = is->anchor; i < ast->tokens.len && emit_shared_tok_off(ast, i) < a; i++) {
        KToken t = emit_shared_tok(ast, i);
        if (t.len != 1) continue;
        char c = t.ptr[0];
        if (c == '(' || c == '[' || c == '{') depth++;
        else if (c == ')' || c == ']' || c == '}') { if (depth-- == 0) return false; }
        else if (c == ';' && depth == 0) return false;
    }
    return true;
}

void emit_uses_edits_uses(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const char *align = e->opt.c23 ? "alignof(" : "_Alignof(";
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->anchor < n->first || is->anchor >= n->end) continue;
        if (emit_parallels_parallel_interrupted(e, is, a, b, ed, cnt)) continue;
        if (emit_uses_handles_implicit_init(ast, is)) {
            size_t at = emit_shared_tok_end(ast, is->anchor);
            if (at > a && at <= b)
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = " = {0}", .text_len = 6 });
            continue;
        }
        if (emit_uses_handles_ref(ast, is)) {
            size_t at = emit_shared_tok_off(ast, is->anchor), to = emit_shared_tok_off(ast, is->anchor + 1);
            if (at >= a && at < b)
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = to - at });
            continue;
        }
        if (!emit_uses_reaches(ast, is, a, b)) continue;
        if (!emit_uses_handles_use(ast, is)) {

            Detail o;
            unsigned amp, tyk, dmk, deref;
            size_t f[17], l[17], n_args, end;
            if (is->kind != K_ISLAND_CALL || emit_uses_foreign_island(ast, is) || !emit_common_detail_of(ast, is, &o) ||
                !emit_uses_marks_of3(&o, &amp, &tyk, &dmk, &deref) || dmk || (amp | deref) == 0 ||
                (end = emit_uses_span_end(ast, is->anchor, &o)) == NO_TOKEN || !emit_uses_call_args(ast, end, f, l, &n_args)) continue;
            for (size_t k = 1; k <= n_args; k++) {
                size_t p = emit_shared_tok_off(ast, f[k]);
                if ((amp & (1u << k)) && p >= a && p < b)
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "&", .text_len = 1 });
                if ((deref & (1u << k)) && p >= a && p < b)
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "*", .text_len = 1 });
            }
            continue;
        }
        Detail d;
        emit_common_detail_of(ast, is, &d);
        if (is->kind == K_ISLAND_TYPE && emit_common_own_declaration(e, d.sym, d.sym_len)) continue;
        size_t end = emit_uses_span_end(ast, is->anchor, &d);
        size_t at = emit_shared_tok_off(ast, is->anchor);
        unsigned amp = 0, tyk = 0, dmk = 0, deref = 0;
        size_t first[17], last[17], argc = 0;
        unsigned sel = 0;
        if (is->kind == K_ISLAND_CALL) {
            emit_uses_marks_of3(&d, &amp, &tyk, &dmk, &deref);
            emit_uses_call_args(ast, end, first, last, &argc);
            size_t name;
            const KAst *m = emit_uses_callee_module(ast, is->anchor, end, &name);
            if (m && m != ast) sel = emit_uses_selection_mask(m, emit_shared_tok(ast, name), argc);
        }
        if (at >= a && at < b) {

            emit_shared_drop_edits_within(ed, cnt, at, emit_shared_tok_end(ast, end - 1));

            for (size_t k = 1; k <= argc; k++) {
                if (!(tyk & (1u << k))) continue;
                size_t name;
                const KAst *m = emit_uses_callee_module(ast, is->anchor, end, &name);
                if (m && emit_uses_returns_type_pointer(m, emit_shared_tok(ast, name), argc, k) == 1) {
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = "(", .text_len = 1 });
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TOKS, .at = at, .skip = 0, .tok_a = first[k], .tok_b = last[k] });
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = " *)", .text_len = 3 });
                }
            }
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok_end(ast, end - 1) - at,
                .text = d.sym, .text_len = d.sym_len });
        }
        for (size_t k = 1; k <= argc; k++) {
            size_t p = emit_shared_tok_off(ast, first[k]), q = emit_shared_tok_end(ast, last[k] - 1);
            if (p < a || p >= b) continue;
            if (sel & (1u << k)) {

                size_t from = p, to = k < argc ? emit_shared_tok_off(ast, first[k + 1]) : q;
                if (k == argc && k > 1) from = emit_shared_tok_end(ast, last[k - 1] - 1);
                if (to > b) { e->ok = false; return; }
                emit_shared_drop_edits(ed, cnt, from, to);
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = from, .skip = to - from });
                continue;
            }
            if (amp & (1u << k))
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "&", .text_len = 1 });
            if (deref & (1u << k))
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "*", .text_len = 1 });
            if (dmk & (1u << k)) {

                const char *dp;
                size_t dl;
                bool bound;
                if (!emit_common_array_dim0(ast, first[k], &dp, &dl, &bound) || q > b) {
                    emit_shared_refuse(e, first[k], "an `array` dimension that is not a number or a binder");
                    return;
                }
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = ", ", .text_len = 2 });
                if (bound) emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = "keel__", .text_len = 6 });
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = dp, .text_len = dl });
            }
            if (tyk & (1u << k)) {

                if (q > b) { e->ok = false; return; }
                emit_shared_drop_edits(ed, cnt, p, q);
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "sizeof(", .text_len = 7 });
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TOKS, .at = p, .skip = q - p, .tok_a = first[k], .tok_b = last[k] });
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = "), ", .text_len = 3 });
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = align, .text_len = strlen(align) });
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TOKS, .at = q, .skip = 0, .tok_a = first[k], .tok_b = last[k] });
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = ")", .text_len = 1 });
            }
        }
    }

    if (!e->opt.c23)
        for (size_t i = emit_shared_first_tok_from(ast, n->first, n->end, a); i < n->end && e->ok; i++) {
            KToken t = emit_shared_tok(ast, i);
            size_t at = emit_shared_tok_off(ast, i);
            if (at >= b) break;
            bool taken = false;
            for (size_t k = 0; k < *cnt; k++) if (ed[k].at == at && ed[k].skip > t.len) taken = true;
            if (taken) continue;
            if (emit_shared_text_is(t, "alignof"))
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = t.len, .text = "_Alignof", .text_len = 8 });
            else if (emit_shared_text_is(t, "alignas"))
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = t.len, .text = "_Alignas", .text_len = 8 });
        }
    emit_shared_sort_edits(ed, 0, *cnt);
}






int emit_uses_range_use(const KAst *ast, size_t i, KRangeUse *r) {
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor != i || (is->kind != K_ISLAND_TYPE && is->kind != K_ISLAND_NAME && is->kind != K_ISLAND_CALL)) continue;
        Detail d;
        if (!emit_common_detail_of(ast, is, &d)) continue;
        bool foreign = emit_uses_handles_use(ast, is);
        if (!foreign && (is->kind != K_ISLAND_CALL || emit_uses_foreign_island(ast, is))) continue;
        unsigned amp, tyk, dmk, deref;
        if (!emit_uses_marks_of3(&d, &amp, &tyk, &dmk, &deref)) return -1;
        if (tyk || dmk) return -1;
        size_t end = emit_uses_span_end(ast, is->anchor, &d);
        if (end == NO_TOKEN) return -1;
        *r = (KRangeUse){ .sym = foreign ? d.sym : NULL, .sym_len = foreign ? d.sym_len : 0, .end = end };
        if (is->kind == K_ISLAND_CALL && (amp | deref)) {
            size_t first[17], last[17], argc;
            if (!emit_uses_call_args(ast, end, first, last, &argc)) return -1;
            for (size_t a = 1; a <= argc; a++) {
                if (amp & (1u << a)) r->amp[r->namp++] = first[a];
                if (deref & (1u << a)) r->star[r->nstar++] = first[a];
            }
        }
        return 1;
    }
    return 0;
}






static bool emit_uses_sibling_type(const Emit *e, const KIsland *is) {
    if (!e->inst || e->inst->proto_fn.len) return false;
    KToken t = emit_shared_tok(e->ast, is->anchor);
    if (t.len == e->inst->modifier.len && memcmp(t.ptr, e->inst->modifier.ptr, t.len) == 0) return false;
    return emit_generic_names_modifier(e->ast, t);
}





void emit_uses_h_forward_decls(Emit *e) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->nodes.len && e->ok; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_FUNCTION || !n->is_public || n->body_first == NO_TOKEN || n->body_first < 1 || emit_decls_skip(e, n)) continue;
        for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
            const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
            if (is->kind != K_ISLAND_TYPE || is->anchor < n->first || is->anchor >= n->body_first - 1) continue;
            if (!emit_uses_handles_use(ast, is)) continue;
            Detail d;
            emit_common_detail_of(ast, is, &d);
            size_t end = emit_uses_span_end(ast, is->anchor, &d);
            if (end >= ast->tokens.len || !emit_shared_text_is(emit_shared_tok(ast, end), "*")) continue;
            if (emit_use_paths_sym_is_tags_named(ast, d.sym, d.sym_len, d.left, d.left_len)) continue;
            if (emit_use_paths_own_instance(e, d.sym, d.sym_len) || emit_uses_sibling_type(e, is)) continue;
            char own[NAME_CAP], hp[NAME_CAP];
            size_t ol = emit_use_paths_own_type_path(e, own, sizeof own);
            size_t hl = ol ? emit_uses_header_of_use(ast, is, &d, ".type.h", hp, sizeof hp) : 0;
            if (ol && hl == ol && memcmp(hp, own, ol) == 0) continue;

            bool seen = false;
            for (size_t j = 0; j < i && !seen; j++) {
                const KIsland *o = keel_buffer_KIsland_ptr(&ast->islands, j);
                Detail od;
                if (o->kind != K_ISLAND_TYPE || !emit_uses_handles_use(ast, o) || !emit_common_detail_of(ast, o, &od)) continue;
                size_t oe = emit_uses_span_end(ast, o->anchor, &od);
                if (oe >= ast->tokens.len || !emit_shared_text_is(emit_shared_tok(ast, oe), "*")) continue;
                const KAstNode *on = NULL;
                for (size_t q = 0; q < ast->nodes.len; q++) {
                    const KAstNode *x = keel_buffer_KAstNode_ptr(&ast->nodes, q);
                    if (x->kind == K_AST_FUNCTION && x->is_public && x->body_first != NO_TOKEN &&
                        o->anchor >= x->first && o->anchor < x->body_first - 1) on = x;
                }
                seen = on && od.sym_len == d.sym_len && memcmp(od.sym, d.sym, d.sym_len) == 0;
            }
            if (seen) continue;
            emit_writer_raw(&e->w, (keel_slice_char){ 15, (char *)"typedef struct " });
            emit_writer_raw(&e->w, (keel_slice_char){ d.sym_len, (char *)d.sym });
            emit_writer_raw(&e->w, (keel_slice_char){ 1, (char *)" " });
            emit_writer_raw(&e->w, (keel_slice_char){ d.sym_len, (char *)d.sym });
            emit_writer_raw(&e->w, (keel_slice_char){ 2, (char *)";\n" });
        }
    }
}


static bool emit_uses_is_aggregate(const char *t, size_t len) {
    return (len > 7 && memcmp(t, "struct ", 7) == 0) || (len > 6 && memcmp(t, "union ", 6) == 0);
}












static bool emit_uses_field_node(const Emit *e, const KAstNode *n) {
    if (!e->inst) return n->kind == K_AST_TYPE && !emit_decls_skip(e, n);
    return (n->kind == K_AST_TYPE || n->kind == K_AST_MODIFIER) && !emit_shared_is_extent(e->ast, n) &&
           emit_generic_generic_out(e->ast, n) && !emit_generic_other_modifier(e, n);
}



static size_t emit_uses_ahead_of(const Emit *e, const Detail *d, char *out, size_t cap) {
    size_t n = emit_use_paths_declared_ahead(e->ast, d->sym, d->sym_len, out, cap);
    return n || !e->inst || !e->inst->user ? n : emit_use_paths_declared_ahead(e->inst->user, d->sym, d->sym_len, out, cap);
}



static bool emit_uses_written_by_instance(const Emit *e, const KIsland *is, const Detail *d) {
    if (!e->inst) return false;
    if (emit_use_paths_own_instance(e, d->sym, d->sym_len) || emit_generic_names_modifier(e->ast, emit_shared_tok(e->ast, is->anchor))) return true;
    for (size_t k = 0; k < e->inst->argc; k++)
        if (e->inst->arg[k].len == d->sym_len && memcmp(e->inst->arg[k].ptr, d->sym, d->sym_len) == 0) return emit_instances_binder_use(e, k) == 2;
    return false;
}



static bool emit_uses_in_parameters(const KAst *ast, const KAstNode *n, size_t at) {
    size_t depth = 0;
    for (size_t i = n->first; i < at; i++) {
        if (emit_shared_text_is(emit_shared_tok(ast, i), "(")) depth++;
        else if (emit_shared_text_is(emit_shared_tok(ast, i), ")") && depth) depth--;
    }
    return depth > 0;
}

static bool emit_uses_field_types(Emit *e, emit_uses_FieldTypes *f) {
    const KAst *ast = e->ast;
    f->s.n = 0;
    f->na = 0;
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind != K_ISLAND_TYPE || !emit_uses_handles_use(ast, is)) continue;
        bool field = false, parameter = false;
        for (size_t k = 0; k < ast->nodes.len && !field; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            field = is->anchor >= n->first && is->anchor < n->end && emit_uses_field_node(e, n);
            if (field) parameter = emit_uses_in_parameters(ast, n, is->anchor);
        }
        if (!field) continue;
        Detail d;
        emit_common_detail_of(ast, is, &d);
        if (emit_uses_written_by_instance(e, is, &d)) continue;
        size_t end = emit_uses_span_end(ast, is->anchor, &d);
        char path[NAME_CAP];
        if (parameter || (end < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, end), "*"))) {
            KToken before = is->anchor > 0 ? emit_shared_tok(ast, is->anchor - 1) : (KToken){0};
            if (emit_shared_text_is(before, "struct") || emit_shared_text_is(before, "union")) continue;
            if (emit_uses_ahead_of(e, &d, path, sizeof path)) {
                bool seen = false;
                for (size_t k = 0; k < f->na && !seen; k++) {
                    Detail o;
                    emit_common_detail_of(ast, keel_buffer_KIsland_ptr(&ast->islands, f->ahead[k]), &o);
                    seen = o.sym_len == d.sym_len && memcmp(o.sym, d.sym, d.sym_len) == 0;
                }
                if (seen) continue;
                if (f->na == MAX_INCLUDES) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
                f->ahead[f->na++] = i;
                continue;
            }
        }
        size_t pl = emit_uses_header_of_use(ast, is, &d, ".type.h", path, sizeof path);
        if (!pl && e->inst && e->inst->user) pl = emit_use_paths_header_of(e->inst->user, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (!pl) { e->ok = false; return false; }
        size_t before = f->s.n;
        if (!emit_use_paths_add_include(&f->s, path, pl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
        if (f->s.n > before) f->rank[f->s.n - 1] = emit_use_paths_import_rank(ast, d.sym, d.sym_len);
    }
    Includes *s = &f->s;
    size_t *rank = f->rank;
    for (size_t i = 1; i < s->n; i++)
        for (size_t j = i; j > 0 && rank[j - 1] > rank[j]; j--) {
            char t[NAME_CAP]; size_t tl = s->len[j], tr = rank[j];
            memcpy(t, s->path[j], tl); memcpy(s->path[j], s->path[j - 1], s->len[j - 1]); s->len[j] = s->len[j - 1]; rank[j] = rank[j - 1];
            memcpy(s->path[j - 1], t, tl); s->len[j - 1] = tl; rank[j - 1] = tr;
        }
    return e->ok;
}

static void emit_uses_write_ahead(Emit *e, const emit_uses_FieldTypes *f, size_t k) {
    Detail d;
    char name[NAME_CAP];
    emit_common_detail_of(e->ast, keel_buffer_KIsland_ptr(&e->ast->islands, f->ahead[k]), &d);
    size_t nl = emit_uses_ahead_of(e, &d, name, sizeof name);
    emit_writer_raw(&e->w, (keel_slice_char){ 8, (char *)"typedef " });
    emit_writer_raw(&e->w, (keel_slice_char){ nl, name });
    emit_writer_raw(&e->w, (keel_slice_char){ 1, (char *)" " });
    emit_writer_raw(&e->w, (keel_slice_char){ d.sym_len, (char *)d.sym });
    emit_writer_raw(&e->w, (keel_slice_char){ 2, (char *)";\n" });
}




static bool emit_uses_construction_includes(const KAst *ast, const KIsland *is, const char *self, size_t sl, Includes *s) {
    keel_slice_char sym = {0};
    char verb[NAME_CAP];
    if (is->kind == K_ISLAND_INDEX || is->kind == K_ISLAND_RANGE_INDEX) {
        Detail d;
        if (emit_common_detail_of(ast, is, &d)) sym = (keel_slice_char){ d.sym_len, (char *)d.sym };
    } else if (is->kind == K_ISLAND_FOREACH || is->kind == K_ISLAND_WALK) {
        const KTraversal *t = keel_buffer_KTraversal_ptr(&ast->traversals, is->trav);
        if (t->container != K_TRAV_TYPED) return true;
        sym = (keel_slice_char){ t->verbs_len, (char *)k_text_at(&ast->island_text, t->verbs) };

        if (t->chain) {
            if (sym.len + 1 > sizeof verb) return true;
            memcpy(verb, sym.ptr, sym.len);
            verb[sym.len] = '_';
            sym = (keel_slice_char){ sym.len + 1, verb };
        }
    }
    if (!sym.len || (sym.len == 4 && memcmp(sym.ptr, "core", 4) == 0)) return true;
    char path[NAME_CAP];
    size_t pl = emit_use_paths_header_of(ast, sym.ptr, sym.len, ".h", path, sizeof path);
    if (!pl || (self && pl == sl && memcmp(path, self, pl) == 0)) return true;
    return emit_use_paths_add_include(s, path, pl);
}


static bool emit_uses_body_in_h(const Emit *e, const KAstNode *n) {
    bool proto_instance = e->inst && e->inst->proto_fn.len;
    return n->kind == K_AST_FUNCTION && n->is_public && (n->is_inline || proto_instance) && n->body_first != NO_TOKEN &&
           !emit_decls_skip(e, n);
}



static bool emit_uses_body_calls(Emit *e, Includes *s) {
    const KAst *ast = e->ast;
    char self[NAME_CAP];
    size_t sl = e->inst ? emit_mangle_instance_path(e->inst->module, k_emit_unit(e->inst), ".h", (keel_slice_char){ sizeof self, self })
                        : emit_mangle_path(e->module, ".h", (keel_slice_char){ sizeof self, self });
    s->n = 0;
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        Detail d;



        bool proto_instance = e->inst && e->inst->proto_fn.len;
        bool body = false;
        for (size_t k = 0; k < ast->nodes.len && !body; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            body = is->anchor >= n->body_first && is->anchor < n->end && emit_uses_body_in_h(e, n);
        }
        if (!body) continue;
        if (!emit_uses_construction_includes(ast, is, self, sl, s)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
        if (is->kind != K_ISLAND_CALL || !(proto_instance || emit_uses_handles_use(ast, is)) || !emit_common_detail_of(ast, is, &d)) continue;



        bool own;
        if (proto_instance) {
            keel_slice_char u = e->inst->symbol;
            own = d.sym_len == u.len ? memcmp(d.sym, u.ptr, u.len) == 0
                : d.sym_len > u.len && memcmp(d.sym, u.ptr, u.len) == 0 && d.sym[u.len] == '_';
        } else own = emit_use_paths_own_instance(e, d.sym, d.sym_len);
        if (own) continue;
        char path[NAME_CAP];
        size_t pl = emit_uses_header_of_use(ast, is, &d, ".h", path, sizeof path);
        if (!pl || (pl == sl && memcmp(path, self, pl) == 0)) continue;
        if (!emit_use_paths_add_include(s, path, pl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
    }
    emit_uses_sort_includes(s);
    return e->ok;
}




static bool emit_uses_body_types(Emit *e, Includes *s, size_t *rank) {
    const KAst *ast = e->ast;
    bool any = false;
    for (size_t k = 0; k < ast->nodes.len && !any; k++) any = emit_uses_body_in_h(e, keel_buffer_KAstNode_ptr(&ast->nodes, k));
    if (!any) return true;
    Includes calls;
    bool called_read = false;
    emit_uses_FieldTypes f = { .na = 0 };
    if (!(e->inst && e->inst->proto_fn.len) && !emit_uses_field_types(e, &f)) return false;
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind != K_ISLAND_TYPE || !emit_uses_handles_use(ast, is)) continue;
        bool reached = false;
        for (size_t k = 0; k < f.na && !reached; k++) reached = f.ahead[k] == i;
        for (size_t k = 0; k < ast->nodes.len && !reached; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            reached = is->anchor >= n->first && is->anchor < n->end && emit_uses_body_in_h(e, n);
        }
        if (!reached) continue;
        Detail d;
        char path[NAME_CAP];
        emit_common_detail_of(ast, is, &d);
        if (emit_use_paths_own_instance(e, d.sym, d.sym_len) || emit_uses_sibling_type(e, is)) continue;
        if (!called_read && !emit_uses_body_calls(e, &calls)) return false;
        called_read = true;
        size_t pl = emit_uses_header_of_use(ast, is, &d, ".h", path, sizeof path);
        bool called = false;
        for (size_t k = 0; k < calls.n && !called; k++) called = pl == calls.len[k] && memcmp(calls.path[k], path, pl) == 0;
        if (called) continue;
        pl = emit_use_paths_arg_header(e, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (pl == SIZE_MAX) continue;
        if (!pl) pl = emit_uses_header_of_use(ast, is, &d, ".type.h", path, sizeof path);
        if (!pl && e->inst && e->inst->user) pl = emit_use_paths_header_of(e->inst->user, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (!pl) continue;
        size_t before = s->n;
        if (!emit_use_paths_add_include(s, path, pl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
        if (s->n > before) rank[s->n - 1] = emit_use_paths_import_rank(ast, d.sym, d.sym_len);
    }
    return true;
}




void emit_uses_h_type_includes(Emit *e) {
    const KAst *ast = e->ast;
    Includes s = { .n = 0 };
    size_t rank[MAX_INCLUDES];
    char own[NAME_CAP];
    size_t ol = emit_use_paths_own_type_path(e, own, sizeof own);
    if (ol && !emit_use_paths_add_include(&s, own, ol)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    size_t first = s.n;
    if (e->inst && e->inst->proto_fn.len && !e->inst->proto_array) {



        char cp[NAME_CAP];
        size_t cl = emit_use_paths_header_of(ast, e->inst->proto_concrete.ptr, e->inst->proto_concrete.len, ".type.h", cp, sizeof cp);
        if (cl) {
            if (!emit_use_paths_add_include(&s, cp, cl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
            rank[s.n - 1] = 0;
        }
    }
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind != K_ISLAND_TYPE || !emit_uses_handles_use(ast, is)) continue;
        bool sig = false;
        for (size_t k = 0; k < ast->nodes.len && !sig; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            sig = n->kind == K_AST_FUNCTION && n->is_public && n->body_first != NO_TOKEN && n->body_first >= 1 &&
                  is->anchor >= n->first && is->anchor < n->body_first - 1 && !emit_decls_skip(e, n);
        }
        if (!sig) continue;
        Detail d;
        emit_common_detail_of(ast, is, &d);
        size_t end = emit_uses_span_end(ast, is->anchor, &d);
        if (end < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, end), "*") && !emit_uses_sibling_type(e, is) &&
            !emit_use_paths_sym_is_tags_named(ast, d.sym, d.sym_len, d.left, d.left_len)) continue;
        if (emit_use_paths_own_instance(e, d.sym, d.sym_len)) continue;
        char path[NAME_CAP];
        size_t pl = emit_use_paths_arg_header(e, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (pl == SIZE_MAX) continue;
        if (!pl && e->inst && e->inst->user) pl = emit_use_paths_header_of_instance(e->inst->user, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (!pl) pl = emit_uses_header_of_use(ast, is, &d, ".type.h", path, sizeof path);
        if (!pl && emit_use_paths_plain_arg(e, d.sym, d.sym_len)) continue;
        if (!pl) { e->ok = false; return; }
        size_t before = s.n;
        if (!emit_use_paths_add_include(&s, path, pl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
        if (s.n > before) rank[s.n - 1] = emit_use_paths_import_rank(ast, d.sym, d.sym_len);
    }


    for (size_t k = 0; e->inst && e->inst->user && !e->inst->proto_fn.len && k < ast->nodes.len && e->ok; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (emit_decls_skip(e, n)) continue;
        bool ext_decl = n->kind == K_AST_TYPE && emit_shared_is_extent(ast, n);
        bool signature = n->kind == K_AST_FUNCTION && n->is_public && n->body_first != NO_TOKEN && n->body_first > 0;
        if (!ext_decl && !signature) continue;
        size_t end = ext_decl ? n->end : n->body_first - 1;
        for (size_t j = n->first; j < end && e->ok; j++) {
            keel_slice_char arg;
            KToken t = emit_shared_tok(ast, j);
            bool member = j > 0 && (emit_shared_text_is(emit_shared_tok(ast, j - 1), ".") || emit_shared_text_is(emit_shared_tok(ast, j - 1), "->"));
            if (member || !token_is_ident(t) || !emit_instances_binder_arg(e, t, &arg)) continue;
            if (ext_decl ? !emit_extents_extent_column_uses(ast, n, t) : emit_shared_text_is(emit_shared_tok(ast, j + 1), "*")) continue;
            char path[NAME_CAP];

            size_t pl = emit_use_paths_arg_header(e, arg.ptr, arg.len, ".type.h", path, sizeof path);
            arg = emit_instances_unqualified(arg);
            if (!pl) pl = emit_use_paths_header_of(e->inst->user, arg.ptr, arg.len, ".type.h", path, sizeof path);
            if (!pl || pl == SIZE_MAX) continue;
            size_t before = s.n;
            if (!emit_use_paths_add_include(&s, path, pl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
            if (s.n > before) rank[s.n - 1] = (size_t)-1;
        }
    }


    for (size_t k = 0; e->inst && e->inst->user && !e->inst->unit_len && !e->inst->proto_fn.len && k < e->inst->argc && e->ok; k++) {
        if (e->inst->arg_module[k].len) continue;
        keel_slice_char arg = emit_instances_unqualified(e->inst->arg_spell[k].len ? e->inst->arg_spell[k] : e->inst->arg[k]);
        char path[NAME_CAP];
        size_t al = emit_use_paths_declared_ahead(e->inst->user, arg.ptr, arg.len, path, sizeof path);
        if (!emit_uses_is_aggregate(path, al)) continue;
        size_t pl = emit_use_paths_header_of(e->inst->user, arg.ptr, arg.len, ".type.h", path, sizeof path);
        size_t before = s.n;
        if (pl && !emit_use_paths_add_include(&s, path, pl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
        if (s.n > before) rank[s.n - 1] = (size_t)-1;
    }
    if (!emit_uses_body_types(e, &s, rank)) return;

    for (size_t i = first + 1; i < s.n; i++)
        for (size_t j = i; j > first && rank[j - 1] > rank[j]; j--) {
            char t[NAME_CAP]; size_t tl = s.len[j], tr = rank[j];
            memcpy(t, s.path[j], tl); memcpy(s.path[j], s.path[j - 1], s.len[j - 1]); s.len[j] = s.len[j - 1]; rank[j] = rank[j - 1];
            memcpy(s.path[j - 1], t, tl); s.len[j - 1] = tl; rank[j - 1] = tr;
        }
    for (size_t k = first; k < s.n; k++) emit_use_paths_raw_include(e, s.path[k], s.len[k]);
}



static bool emit_uses_in_unit(const Emit *e, const KIsland *is) {
    if (!e->inst) return true;
    for (size_t k = 0; k < e->ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && !n->is_inline && n->body_first != NO_TOKEN &&
            is->anchor >= n->body_first && is->anchor < n->end) return !emit_decls_skip(e, n);
    }
    return false;
}


void emit_uses_unit_includes(Emit *e, Includes *s, const char *self, size_t sl) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        Detail d;
        if (!emit_uses_in_unit(e, is)) continue;
        if (!emit_uses_construction_includes(ast, is, self, sl, s)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
        if (!emit_uses_handles_use(ast, is) || !emit_common_detail_of(ast, is, &d)) continue;
        if (e->inst && emit_use_paths_own_instance(e, d.sym, d.sym_len)) continue;
        char path[NAME_CAP];
        size_t pl = emit_uses_header_of_use(ast, is, &d, ".h", path, sizeof path);
        if (self && pl == sl && memcmp(path, self, pl) == 0) continue;
        if (pl && !emit_use_paths_add_include(s, path, pl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    }



    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        Detail d;
        unsigned amp, tyk, dmk, deref;
        if (is->kind != K_ISLAND_RANGE_INDEX || !emit_uses_in_unit(e, is) || !emit_common_detail_of(ast, is, &d)) continue;

        if (d.marks_len >= 5 && memcmp(d.marks, " core", 5) == 0 && (d.marks_len == 5 || d.marks[5] == ' ')) {
            d.marks += 5; d.marks_len -= 5;
        }
        if (!emit_uses_marks_of3(&d, &amp, &tyk, &dmk, &deref) || !dmk) continue;
        size_t n = d.sym_len;
        while (n > 0 && d.sym[n - 1] >= '0' && d.sym[n - 1] <= '9') n--;
        if (n < 9 || memcmp(d.sym + n - 9, "_as_slice", 9) != 0) continue;
        size_t stem = n - 9;
        char path[NAME_CAP];
        if (5 + stem + 2 > sizeof path) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return; }
        memcpy(path, "keel/", 5);
        memcpy(path + 5, d.sym, stem);
        memcpy(path + 5 + stem, ".h", 2);
        if (!emit_use_paths_add_include(s, path, 5 + stem + 2)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    }

    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (emit_uses_in_unit(e, is) && emit_parallels_handles_parallel(e, is) && !emit_use_paths_add_include(s, "keel/keel_parallel.h", 20)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    }
}


void emit_uses_sort_includes(Includes *s) {
    for (size_t i = 1; i < s->n; i++)
        for (size_t j = i; j > 0; j--) {
            size_t m = s->len[j - 1] < s->len[j] ? s->len[j - 1] : s->len[j];
            int c = memcmp(s->path[j - 1], s->path[j], m);
            if (c < 0 || (c == 0 && s->len[j - 1] <= s->len[j])) break;
            char t[NAME_CAP]; size_t tl = s->len[j];
            memcpy(t, s->path[j], tl); memcpy(s->path[j], s->path[j - 1], s->len[j - 1]); s->len[j] = s->len[j - 1];
            memcpy(s->path[j - 1], t, tl); s->len[j - 1] = tl;
        }
}


void emit_uses_use_includes(Emit *e) {
    const KAst *ast = e->ast;
    Includes s = { .n = 0 };
    char self[NAME_CAP];
    size_t sl = emit_mangle_path(e->module, ".h", (keel_slice_char){ sizeof self, self });
    emit_uses_unit_includes(e, &s, self, sl);
    if (!e->ok) return;

    for (size_t i = 0; i < ast->closure.len && e->ok; i++) {
        char path[NAME_CAP];
        size_t pl = emit_instances_placed_header(ast, i, path, sizeof path);
        if (pl == 0) continue;
        if (pl == SIZE_MAX) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return; }
        if (!emit_use_paths_add_include(&s, path, pl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    }
    emit_instances_placed_includes(e, &s);
    if (!e->ok) return;
    emit_uses_sort_includes(&s);
    for (size_t k = 0; k < s.n; k++) emit_use_paths_raw_include(e, s.path[k], s.len[k]);
}

bool emit_uses_h_body_includes(Emit *e) {
    Includes s;
    if (!emit_uses_body_calls(e, &s)) return false;
    for (size_t k = 0; k < s.n; k++) emit_use_paths_raw_include(e, s.path[k], s.len[k]);
    return s.n > 0;
}




bool emit_uses_type_h_includes(Emit *e) {
    emit_uses_FieldTypes f;
    if (!emit_uses_field_types(e, &f)) return false;
    for (size_t k = 0; k < f.s.n; k++) emit_use_paths_raw_include(e, f.s.path[k], f.s.len[k]);
    if (f.na) emit_writer_raw(&e->w, (keel_slice_char){ 1, (char *)"\n" });
    for (size_t k = 0; k < f.na; k++) emit_uses_write_ahead(e, &f, k);
    return f.na > 0;
}



void emit_uses_instance_field_types(Emit *e, int pass, bool *ahead) {
    emit_uses_FieldTypes f;
    if (e->inst->proto_fn.len || !emit_uses_field_types(e, &f)) return;
    for (size_t k = 0; pass == 0 && k < f.s.n; k++) emit_use_paths_raw_include(e, f.s.path[k], f.s.len[k]);
    for (size_t k = 0; pass == 1 && k < f.na; k++) {
        if (!*ahead) emit_writer_raw(&e->w, (keel_slice_char){ 1, (char *)"\n" });
        *ahead = true;
        emit_uses_write_ahead(e, &f, k);
    }
}






void emit_uses_instance_type_includes(Emit *e) {
    const KAst *ast = e->ast;
    Includes s = { .n = 0 };
    for (size_t i = 0; i < ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if ((n->kind != K_AST_TYPE && n->kind != K_AST_MODIFIER) ||
            !emit_generic_generic_out(ast, n) || emit_generic_other_modifier(e, n)) continue;
        for (size_t j = n->first; j < n->end && e->ok; j++) {
            char path[NAME_CAP];
            size_t pl = 0;
            keel_slice_char arg;
            KToken t = emit_shared_tok(ast, j);
            bool member = j > 0 && (emit_shared_text_is(emit_shared_tok(ast, j - 1), ".") || emit_shared_text_is(emit_shared_tok(ast, j - 1), "->"));
            if (!member && token_is_ident(t) && emit_instances_binder_arg(e, t, &arg)) {
                arg = emit_instances_unqualified(arg);
                if (e->inst->user) pl = emit_use_paths_header_of(e->inst->user, arg.ptr, arg.len, ".type.h", path, sizeof path);
            } else if (!(emit_shared_declared_at(e, j) && emit_generic_generic_out(ast, emit_shared_declared_at(e, j)))) {
                for (size_t q = 0; q < ast->islands.len && !pl; q++) {
                    const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, q);
                    Detail d;
                    if (is->kind != K_ISLAND_TYPE || is->anchor != j || !emit_uses_handles_use(ast, is) || !emit_common_detail_of(ast, is, &d)) continue;
                    pl = emit_uses_header_of_use(ast, is, &d, ".type.h", path, sizeof path);
                }
            }
            if (pl && pl != SIZE_MAX && !emit_use_paths_add_include(&s, path, pl)) { emit_shared_limit(e, K_EMIT_LIMIT_INCLUDES); return; }
        }
    }
    for (size_t k = 0; k < s.n; k++) emit_use_paths_raw_include(e, s.path[k], s.len[k]);
}
