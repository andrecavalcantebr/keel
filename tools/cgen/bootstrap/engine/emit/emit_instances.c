/* emit/emit_instances.c — generated from emit/instances.k by cgen, C11 profile. */
#include "emit/emit_instances.h"
#include "emit/emit_arrays.h"
#include "emit/emit_decls.h"
#include "emit/emit_generic.h"
#include "emit/emit_lines.h"
#include "emit/emit_mangle.h"
#include "emit/emit_roles.h"
#include "emit/emit_shared.h"
#include "emit/emit_supported.h"
#include "emit/emit_use_paths.h"
#include "emit/emit_uses.h"
#include "emit/emit_writer.h"
#line 1 "emit/instances.k"















































static bool emit_instances_same_text(KToken a, KToken b) { return a.len == b.len && memcmp(a.ptr, b.ptr, a.len) == 0; }

static bool emit_instances_same_slice(KToken t, keel_slice_char s) { return t.len == s.len && memcmp(t.ptr, s.ptr, s.len) == 0; }

static void emit_instances_raw(Emit *e, const char *s) { emit_writer_raw(&e->w, (keel_slice_char){ strlen(s), (char *)s }); }
static void emit_instances_raw_slice(Emit *e, keel_slice_char s) { emit_writer_raw(&e->w, s); }

static void emit_instances_put_slice(Emit *e, keel_slice_char s) { emit_shared_put_bytes(e, s.ptr, s.len); }


static size_t emit_instances_tags_count(const KAst *ast) {
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    size_t k = 0;
    for (size_t j = m->tags_first; j < m->tags_end; j++) {
        KToken x = emit_shared_tok(ast, j);
        if (token_is_ident(x) && !emit_shared_text_is(x, "tags")) k++;
    }
    return k;
}



bool emit_instances_binder_arg(const Emit *e, KToken t, keel_slice_char *arg);

keel_slice_char emit_instances_unqualified(keel_slice_char s) {
    for (;;) {
        if (s.len > 6 && memcmp(s.ptr, "const ", 6) == 0) { s.ptr += 6; s.len -= 6; continue; }
        if (s.len > 9 && memcmp(s.ptr, "volatile ", 9) == 0) { s.ptr += 9; s.len -= 9; continue; }
        return s;
    }
}
bool emit_instances_binder_arg(const Emit *e, KToken t, keel_slice_char *arg) {
    const KAst *ast = e->ast;
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);

    size_t first[3] = { m->dim_first, m->tags_first, m->type_first }, end[3] = { m->dim_end, m->tags_end, m->type_end };
    size_t k = 0;
    for (int r = 0; r < 3; r++) {
        if (r == 1) k = 0;
        for (size_t j = first[r]; j < end[r]; j++) {
            KToken x = emit_shared_tok(ast, j);
            if (!token_is_ident(x) || emit_shared_text_is(x, "dim") || emit_shared_text_is(x, "type") || emit_shared_text_is(x, "tags")) continue;
            if (emit_instances_same_text(x, t)) {
                if (r == 0) {
                    if (k >= e->inst->dimc) return false;
                    *arg = e->inst->dim[k];
                    return true;
                }
                if (k >= e->inst->argc) return false;
                *arg = e->inst->arg[k];

                if (e->inst->arg_spell[k].len) *arg = e->inst->arg_spell[k];
                return true;
            }
            k++;
        }
        if (r == 1) k = emit_instances_tags_count(ast);
    }
    return false;
}


static size_t emit_instances_binders(const KAst *ast, size_t first, size_t end) {
    size_t k = 0;
    for (size_t j = first; j < end; j++) {
        KToken x = emit_shared_tok(ast, j);
        if (token_is_ident(x) && !emit_shared_text_is(x, "dim") && !emit_shared_text_is(x, "type")) k++;
    }
    return k;
}




bool emit_instances_rank_suffix(const Emit *e, const KAstNode *fn, keel_slice_char *value) {
    const KAst *ast = e->ast;
    if (fn->kind != K_AST_FUNCTION || fn->name_first + 1 >= fn->end || !emit_shared_text_is(emit_shared_tok(ast, fn->name_first + 1), "(")) return false;
    size_t depth = 0, param = 0;
    for (size_t j = fn->name_first + 2; j + 3 < fn->end; j++) {
        KToken t = emit_shared_tok(ast, j);
        if (emit_shared_text_is(t, "(")) depth++;
        else if (emit_shared_text_is(t, ")")) { if (depth == 0) break; depth--; }
        else if (depth == 0 && emit_shared_text_is(t, ",")) param++;
        else if (param == 1 && emit_shared_text_is(t, "[") && emit_shared_text_is(emit_shared_tok(ast, j + 1), "static") &&
                 emit_shared_text_is(emit_shared_tok(ast, j + 3), "]")) {
            const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
            size_t k = 0;
            for (size_t b = m->dim_first; b < m->dim_end; b++) {
                KToken x = emit_shared_tok(ast, b);
                if (!token_is_ident(x) || emit_shared_text_is(x, "dim")) continue;
                if (emit_instances_same_text(x, emit_shared_tok(ast, j + 2))) {
                    if (k >= e->inst->dimc) return false;
                    *value = e->inst->dim[k];
                    return true;
                }
                k++;
            }
        }
    }
    return false;
}





bool emit_instances_verb_on_modifier(const Emit *e, const KAstNode *fn) {
    const KAst *ast = e->ast;
    if (!e->inst->unit_len) return true;
    if (fn->kind != K_AST_FUNCTION || fn->name_first + 1 >= fn->end || !emit_shared_text_is(emit_shared_tok(ast, fn->name_first + 1), "(")) return true;
    size_t depth = 0;
    bool head = true;
    for (size_t j = fn->name_first + 2; j < fn->end; j++) {
        KToken t = emit_shared_tok(ast, j);
        if (emit_shared_text_is(t, "(")) depth++;
        else if (emit_shared_text_is(t, ")")) { if (depth == 0) break; depth--; }
        else if (depth == 0 && emit_shared_text_is(t, ",")) head = true;
        else if (depth == 0 && head && !emit_shared_text_is(t, "const") && !emit_shared_text_is(t, "volatile")) {
            if (emit_instances_same_slice(t, e->inst->modifier)) return true;
            head = false;
        }
    }
    return false;
}


static keel_slice_char emit_instances_last_component(keel_slice_char m) {
    size_t last = m.len;
    while (last > 0 && m.ptr[last - 1] != '.') last--;
    return (keel_slice_char){ m.len - last, m.ptr + last };
}





static bool emit_instances_unit_typedef(const KAst *ast, const KAstNode *n, keel_slice_char m) {
    if (n->kind != K_AST_TYPE || n->name_first >= n->name_end) return false;
    KToken t = emit_shared_tok(ast, n->name_first);
    keel_slice_char last = emit_instances_last_component(m);
    return t.len == last.len && memcmp(t.ptr, last.ptr, t.len) == 0;
}

bool emit_instances_is_unit_typedef(const Emit *e, const KAstNode *d) {
    return e->inst && emit_instances_unit_typedef(e->ast, d, e->inst->module);
}

size_t emit_instances_unit_symbol(const KAst *user, const KClosure *c, char *buf, size_t cap) {
    if (!c->module || !c->module->ast || !c->modifier.len || !emit_generic_module_is_generic(c->module->ast)) return 0;
    const KAst *g = c->module->ast;
    keel_slice_char m = c->module->name;
    size_t last = m.len;
    while (last > 0 && m.ptr[last - 1] != '.') last--;
    if (m.len - last == c->modifier.len && memcmp(m.ptr + last, c->modifier.ptr, c->modifier.len) == 0) return 0;
    bool typedefs = false;
    for (size_t i = 0; i < g->nodes.len && !typedefs; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&g->nodes, i);
        typedefs = emit_instances_unit_typedef(g, n, m) && emit_generic_generic_out(g, n);
    }
    if (!typedefs) return 0;
    size_t n = emit_mangle_module_name(m, (keel_slice_char){ cap, buf });
    for (size_t k = 0; k < c->argc && n <= cap; k++) {
        if (n + 1 + c->arg_len[k] > cap) return 0;
        buf[n++] = '_';
        memcpy(buf + n, user->closure_text.ptr + c->arg_text[k], c->arg_len[k]);
        n += c->arg_len[k];
    }
    return n <= cap ? n : 0;
}

keel_slice_char emit_instances_closure_file_symbol(const KAst *user, const KClosure *c, char *buf, size_t cap) {
    size_t n = emit_instances_unit_symbol(user, c, buf, cap);
    return n ? (keel_slice_char){ n, buf } : (keel_slice_char){ c->symbol_len, (char *)c->symbol };
}



static void emit_instances_put_token(Emit *e, size_t i, bool fields) {
    const KAst *ast = e->ast;
    KToken t = emit_shared_tok(ast, i);
    bool member = i > 0 && (emit_shared_text_is(emit_shared_tok(ast, i - 1), ".") || emit_shared_text_is(emit_shared_tok(ast, i - 1), "->"));
    keel_slice_char arg;
    if (!member && token_is_ident(t)) {
        if (emit_instances_binder_arg(e, t, &arg)) { emit_instances_put_slice(e, arg); return; }
        if (emit_instances_same_slice(t, e->inst->modifier)) { emit_instances_put_slice(e, e->inst->symbol); return; }
        const KAstNode *d = emit_shared_declared_at(e, i);
        if (d && fields && d->kind != K_AST_TYPE && d->kind != K_AST_TAGS) d = NULL;
        if (d) {
            if (emit_generic_generic_out(ast, d) && emit_instances_is_unit_typedef(e, d)) {
                emit_instances_put_slice(e, k_emit_unit(e->inst));
            } else if (emit_generic_generic_out(ast, d)) {
                emit_instances_put_slice(e, d->kind == K_AST_FUNCTION && !emit_instances_verb_on_modifier(e, d) ? k_emit_unit(e->inst) : e->inst->symbol);
                emit_shared_put_bytes(e, "_", 1);
                emit_shared_put_bytes(e, t.ptr, t.len);
                keel_slice_char rank;
                if (emit_instances_rank_suffix(e, d, &rank)) { emit_shared_put_bytes(e, "_", 1); emit_instances_put_slice(e, rank); }
            } else {
                emit_shared_put_mangled(e, d->name_first, d->kind == K_AST_TYPE || d->kind == K_AST_TAGS);
            }
            return;
        }
    }
    emit_shared_put_bytes(e, t.ptr, t.len);
}





static void emit_instances_put_gap(Emit *e, size_t g0, size_t g1) {
    const char *s = e->ast->source.ptr;
    size_t p = g0;
    while (p < g1 && e->ok) {
        if (s[p] == '/' && p + 1 < g1 && s[p + 1] == '/') {
            while (p < g1 && s[p] != '\n') p++;
        } else if (s[p] == '/' && p + 1 < g1 && s[p + 1] == '*') {
            size_t ce = p + 2;
            while (ce + 1 < g1 && !(s[ce] == '*' && s[ce + 1] == '/')) ce++;
            ce = ce + 2 <= g1 ? ce + 2 : g1;
            if (memchr(s + p, '\n', ce - p)) { e->ok = false; return; }
            p = ce;
        } else {
            emit_shared_put_bytes(e, s + p, 1);
            p++;
        }
    }
}





static void emit_instances_put_span(Emit *e, const KAstNode *n, size_t a, size_t b, bool vis_static, const Edit *ed, size_t ned) {
    bool fields = n->kind == K_AST_MODIFIER;
    const KAst *ast = e->ast;
    size_t pos = a;
    for (size_t i = n->first; i < n->end && e->ok; i++) {
        size_t off = emit_shared_tok_off(ast, i), end = emit_shared_tok_end(ast, i);
        if (end <= a) continue;
        if (off >= b) break;
        if (i == n->first && emit_shared_is_visibility(emit_shared_tok(ast, i))) {
            if (vis_static) { emit_instances_put_gap(e, pos, off); emit_shared_put_bytes(e, "static", 6); }
            else if (i + 1 < n->end) { pos = emit_shared_tok_off(ast, i + 1); continue; }
            pos = end;
            continue;
        }


        const KAstNode *own = emit_shared_declared_at(e, i);
        size_t x = own && emit_generic_generic_out(ast, own) ? ned : 0;
        while (x < ned && !(ed[x].at == off && (ed[x].kind == EDIT_TEXT || ed[x].kind == EDIT_DROP) && ed[x].skip > 0)) x++;
        if (x < ned) {
            emit_instances_put_gap(e, pos, off);
            if (ed[x].kind == EDIT_TEXT) emit_shared_put_bytes(e, ed[x].text, ed[x].text_len);
            pos = off + ed[x].skip;
            while (i + 1 < n->end && emit_shared_tok_off(ast, i + 1) < pos) i++;
            continue;
        }
        emit_instances_put_gap(e, pos, off);
        emit_instances_put_token(e, i, fields);
        pos = end;
    }
    if (e->ok && pos < b) emit_instances_put_gap(e, pos, b);
}

static bool emit_instances_one_line(const Emit *e, size_t a, size_t b) {
    return memchr(e->ast->source.ptr + a, '\n', b - a) == NULL;
}


static void emit_instances_flush(Emit *e, size_t ln) {
    if (e->ok && !emit_writer_at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    e->n = 0;
}


static void emit_instances_emit_modifier(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t open = n->first, close = n->end;
    while (open < n->end && !emit_shared_text_is(emit_shared_tok(ast, open), "{")) open++;
    while (close > open && !emit_shared_text_is(emit_shared_tok(ast, close - 1), "}")) close--;
    if (open >= n->end || close <= open + 1) { e->ok = false; return; }

    for (size_t j = n->name_first + 1; j < open; j++)
        if (!emit_shared_text_is(emit_shared_tok(ast, j), "byref")) { e->ok = false; return; }
    size_t a = emit_shared_tok_off(ast, open), b = emit_shared_tok_end(ast, close - 1);
    e->at_line = emit_shared_line_at(e, a);
    Edit ed[MAX_EDITS];
    size_t ned = 0;
    emit_uses_edits_uses(e, n, a, b, ed, &ned);
    emit_arrays_edits_struct_arrays(e, n, a, b, ed, &ned);
    emit_shared_sort_edits(ed, 0, ned);
    e->n = 0;
    emit_shared_put_bytes(e, "typedef struct ", 15);
    emit_instances_put_slice(e, e->inst->symbol);
    emit_shared_put_bytes(e, " ", 1);


    size_t from = a;
    for (size_t j = open + 1; j + 2 < close && e->ok; j++) {
        keel_slice_char arg;
        KToken t = emit_shared_tok(ast, j);
        if (!token_is_ident(t) || !emit_instances_binder_arg(e, t, &arg) || arg.len != 4 || memcmp(arg.ptr, "void", 4) != 0) continue;
        if (!token_is_ident(emit_shared_tok(ast, j + 1)) || !emit_shared_text_is(emit_shared_tok(ast, j + 2), ";")) continue;
        emit_instances_put_span(e, n, from, emit_shared_tok_off(ast, j), false, ed, ned);
        from = emit_shared_tok_off(ast, j + 3);
    }
    emit_instances_put_span(e, n, from, b, false, ed, ned);
    emit_shared_put_bytes(e, " ", 1);
    emit_instances_put_slice(e, e->inst->symbol);
    emit_shared_put_bytes(e, ";\n", 2);
    emit_instances_flush(e, emit_shared_line_at(e, emit_shared_first_off(e, n)));
}



static void emit_instances_emit_typedef(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t a = emit_shared_first_off(e, n), b = emit_shared_last_end(e, n);
    if (!emit_instances_one_line(e, a, b)) { e->ok = false; return; }
    Edit ed[MAX_EDITS];
    size_t ned = 0;
    emit_uses_edits_uses(e, n, a, b, ed, &ned);
    emit_arrays_edits_struct_arrays(e, n, a, b, ed, &ned);
    emit_shared_sort_edits(ed, 0, ned);
    e->n = 0;


    size_t s = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
    bool anonymous = s + 2 < n->end && emit_shared_text_is(emit_shared_tok(ast, s), "typedef") &&
                     (emit_shared_text_is(emit_shared_tok(ast, s + 1), "struct") || emit_shared_text_is(emit_shared_tok(ast, s + 1), "union")) && emit_shared_text_is(emit_shared_tok(ast, s + 2), "{") &&
                     n->name_first < n->name_end;
    if (anonymous) {
        size_t cut = emit_shared_tok_end(ast, s + 1);
        emit_instances_put_span(e, n, a, cut, false, ed, ned);
        emit_shared_put_bytes(e, " ", 1);
        emit_instances_put_token(e, n->name_first, false);
        emit_shared_put_bytes(e, " ", 1);
        emit_instances_put_span(e, n, emit_shared_tok_off(ast, s + 2), b, false, ed, ned);
    } else {
        emit_instances_put_span(e, n, a, b, false, ed, ned);
    }
    emit_shared_put_bytes(e, "\n", 1);
    emit_instances_flush(e, emit_shared_line_at(e, a));
}




static void emit_instances_emit_constexpr(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t a = emit_shared_first_off(e, n), b = emit_shared_last_end(e, n);
    if (!emit_instances_one_line(e, a, b)) { e->ok = false; return; }
    e->n = 0;
    if (e->opt.c23) {
        emit_instances_put_span(e, n, a, b, false, NULL, 0);
        emit_shared_put_bytes(e, "\n", 1);
        emit_instances_flush(e, emit_shared_line_at(e, a));
        return;
    }
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0) + 1;
    size_t ts = emit_shared_tok_off(ast, k), te = emit_shared_tok_off(ast, n->name_first);
    while (te > ts && (ast->source.ptr[te - 1] == ' ' || ast->source.ptr[te - 1] == '\t')) te--;
    bool paren = n->end - 2 > n->name_first + 2;
    size_t ia = emit_shared_tok_off(ast, n->name_first + 2), ib = emit_shared_tok_end(ast, n->end - 2);
    size_t ln = emit_shared_line_at(e, a);
    emit_shared_put_bytes(e, "#define ", 8);
    emit_instances_put_token(e, n->name_first, false);
    emit_shared_put_bytes(e, " ((", 3);
    emit_shared_put_bytes(e, ast->source.ptr + ts, te - ts);
    emit_shared_put_bytes(e, ")", 1);
    if (paren) emit_shared_put_bytes(e, "(", 1);
    emit_instances_put_span(e, n, ia, ib, false, NULL, 0);
    if (paren) emit_shared_put_bytes(e, ")", 1);
    emit_shared_put_bytes(e, ")\n", 2);
    emit_instances_flush(e, ln);
    emit_shared_put_bytes(e, "static const ", 13);
    emit_shared_put_bytes(e, ast->source.ptr + ts, te - ts);
    emit_shared_put_bytes(e, " ", 1);
    emit_instances_put_token(e, n->name_first, false);
    emit_shared_put_bytes(e, "__chk = ", 8);
    if (paren) emit_shared_put_bytes(e, "(", 1);
    emit_instances_put_span(e, n, ia, ib, false, NULL, 0);
    if (paren) emit_shared_put_bytes(e, ")", 1);
    emit_shared_put_bytes(e, "; _Static_assert(sizeof(", 24);
    emit_instances_put_token(e, n->name_first, false);
    emit_shared_put_bytes(e, "__chk) > 0, \"constexpr\");\n", 26);
    emit_instances_flush(e, ln);
}






static bool emit_instances_is_static_assert(const KAst *ast, const KAstNode *n) {
    return n->kind == K_AST_OPAQUE && n->first < n->end && emit_shared_text_is(emit_shared_tok(ast, n->first), "static_assert");
}

static bool emit_instances_type_h_node(const KAst *ast, const KAstNode *n) {
    return emit_generic_generic_out(ast, n) && (n->kind == K_AST_TYPE || n->kind == K_AST_CONSTEXPR || emit_instances_is_static_assert(ast, n));
}



static bool emit_instances_shares_earlier_span(const KAst *ast, const KAstNode *n) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (d == n) return false;
        if (d->first == n->first) return true;
    }
    return false;
}

static bool emit_instances_is_function_with_body(const Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    return n->kind == K_AST_FUNCTION && n->body_first != (size_t)-1 && n->body_first >= 2 &&
           emit_shared_text_is(emit_shared_tok(ast, n->body_first - 1), "{") && emit_shared_text_is(emit_shared_tok(ast, n->body_first - 2), ")");
}


static bool emit_instances_carried(const Emit *e, const KAstNode *n) {
    if (n->kind == K_AST_MODIFIER || n->kind == K_AST_TYPE || n->kind == K_AST_CONSTEXPR || emit_instances_is_static_assert(e->ast, n)) return true;
    return emit_instances_is_function_with_body(e, n) ||
           (n->kind == K_AST_FUNCTION && n->body_first == SIZE_MAX);
}

static bool emit_instances_has_modifier(const KAst *ast) {
    for (size_t i = 0; i < ast->nodes.len; i++)
        if (keel_buffer_KAstNode_ptr(&ast->nodes, i)->kind == K_AST_MODIFIER) return true;
    return false;
}

static bool emit_instances_instance_supported(const Emit *e) {
    const KAst *ast = e->ast;
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    if (e->inst->argc > K_EMIT_INSTANCE_ARGS || e->inst->dimc > K_EMIT_INSTANCE_ARGS) return false;
    if (emit_instances_binders(ast, m->dim_first, m->dim_end) != e->inst->dimc ||
        emit_instances_tags_count(ast) + emit_instances_binders(ast, m->type_first, m->type_end) != e->inst->argc)
        return false;
    bool named = false;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->first >= n->end || !emit_generic_generic_out(ast, n) || emit_generic_other_modifier(e, n)) continue;
        if (!emit_instances_carried(e, n)) return false;



        if (n->kind != K_AST_MODIFIER && !emit_instances_is_static_assert(ast, n)) {
            const KAstNode *prev = i > 0 ? keel_buffer_KAstNode_ptr(&ast->nodes, i - 1) : NULL;
            if (!emit_supported_supported_declaration(e, n, prev)) return false;
        }
        if (n->kind == K_AST_MODIFIER) {
            if (!emit_instances_same_slice(emit_shared_tok(ast, n->name_first), e->inst->modifier)) return false;
            named = true;
        }
    }


    return named || (!emit_instances_has_modifier(ast) && !e->inst->modifier.len);
}



int emit_instances_binder_use(const Emit *e, size_t k);
int emit_instances_binder_use(const Emit *e, size_t k) {
    const KAst *ast = e->ast;
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    KToken name = {0};
    size_t q = 0;
    for (size_t j = m->type_first; j < m->type_end; j++) {
        KToken x = emit_shared_tok(ast, j);
        if (!token_is_ident(x) || emit_shared_text_is(x, "type")) continue;
        if (q++ == k) { name = x; break; }
    }
    if (!name.len) return 0;
    int use = 0;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        bool fields = n->kind == K_AST_MODIFIER || (emit_shared_is_extent(ast, n) && emit_generic_generic_out(ast, n));
        if (!fields || emit_generic_other_modifier(e, n)) continue;
        for (size_t j = n->name_first + 1; j < n->end; j++)
            if (emit_instances_same_text(emit_shared_tok(ast, j), name)) {
                if (j + 1 < n->end && emit_shared_text_is(emit_shared_tok(ast, j + 1), "*")) { if (use < 1) use = 1; }
                else use = 2;
            }
    }
    return use;
}


static keel_slice_char emit_instances_arg_type(const Emit *e, size_t k) {
    return emit_instances_unqualified(e->inst->arg_spell[k].len ? e->inst->arg_spell[k] : e->inst->arg[k]);
}


static keel_slice_char emit_instances_arg_name(const Emit *e, size_t k) {
    keel_slice_char s = emit_instances_arg_type(e, k);
    for (size_t i = 0; i < s.len; i++)
        if (s.ptr[i] == ' ') return (keel_slice_char){ s.len - i - 1, s.ptr + i + 1 };
    return s;
}






static bool emit_instances_arg_is_tag_ref(const Emit *e, size_t k) {
    keel_slice_char sp = emit_instances_arg_type(e, k);
    return (sp.len > 7 && memcmp(sp.ptr, "struct ", 7) == 0) ||
           (sp.len > 6 && memcmp(sp.ptr, "union ", 6) == 0) ||
           (sp.len > 5 && memcmp(sp.ptr, "enum ", 5) == 0);
}






static void emit_instances_sibling_refs(Emit *e, int pass, bool *ahead) {
    const KAst *ast = e->ast;
    if (!e->inst->modifier.len || e->inst->proto_fn.len) return;
    char own[NAME_CAP], me[NAME_CAP];
    size_t ol = emit_mangle_decl(e->inst->module, e->inst->modifier, true, (keel_slice_char){ sizeof own, own });
    if (ol > sizeof own || ol > e->inst->symbol.len) return;
    const KAstNode *m = NULL;
    for (size_t i = 0; i < ast->nodes.len && !m; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind == K_AST_MODIFIER && n->name_first < n->name_end && emit_instances_same_slice(emit_shared_tok(ast, n->name_first), e->inst->modifier)) m = n;
    }
    if (!m) return;
    keel_slice_char done[8];
    size_t ndone = 0;
    for (size_t j = m->name_end; j + 1 < m->end && e->ok; j++) {
        KToken t = emit_shared_tok(ast, j);
        if (!token_is_ident(t) || emit_instances_same_slice(t, e->inst->modifier)) continue;
        if (j > 0 && (emit_shared_text_is(emit_shared_tok(ast, j - 1), ".") || emit_shared_text_is(emit_shared_tok(ast, j - 1), "->"))) continue;
        bool pointer = emit_shared_text_is(emit_shared_tok(ast, j + 1), "*");
        if (!pointer && !token_is_ident(emit_shared_tok(ast, j + 1))) continue;
        bool sibling = false;
        for (size_t i = 0; i < ast->nodes.len && !sibling; i++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
            sibling = n->kind == K_AST_MODIFIER && n->name_first < n->name_end && emit_instances_same_text(emit_shared_tok(ast, n->name_first), t);
        }
        bool seen = false;
        for (size_t i = 0; i < ndone; i++) seen = seen || (done[i].len == t.len && memcmp(done[i].ptr, t.ptr, t.len) == 0);
        if (!sibling || seen || ndone == sizeof done / sizeof done[0]) continue;
        done[ndone++] = (keel_slice_char){ t.len, (char *)t.ptr };
        size_t nl = emit_mangle_decl(e->inst->module, (keel_slice_char){ t.len, (char *)t.ptr }, true, (keel_slice_char){ sizeof me, me });
        size_t rest = e->inst->symbol.len - ol;
        if (nl > sizeof me || nl + rest > sizeof me) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return; }
        memcpy(me + nl, e->inst->symbol.ptr + ol, rest);
        keel_slice_char sym = { nl + rest, me };
        if (pass == 0 && !pointer) {
            char path[NAME_CAP];
            size_t pl = emit_mangle_instance_path(e->inst->module, sym, ".type.h", (keel_slice_char){ sizeof path, path });
            if (pl > sizeof path) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return; }
            emit_instances_raw(e, "#include \""); emit_instances_raw_slice(e, (keel_slice_char){ pl, path }); emit_instances_raw(e, "\"\n");
        } else if (pass == 1 && pointer) {
            if (!*ahead) emit_instances_raw(e, "\n");
            *ahead = true;
            emit_instances_raw(e, "typedef struct "); emit_instances_raw_slice(e, sym); emit_instances_raw(e, " "); emit_instances_raw_slice(e, sym); emit_instances_raw(e, ";\n");
        }
    }
}

static void emit_instances_emit_type_header(Emit *e) {
    char path_buf[NAME_CAP], guard_buf[NAME_CAP];
    size_t pn = emit_mangle_instance_path(e->inst->module, k_emit_unit(e->inst), ".type.h", (keel_slice_char){ NAME_CAP, path_buf });
    if (pn > NAME_CAP) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return; }
    keel_slice_char path = { pn, path_buf };
    size_t gn = emit_mangle_guard(path, (keel_slice_char){ NAME_CAP, guard_buf });
    if (gn > NAME_CAP) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return; }
    keel_slice_char guard = { gn, guard_buf };

    emit_instances_raw(e, "/* ");
    emit_instances_raw_slice(e, path);
    emit_instances_raw(e, " " EM_DASH " generated from ");
    emit_instances_raw_slice(e, e->src_path);
    emit_instances_raw(e, e->opt.c23 ? " by cgen, C23 profile. */\n" : " by cgen, C11 profile. */\n");
    emit_instances_raw(e, "#ifndef "); emit_instances_raw_slice(e, guard);
    emit_instances_raw(e, "\n#define "); emit_instances_raw_slice(e, guard);
    emit_instances_raw(e, "\n\n");
    emit_instances_raw(e, "#include \"keel.type.h\"\n");


    if (e->inst->unit_len) emit_uses_instance_type_includes(e);
    bool ahead = false;
    for (int pass = 0; pass < 2; pass++) {
        if (!e->inst->unit_len) emit_instances_sibling_refs(e, pass, &ahead);
        for (size_t k = 0; k < e->inst->argc && e->ok && !e->inst->unit_len; k++) {
            if (!e->inst->arg_module[k].len) {



                const KAstNode *mn = keel_buffer_KAstNode_ptr(&e->ast->nodes, e->ast->module);
                size_t pre = 0;
                for (size_t j = mn->dim_first; j < mn->dim_end; j++) if (token_is_ident(emit_shared_tok(e->ast, j))) pre++;
                for (size_t j = mn->tags_first; j < mn->tags_end; j++) if (token_is_ident(emit_shared_tok(e->ast, j))) pre++;
                int bu = e->inst->user && k >= pre ? emit_instances_binder_use(e, k - pre) : 0;
                if (bu == 2 || (bu == 1 && !emit_instances_arg_is_tag_ref(e, k))) {
                    keel_slice_char arg = emit_instances_arg_name(e, k);
                    char name[NAME_CAP];
                    size_t al = bu == 1 ? emit_use_paths_declared_ahead(e->inst->user, arg.ptr, arg.len, name, sizeof name) : 0;
                    if (al && pass == 1) {
                        if (!ahead) emit_instances_raw(e, "\n");
                        ahead = true;
                        emit_instances_raw(e, "typedef "); emit_instances_raw_slice(e, (keel_slice_char){ al, name }); emit_instances_raw(e, " "); emit_instances_raw_slice(e, arg); emit_instances_raw(e, ";\n");
                    } else if (!al && pass == 0) {
                        size_t pl = emit_use_paths_header_of(e->inst->user, arg.ptr, arg.len, ".type.h", name, sizeof name);
                        if (pl) { emit_instances_raw(e, "#include \""); emit_instances_raw_slice(e, (keel_slice_char){ pl, name }); emit_instances_raw(e, "\"\n"); }
                    }
                }
                continue;
            }
            int use = emit_instances_binder_use(e, k);
            if (use == 2 && pass == 0) {
                char inc[NAME_CAP];
                size_t pl = emit_mangle_instance_path(e->inst->arg_module[k], k_emit_arg_file(e->inst, k), ".type.h", (keel_slice_char){ sizeof inc, inc });
                if (pl > sizeof inc) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return; }
                emit_instances_raw(e, "#include \""); emit_instances_raw_slice(e, (keel_slice_char){ pl, inc }); emit_instances_raw(e, "\"\n");
            } else if (use == 1 && pass == 1) {

                if (!ahead) emit_instances_raw(e, "\n");
                ahead = true;
                emit_instances_raw(e, "typedef struct "); emit_instances_raw_slice(e, e->inst->arg[k]); emit_instances_raw(e, " "); emit_instances_raw_slice(e, e->inst->arg[k]); emit_instances_raw(e, ";\n");
            }
        }
        if (!e->inst->unit_len) emit_uses_instance_field_types(e, pass, &ahead);
    }


    if (emit_instances_has_modifier(e->ast) && !e->inst->proto_fn.len && !ahead) emit_instances_raw(e, "\n");
    for (size_t i = 0; i < e->ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (n->kind == K_AST_MODIFIER && !e->inst->proto_fn.len && !emit_generic_other_modifier(e, n)) emit_instances_emit_modifier(e, n);
        else if (emit_instances_type_h_node(e->ast, n) && !emit_instances_shares_earlier_span(e->ast, n)) {
            if (n->kind == K_AST_CONSTEXPR) emit_instances_emit_constexpr(e, n);
            else if (emit_shared_is_extent(e->ast, n))
                emit_lines_emit_range(e, emit_shared_line_start(e, emit_shared_first_off(e, n)),
                                emit_shared_line_end(e, emit_shared_last_end(e, n) - 1), K_EMIT_TYPE_H);
            else emit_instances_emit_typedef(e, n);
        }
    }
    emit_instances_raw(e, "\n#endif /* "); emit_instances_raw_slice(e, guard); emit_instances_raw(e, " */\n");
}

static bool emit_instances_is_base(keel_slice_char m) {
    return m.len >= 4 && memcmp(m.ptr, "keel", 4) == 0 && (m.len == 4 || m.ptr[4] == '.');
}

bool emit_instances_instance_of(const KAst *ast, const KClosure *c, KEmitInstance *inst) {
    if (c->kind != K_CLOSURE_INSTANCE || !c->module || !c->module->ast || c->argc > K_EMIT_INSTANCE_ARGS) return false;
    *inst = (KEmitInstance){ .symbol = { c->symbol_len, (char *)c->symbol }, .module = c->module->name,
                             .modifier = c->modifier, .argc = c->argc,
                             .unavailable = c->unavailable_count ? keel_buffer_KUnavailable_ptr(&ast->unavailable, c->unavailable_first) : NULL,
                             .unavailable_count = c->unavailable_count };
    for (size_t k = 0; k < c->argc; k++) {
        inst->arg[k] = (keel_slice_char){ c->arg_len[k], ast->closure_text.ptr + c->arg_text[k] };
        inst->arg_spell[k] = c->arg_spell_len[k] ? (keel_slice_char){ c->arg_spell_len[k], ast->closure_text.ptr + c->arg_spell[k] }
                                                 : inst->arg[k];

        for (size_t q = 0; q < ast->closure.len; q++) {
            const KClosure *o = keel_buffer_KClosure_ptr(&ast->closure, q);
            if (o->kind == K_CLOSURE_INSTANCE && o->module && o->symbol_len == inst->arg[k].len &&
                memcmp(o->symbol, inst->arg[k].ptr, o->symbol_len) == 0)
            { inst->arg_module[k] = o->module->name;
              inst->arg_unit_len[k] = emit_instances_unit_symbol(ast, o, inst->arg_unit_buf[k], sizeof inst->arg_unit_buf[k]); }
        }
    }
    inst->user = ast;
    inst->unit_len = emit_instances_unit_symbol(ast, c, inst->unit_buf, sizeof inst->unit_buf);

    char pre[NAME_CAP];
    size_t pl = inst->modifier.len ? emit_mangle_decl(inst->module, inst->modifier, true, (keel_slice_char){ sizeof pre, pre })
                                   : emit_mangle_module_name(inst->module, (keel_slice_char){ sizeof pre, pre });
    if (pl >= sizeof pre || pl > c->symbol_len || memcmp(c->symbol, pre, pl) != 0) return false;
    size_t lo = pl, hi = c->symbol_len;
    for (size_t k = c->argc; k-- > 0; ) {
        keel_slice_char a = inst->arg[k];
        if (hi < lo + a.len + 1 || memcmp(c->symbol + hi - a.len, a.ptr, a.len) != 0 || c->symbol[hi - a.len - 1] != '_')
            return false;
        hi -= a.len + 1;
    }
    for (size_t p = lo; p < hi; ) {
        if (c->symbol[p] != '_' || inst->dimc == K_EMIT_INSTANCE_ARGS) return false;
        size_t q = ++p;
        while (q < hi && c->symbol[q] >= '0' && c->symbol[q] <= '9') q++;
        if (q == p) return false;
        inst->dim[inst->dimc++] = (keel_slice_char){ q - p, (char *)c->symbol + p };
        p = q;
    }
    return true;
}

bool emit_instances_protocol_instance_of(const KClosure *c, const KModule *concrete_module,
                                 keel_slice_char concrete_symbol, keel_slice_char proto_fn,
                                 keel_slice_char proto_elem, KEmitInstance *out) {
    if (c->kind != K_CLOSURE_PROTOCOL_FUNCTION || !c->module || !c->module->ast ||
        !concrete_module || !concrete_module->ast) return false;
    *out = (KEmitInstance){ .symbol = { c->symbol_len, (char *)c->symbol },
                            .module = c->module->name, .proto_fn = proto_fn,
                            .proto_concrete = concrete_symbol, .proto_module = concrete_module->name };
    out->proto_array = concrete_module->name.len == 10 &&
                       memcmp(concrete_module->name.ptr, "keel.array", 10) == 0;
    if (out->proto_array) out->proto_elem = proto_elem;
    for (size_t q = 0; q < concrete_module->ast->nodes.len; q++) {
        const KAstNode *m = keel_buffer_KAstNode_ptr(&concrete_module->ast->nodes, q);
        if (m->kind != K_AST_MODIFIER) continue;
        for (size_t j = m->name_first; j < m->end; j++) {
            KToken t = emit_shared_tok(concrete_module->ast, j);
            if (t.len == 5 && memcmp(t.ptr, "byref", 5) == 0) out->proto_byref = true;
        }
    }
    return true;
}



static bool emit_instances_placed(const KAst *ast, const KClosure *c) {
    if (c->origin != K_CLOSURE_WRITTEN || c->kind != K_CLOSURE_INSTANCE || !c->module || emit_instances_is_base(c->module->name)) return false;
    for (size_t i = 0; i < ast->instances.len; i++) {
        const KInstanceUse *u = keel_buffer_KInstanceUse_ptr(&ast->instances, i);
        if (u->symbol_len != c->symbol_len || memcmp(u->symbol, c->symbol, u->symbol_len) != 0) continue;
        for (size_t k = 0; k < ast->nodes.len; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            if (n->kind == K_AST_INSTANCE && u->first >= n->first && u->first < n->end) return true;
        }
    }
    return false;
}

bool emit_instances_places_instances(const KAst *ast) {
    bool any = false;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind == K_AST_INSTANCE) any = true;
    }
    return any;
}


bool emit_instances_only_places(const KAst *ast) {
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->is_draft) continue;
        KAstKind k = n->kind;
        if (k != K_AST_MODULE && k != K_AST_IMPORT && k != K_AST_INSTANCE) return false;
    }
    return true;
}


bool emit_instances_placed_supported(const KAst *ast) {
    for (size_t i = 0; i < ast->closure.len; i++) {
        const KClosure *c = keel_buffer_KClosure_ptr(&ast->closure, i);
        if (!emit_instances_placed(ast, c)) continue;
        KEmitInstance inst;
        if (!emit_instances_instance_of(ast, c, &inst)) return false;
        Emit g = { .ast = c->module->ast, .module = inst.module, .inst = &inst, .ok = true, .cache_line = 1 };
        if (!emit_instances_instance_supported(&g)) return false;
    }
    return true;
}

bool emit_instances_supported_placement(const KAst *ast) {
    return emit_instances_only_places(ast) && emit_instances_placed_supported(ast);
}



size_t emit_instances_placed_header(const KAst *ast, size_t i, char *path, size_t cap) {
    const KClosure *c = keel_buffer_KClosure_ptr(&ast->closure, i);
    if (!emit_instances_placed(ast, c)) return 0;
    char unit[NAME_CAP];
    keel_slice_char file_symbol = emit_instances_closure_file_symbol(ast, c, unit, sizeof unit);
    size_t pl = emit_mangle_instance_path(c->module->name, file_symbol, ".h", (keel_slice_char){ cap, path });
    return pl > cap ? SIZE_MAX : pl;
}


static bool emit_instances_places_header(const KAst *ast, const char *path, size_t len) {
    for (size_t i = 0; i < ast->closure.len; i++) {
        char p[NAME_CAP];
        size_t pl = emit_instances_placed_header(ast, i, p, sizeof p);
        if (pl == len && memcmp(p, path, len) == 0) return true;
    }
    return false;
}




void emit_instances_placement_c(Emit *e) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->closure.len && e->ok; i++) {
        char path[NAME_CAP];
        size_t pl = emit_instances_placed_header(ast, i, path, sizeof path);
        if (pl == 0) continue;
        if (pl == SIZE_MAX) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return; }
        emit_instances_raw(e, "#include \"");
        emit_instances_raw_slice(e, (keel_slice_char){ pl, path });
        emit_instances_raw(e, "\"\n");
    }
    Includes s = { .n = 0 };
    emit_instances_placed_includes(e, &s);
    emit_uses_sort_includes(&s);
    for (size_t k = 0; k < s.n && e->ok; k++)
        if (!emit_instances_places_header(ast, s.path[k], s.len[k])) emit_use_paths_raw_include(e, s.path[k], s.len[k]);
    emit_instances_placement_bodies(e);
}



void emit_instances_out_of_line(Emit *e) {
    for (size_t i = 0; i < e->ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->is_inline || n->body_first == SIZE_MAX || emit_decls_skip(e, n)) continue;
        emit_lines_emit_range(e, emit_shared_line_start(e, emit_shared_first_off(e, n)), emit_shared_line_end(e, emit_shared_last_end(e, n)), K_EMIT_C);
    }
}




static bool emit_instances_open_placed(Emit *e, const KClosure *c, KEmitInstance *inst, char *src_buf, Emit *g) {
    if (!emit_instances_instance_of(e->ast, c, inst)) { e->ok = false; return false; }
    if (inst->module.len + 2 > NAME_CAP) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return false; }
    for (size_t k = 0; k < inst->module.len; k++) src_buf[k] = inst->module.ptr[k] == '.' ? '/' : inst->module.ptr[k];
    memcpy(src_buf + inst->module.len, ".k", 2);
    KIslandInstance ii = { .self = c->module, .symbol = inst->symbol, .modifier = inst->modifier, .argc = inst->argc };
    for (size_t k = 0; k < inst->argc; k++) ii.arg[k] = inst->arg[k];
    KDiagnostic items[16];
    KDiagnosticSink scratch;
    diag_init(&scratch, items, 16);
    parser_islands_collect_instance((KAst *)c->module->ast, &ii, &scratch, true);
    *g = (Emit){ .ast = c->module->ast, .module = inst->module, .opt = e->opt, .inst = inst, .ok = true, .cache_line = 1,
                 .cmt_gap = SIZE_MAX, .refuse_tok = SIZE_MAX, .src_path = { inst->module.len + 2, src_buf } };
    return true;
}

static void emit_instances_close_placed(Emit *e, const KClosure *c, const Emit *g) {
    KAst *generic = (KAst *)c->module->ast;
    generic->islands.len = 0;
    generic->island_text.len = 0;
    generic->traversals.len = 0;
    generic->closure.len = 0;
    generic->closure_text.len = 0;
    if (g->ok) return;
    if (g->limit) emit_shared_limit(e, g->limit); else e->ok = false;
}


void emit_instances_placed_includes(Emit *e, Includes *s) {
    for (size_t i = 0; i < e->ast->closure.len && e->ok; i++) {
        const KClosure *c = keel_buffer_KClosure_ptr(&e->ast->closure, i);
        if (!emit_instances_placed(e->ast, c)) continue;
        KEmitInstance inst;
        char src_buf[NAME_CAP];
        Emit g;
        if (!emit_instances_open_placed(e, c, &inst, src_buf, &g)) return;
        emit_uses_unit_includes(&g, s, NULL, 0);
        emit_instances_close_placed(e, c, &g);
    }
}


void emit_instances_placement_bodies(Emit *e) {
    for (size_t i = 0; i < e->ast->closure.len && e->ok; i++) {
        const KClosure *c = keel_buffer_KClosure_ptr(&e->ast->closure, i);
        if (!emit_instances_placed(e->ast, c)) continue;
        KEmitInstance inst;
        char src_buf[NAME_CAP];
        Emit g;
        if (!emit_instances_open_placed(e, c, &inst, src_buf, &g)) return;

        g.w = e->w;
        g.w.src_path = g.src_path;
        g.w.mapped = 0;
        emit_instances_out_of_line(&g);
        g.w.src_path = e->w.src_path;
        g.w.mapped = 0;
        e->w = g.w;
        emit_instances_close_placed(e, c, &g);
    }
}

size_t emit_instances_instance_file(const KAst *generic, const KEmitInstance *inst, keel_slice_char src_path,
                       KEmitFile which, KEmitOptions opt, keel_slice_char out) {
    Emit e;
    e.ast = generic;
    e.module = inst->module;
    e.src_path = src_path;
    e.opt = opt;
    e.inst = inst;
    e.spanned_end = 0;
    e.pending_cap = NULL;
    e.done = 0;
    e.cache_off = 0;
    e.cmt_gap = SIZE_MAX;
    e.nodes_floor = 0; e.floor_a = 0; e.nodes_sorted = 0;
    e.idle_fn = NULL;
    e.cache_line = 1;
    e.ok = true;
    e.refuse_tok = SIZE_MAX;
    e.refuse_what = NULL;
    e.limit = 0;
    e.n = 0;
    e.block_ordinal = 0;
    e.scratch_n = 0;
    emit_writer_init(&e.w, out, src_path, opt.line_on);
    if (which != K_EMIT_TYPE_H && which != K_EMIT_H && which != K_EMIT_C) return K_EMIT_UNSUPPORTED;



    if (!inst->proto_fn.len && (!emit_generic_module_is_generic(generic) || !emit_instances_instance_supported(&e))) return K_EMIT_UNSUPPORTED;
    if (which == K_EMIT_H && !emit_supported_instance_constructions(&e)) {
        emit_files_say_refusal(&e, opt.refusal);
        return K_EMIT_UNSUPPORTED;
    }
    if (which == K_EMIT_H) emit_files_instance_h(&e);
    else if (which == K_EMIT_C) emit_files_instance_c(&e);
    else emit_instances_emit_type_header(&e);
    if (!e.ok) return e.limit ? e.limit : K_EMIT_UNSUPPORTED;
    return emit_writer_len(&e.w);
}

bool emit_instances_instance_redundant(const KAst *generic) {
    for (size_t i = 0; i < generic->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&generic->nodes, i);
        if (emit_generic_generic_out(generic, n) && n->kind == K_AST_FUNCTION && !n->is_inline) return false;
    }
    return true;
}

bool emit_instances_generic_without_modifier(const KAst *generic, keel_slice_char *verb) {
    if (!emit_generic_module_is_generic(generic) || emit_instances_has_modifier(generic)) return false;
    for (size_t i = 0; i < generic->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&generic->nodes, i);
        if (n->kind != K_AST_FUNCTION || !n->is_public || !emit_generic_generic_out(generic, n)) continue;
        if (emit_roles_param_count(generic, n) != 1) continue;
        KToken t = emit_shared_tok(generic, n->name_first);
        *verb = (keel_slice_char){ t.len, (char *)t.ptr };
        return true;
    }
    return false;
}

bool emit_instances_module_is_generic(const KAst *ast) { return emit_generic_module_is_generic(ast); }

bool emit_instances_protocol_function(const KAst *ast, keel_slice_char name) {
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end || !emit_generic_generic_out(ast, n)) continue;
        KToken t = emit_shared_tok(ast, n->name_first);
        if (t.len == name.len && memcmp(t.ptr, name.ptr, t.len) == 0 && emit_generic_over_protocol(ast, n)) return true;
    }
    return false;
}
