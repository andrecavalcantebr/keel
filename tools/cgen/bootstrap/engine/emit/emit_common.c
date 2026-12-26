/* emit/emit_common.c — generated from emit/common.k by cgen, C11 profile. */
#include "emit/emit_common.h"
#include "emit/emit_generic.h"
#include "emit/emit_mangle.h"
#include "emit/emit_shared.h"
#line 1 "emit/common.k"




















bool emit_common_detail_of(const KAst *ast, const KIsland *is, Detail *d) {
    const char *t = k_text_at(&ast->island_text, is->text);
    size_t len = is->text_len, arrow = len;
    for (size_t k = 0; k + 3 <= len; k++)
        if (memcmp(t + k, "\xE2\x86\x92", 3) == 0) { arrow = k; break; }
    if (arrow == len || arrow == 0 || arrow + 4 > len) return false;
    size_t l = arrow;
    while (l > 0 && t[l - 1] == ' ') l--;
    if (is->kind == K_ISLAND_CALL) {
        size_t s = 0;
        while (s < l && t[s] != '/') s++;
        l = s;
    }
    d->left = t; d->left_len = l;
    size_t s = arrow + 3;
    while (s < len && t[s] == ' ') s++;
    size_t e = s;
    while (e < len && t[e] != ' ') e++;
    d->sym = t + s; d->sym_len = e - s;
    d->marks = t + e; d->marks_len = len - e;
    return d->sym_len > 0 && d->left_len > 0;
}




bool emit_common_const_declared(const KAst *ast, size_t from, size_t at) {
    size_t first = at, depth = 0;
    while (first > from) {
        KToken t = emit_shared_tok(ast, first - 1);
        if (emit_shared_text_is(t, ")") || emit_shared_text_is(t, "]")) depth++;
        else if (emit_shared_text_is(t, "(") || emit_shared_text_is(t, "[")) { if (!depth) break; depth--; }
        else if (!depth && (emit_shared_text_is(t, ";") || emit_shared_text_is(t, "{") || emit_shared_text_is(t, "}") ||
                            emit_shared_text_is(t, ",") || emit_shared_text_is(t, ":"))) break;
        first--;
    }
    for (; first < at; first++) {
        KToken t = emit_shared_tok(ast, first);
        if (emit_shared_text_is(t, "const")) return true;
        if (!emit_shared_text_is(t, "volatile") && !emit_shared_text_is(t, "static") && !emit_shared_text_is(t, "register")) return false;
    }
    return false;
}



bool emit_common_array_dim0(const KAst *ast, size_t tok, const char **p, size_t *len, bool *binder) {
    if (binder) *binder = false;
    KToken t = emit_shared_tok(ast, tok);


    const KIsland *best = NULL;
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind != K_ISLAND_ARRAY || is->anchor > tok || (best && is->anchor < best->anchor)) continue;
        const char *d = k_text_at(&ast->island_text, is->text);
        if (is->text_len < t.len + 3 || memcmp(d, t.ptr, t.len) != 0 || d[t.len] != ' ' || d[t.len + 1] != '[') continue;
        bool same_fn = true;
        for (size_t k = 0; k < ast->nodes.len && same_fn; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            if (n->kind == K_AST_FUNCTION && is->anchor >= n->first && is->anchor < n->end) same_fn = tok >= n->first && tok < n->end;
        }
        if (same_fn) best = is;
    }
    if (!best) return false;
    {
        const KIsland *is = best;
        const char *d = k_text_at(&ast->island_text, is->text);
        size_t s = t.len + 2, e = s;
        while (e < is->text_len && d[e] >= '0' && d[e] <= '9') e++;
        if (e == s) {


            size_t w = s;
            while (w < is->text_len && d[w] != ']' && d[w] != ',') w++;
            size_t n1 = w;
            while (n1 > s && d[n1 - 1] != ' ') n1--;
            if (w >= is->text_len || n1 == s || n1 == w) return false;
            *p = d + n1;
            *len = w - n1;
            if (binder) *binder = true;
            return true;
        }
        if (e < is->text_len && d[e] != ']' && d[e] != ',') {


            size_t depth = 0;
            while (e < is->text_len && (depth || (d[e] != ']' && d[e] != ','))) {
                if (d[e] == '(' || d[e] == '[') depth++;
                else if (d[e] == ')' || d[e] == ']') depth--;
                e++;
            }
        }
        if (e >= is->text_len || (d[e] != ']' && d[e] != ',')) return false;
        size_t stop = e;
        while (stop > s && d[stop - 1] == ' ') stop--;
        *p = d + s;
        *len = stop - s;
        return true;
    }
}




bool emit_common_own_declaration(const Emit *e, const char *sym, size_t len) {
    if (!e->inst) return false;
    for (size_t k = 0; k < e->ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, k);
        if ((n->kind != K_AST_TYPE && n->kind != K_AST_CONSTEXPR) || n->name_first >= n->name_end) continue;
        if (!emit_generic_generic_out(e->ast, n)) continue;
        KToken t = emit_shared_tok(e->ast, n->name_first);
        char m[NAME_CAP];
        size_t ml = emit_mangle_decl(e->module, (keel_slice_char){ t.len, (char *)t.ptr }, false, (keel_slice_char){ sizeof m, m });
        if (ml <= sizeof m && ml == len && memcmp(m, sym, len) == 0) return true;
    }
    return false;
}



bool emit_common_type_symbol(const KAst *ast, const char *spelled, size_t len, const char **sym, size_t *sym_len) {
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        Detail d;
        if (is->kind != K_ISLAND_TYPE || !emit_common_detail_of(ast, is, &d)) continue;
        if (d.left_len == len && memcmp(d.left, spelled, len) == 0) { *sym = d.sym; *sym_len = d.sym_len; return true; }
    }
    return false;
}



bool emit_common_type_island_at(const KAst *ast, size_t at, const char **sym, size_t *sym_len) {
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        Detail d;
        if (is->kind != K_ISLAND_TYPE || is->anchor != at || !emit_common_detail_of(ast, is, &d)) continue;
        *sym = d.sym; *sym_len = d.sym_len;
        return true;
    }
    return false;
}

bool emit_common_type_by_value(const KAst *ast, const char *sym, size_t len) {
    for (size_t c = 0; c < ast->closure.len; c++) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, c);
        if (k->kind != K_CLOSURE_INSTANCE || k->symbol_len != len || memcmp(k->symbol, sym, len) != 0 || !k->module || !k->module->ast) continue;
        const KAst *g = k->module->ast;
        for (size_t q = 0; q < g->nodes.len; q++) {
            const KAstNode *m = keel_buffer_KAstNode_ptr(&g->nodes, q);
            if (m->kind != K_AST_MODIFIER) continue;
            for (size_t j = m->name_first; j < m->end; j++)
                if (emit_shared_text_is(emit_shared_tok(g, j), "byref")) return false;
            return true;
        }
    }
    return false;
}
