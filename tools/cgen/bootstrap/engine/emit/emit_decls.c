/* emit/emit_decls.c — generated from emit/decls.k by cgen, C11 profile. */
#include "emit/emit_decls.h"
#include "emit/emit_arrays.h"
#include "emit/emit_constexpr_block.h"
#include "emit/emit_extents.h"
#include "emit/emit_generic.h"
#include "emit/emit_lines.h"
#include "emit/emit_mangle.h"
#include "emit/emit_roles.h"
#include "emit/emit_shared.h"
#include "emit/emit_writer.h"
#line 1 "emit/decls.k"

























bool emit_decls_is_pub_inline(const KAst *ast, const KAstNode *n) {
    return n->kind == K_AST_FUNCTION && n->is_public && n->first + 1 < n->end &&
           emit_shared_text_is(emit_shared_tok(ast, n->first), "pub") && emit_shared_text_is(emit_shared_tok(ast, n->first + 1), "inline");
}




static bool emit_decls_first_of_span(const KAst *ast, const KAstNode *n) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (d == n) return true;
        if (d->first == n->first) return false;
    }
    return true;
}


static bool emit_decls_has_static(const KAst *ast, const KAstNode *n) {
    for (size_t j = n->first; j < n->name_first && j < n->end; j++)
        if (emit_shared_text_is(emit_shared_tok(ast, j), "static")) return true;
    return false;
}



bool emit_decls_decl_edits(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    bool value = emit_shared_declares_value(n->kind);
    if (n->kind == K_AST_TYPE || n->kind == K_AST_TAGS || value) {
        size_t at = emit_shared_tok_off(ast, n->first);
        if (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) && at >= a && at < b) {
            if (value && emit_shared_text_is(emit_shared_tok(ast, n->first), "priv") && emit_decls_has_static(ast, n)) {

                size_t width = emit_shared_tok(ast, n->first).len;
                while (at + width < b && (ast->source.ptr[at + width] == ' ' || ast->source.ptr[at + width] == '\t'))
                    width++;
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = width, .name_tok = 0, .is_type = false });
            } else if (value && emit_shared_text_is(emit_shared_tok(ast, n->first), "priv")) {

                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_STATIC, .at = at, .skip = emit_shared_tok(ast, n->first).len, .name_tok = 0, .is_type = false });
            } else if (emit_decls_is_pub_inline(ast, n) || (e->inst && e->inst->proto_fn.len && emit_generic_over_protocol(ast, n))) {

                bool word = emit_decls_is_pub_inline(ast, n);
                bool nodiscard = e->opt.c23 && emit_roles_nodiscard(ast, n);
                const char *text = nodiscard ? (word ? "[[nodiscard]] static" : "[[nodiscard]] static inline")
                                             : (word ? "static" : "static inline");
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok(ast, n->first).len, .name_tok = 0, .is_type = false, .text = text, .text_len = strlen(text) });
            } else {

                size_t width = emit_shared_tok(ast, n->first).len;
                while (at + width < b && (ast->source.ptr[at + width] == ' ' || ast->source.ptr[at + width] == '\t'))
                    width++;
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = width, .name_tok = 0, .is_type = false });
            }
        }
    }
    if (n->kind == K_AST_TYPE && n->end >= 2 && emit_shared_text_is(emit_shared_tok(ast, n->end - 2), "byref") && n->end - 2 > n->name_first) {

        size_t from = emit_shared_tok_end(ast, n->end - 3), to = emit_shared_tok_end(ast, n->end - 2);
        if (from >= a && from < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = from, .skip = to - from, .name_tok = 0, .is_type = false });
    }
    if (n->kind == K_AST_TYPE && emit_shared_is_extent(ast, n)) {
        size_t before = *cnt;
        emit_extents_edits_extent(e, n, a, b, ed, cnt);
        emit_shared_sort_edits(ed, before, *cnt);
    }
    if (n->kind == K_AST_TAGS) {


        size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
        size_t open = n->name_first + 1, close = n->end - 2;
        if (emit_shared_tok_off(ast, k) >= a && emit_shared_tok_off(ast, k) < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, k), .skip = emit_shared_tok(ast, k).len, .name_tok = 0, .is_type = false, .text = "typedef enum", .text_len = 12 });
        if (emit_shared_tok_off(ast, n->name_first) >= a && emit_shared_tok_off(ast, n->name_first) < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_RENAME, .at = emit_shared_tok_off(ast, n->name_first), .skip = emit_shared_tok(ast, n->name_first).len, .name_tok = n->name_first, .is_type = true });
        if (emit_shared_tok_off(ast, open) >= a && emit_shared_tok_off(ast, open) < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, open), .skip = 1, .name_tok = 0, .is_type = false, .text = "{", .text_len = 1 });
        for (size_t i = open + 1; i < close; i++) {

            if (!emit_shared_text_is(emit_shared_tok(ast, i - 1), "[") && !emit_shared_text_is(emit_shared_tok(ast, i - 1), ",")) continue;
            size_t at = emit_shared_tok_off(ast, i);
            if (at >= a && at < b)
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_ENUMERATOR, .at = at, .skip = emit_shared_tok(ast, i).len, .name_tok = n->name_first, .is_type = true });
        }
        if (emit_shared_tok_off(ast, close) >= a && emit_shared_tok_off(ast, close) < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_ENUM_CLOSE, .at = emit_shared_tok_off(ast, close), .skip = 1, .name_tok = n->name_first, .is_type = true });
    }
    if (!emit_shared_is_keel(e->module)) {
        if (n->kind == K_AST_TYPE) {

            size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
            if (k + 2 < n->end && emit_shared_text_is(emit_shared_tok(ast, k), "typedef") && (emit_shared_text_is(emit_shared_tok(ast, k + 1), "struct") || emit_shared_text_is(emit_shared_tok(ast, k + 1), "union")) &&
                emit_shared_text_is(emit_shared_tok(ast, k + 2), "{") && n->name_first < n->name_end && emit_decls_first_of_span(ast, n)) {
                size_t at = emit_shared_tok_end(ast, k + 1);
                if (at >= a && at < b)
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TAG, .at = at, .skip = 0, .name_tok = n->name_first, .is_type = true });
            }
            for (size_t i = emit_shared_first_tok_from(ast, n->first, n->end, a); i < n->end; i++) {


                if (i == n->first && emit_shared_is_visibility(emit_shared_tok(ast, n->first))) continue;
                size_t at = emit_shared_tok_off(ast, i);
                if (at < a) continue;
                if (at >= b) break;
                KToken token = emit_shared_tok(ast, i);
                keel_slice_char arg;
                if (e->inst && token_is_ident(token) && emit_instances_binder_arg(e, token, &arg)) {
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at,
                        .skip = token.len, .text = arg.ptr, .text_len = arg.len });
                    continue;
                }
                const KAstNode *d = emit_shared_declared_at(e, i);
                if (d && (i == n->name_first || d->kind == K_AST_TYPE || d->kind == K_AST_TAGS))
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_RENAME, .at = at, .skip = emit_shared_tok(ast, i).len, .name_tok = d->name_first, .is_type = true });
            }
        } else if (value) {
            for (size_t i = emit_shared_first_tok_from(ast, n->first, n->end, a); i < n->end; i++) {
                if (i == n->first && emit_shared_is_visibility(emit_shared_tok(ast, n->first))) continue;
                size_t at = emit_shared_tok_off(ast, i);
                if (at < a) continue;
                if (at >= b) break;
                const KAstNode *d = emit_shared_declared_at(e, i);
                if (e->inst && emit_generic_generic_out(ast, n)) {
                    KToken t = emit_shared_tok(ast, i);
                    bool member = i > 0 && (emit_shared_text_is(emit_shared_tok(ast, i - 1), ".") || emit_shared_text_is(emit_shared_tok(ast, i - 1), "->"));
                    keel_slice_char arg;
                    const char *txt = NULL;
                    size_t tl = 0;
                    bool selection = i > 0 && emit_shared_text_is(emit_shared_tok(ast, i - 1), "type");
                    if (selection) continue;
                    if (!member && token_is_ident(t) && emit_instances_binder_arg(e, t, &arg)) {


                        bool signature = n->kind == K_AST_FUNCTION && n->body_first != (size_t)-1 && i < n->body_first;
                        if (signature && !(i + 1 < n->end && emit_shared_text_is(emit_shared_tok(ast, i + 1), "*"))) arg = emit_instances_unqualified(arg);
                        txt = arg.ptr; tl = arg.len;
                    } else if (!member && t.len == e->inst->modifier.len && memcmp(t.ptr, e->inst->modifier.ptr, t.len) == 0) {
                        txt = e->inst->symbol.ptr; tl = e->inst->symbol.len;
                    } else if (d && i == n->name_first && e->inst->proto_fn.len) {

                        char *w = emit_shared_scratch(e, NAME_CAP);
                        if (!w) return false;
                        size_t q = emit_mangle_decl(e->module, (keel_slice_char){ t.len, (char *)t.ptr }, false, (keel_slice_char){ NAME_CAP, w });
                        if (q > NAME_CAP) { emit_shared_limit(e, K_EMIT_LIMIT_NAME); return false; }
                        txt = w; tl = q;
                    } else if (d && (d->kind == K_AST_TYPE || d->kind == K_AST_CONSTEXPR) && emit_generic_generic_out(ast, d)) {


                        bool own = emit_instances_is_unit_typedef(e, d);
                        keel_slice_char pre = own ? k_emit_unit(e->inst) : e->inst->symbol;
                        char *w = emit_shared_scratch(e, pre.len + (own ? 0 : 1 + t.len));
                        if (!w) return false;
                        memcpy(w, pre.ptr, pre.len);
                        if (!own) { w[pre.len] = '_'; memcpy(w + pre.len + 1, t.ptr, t.len); }
                        txt = w; tl = pre.len + (own ? 0 : 1 + t.len);
                    } else if (d && d->kind == K_AST_FUNCTION && emit_generic_generic_out(ast, d)) {

                        keel_slice_char rank = {0};
                        bool r = d == n && emit_instances_rank_suffix(e, d, &rank);
                        keel_slice_char pre = emit_instances_verb_on_modifier(e, d) ? e->inst->symbol : k_emit_unit(e->inst);
                        char *w = emit_shared_scratch(e, pre.len + 1 + t.len + (r ? 1 + rank.len : 0));
                        if (!w) return false;
                        size_t q = 0;
                        memcpy(w + q, pre.ptr, pre.len); q += pre.len;
                        w[q++] = '_';
                        memcpy(w + q, t.ptr, t.len); q += t.len;
                        if (r) { w[q++] = '_'; memcpy(w + q, rank.ptr, rank.len); q += rank.len; }
                        txt = w; tl = q;
                    }
                    if (txt) {
                        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = t.len, .text = txt, .text_len = tl });
                        continue;
                    }
                }



                if (d && (i == n->name_first || emit_shared_named_island_at(ast, i)))
                    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_RENAME, .at = at, .skip = emit_shared_tok(ast, i).len, .name_tok = d->name_first, .is_type = d->kind == K_AST_TYPE || d->kind == K_AST_TAGS });
            }
        }
    }
    return true;
}




void emit_decls_emit_import(Emit *e, const KAstNode *n, size_t a) {
    const KAst *ast = e->ast;
    size_t hs = emit_shared_tok_off(ast, n->first + 1), he = emit_shared_tok_end(ast, n->end - 2);
    e->n = 0;
    emit_shared_put_bytes(e, "#include ", 9);
    emit_shared_put_bytes(e, ast->source.ptr + hs, he - hs);
    emit_shared_put_bytes(e, "\n", 1);
    if (e->ok && !emit_writer_at(&e->w, emit_shared_line_at(e, a), (keel_slice_char){ e->n, e->buf })) e->ok = false;
}







void emit_decls_emit_proto(Emit *e, const KAstNode *n) {
    size_t a = emit_shared_first_off(e, n);
    size_t b = emit_shared_tok_end(e->ast, n->body_first - 2);
    size_t last_line = emit_shared_line_start(e, b);
    size_t tail = last_line > a ? last_line : a;
    if (tail > a) emit_lines_emit_range(e, a, tail, K_EMIT_H);
    if (!e->ok) return;
    Edit ed[MAX_EDITS];
    size_t cnt = 0;
    e->at_line = emit_shared_line_at(e, tail);
    emit_nodes_node_edits(e, n, tail, b, ed, &cnt);
    emit_lines_comment_edits(e, tail, b, ed, &cnt);
    if (!e->ok) return;
    e->n = 0;
    emit_lines_copy_edited(e, emit_shared_line_at(e, tail), tail, b, ed, cnt);
    emit_shared_put_bytes(e, ";\n", 2);
    if (e->ok && !emit_writer_at(&e->w, emit_shared_line_at(e, tail), (keel_slice_char){ e->n, e->buf })) e->ok = false;
}






void emit_decls_emit_extern(Emit *e, size_t i, const KAstNode *aggregate) {
    const KAst *ast = e->ast;
    const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
    size_t first = aggregate ? emit_shared_aggregate_declarators(ast, aggregate) : n->first;
    size_t a = emit_shared_tok_off(ast, first), b = emit_shared_tok_off(ast, n->end - 1);
    while (b > a && (ast->source.ptr[b - 1] == ' ' || ast->source.ptr[b - 1] == '\t')) b--;
    Edit ed[MAX_EDITS];
    size_t cnt = 0;
    e->at_line = emit_shared_line_at(e, a);

    size_t cut[MAX_EDITS][2], ncut = 0;
    for (size_t p = first, depth = 0; p < n->end; p++) {
        KToken t = emit_shared_tok(ast, p);
        if (emit_shared_text_is(t, "(") || emit_shared_text_is(t, "[") || emit_shared_text_is(t, "{")) depth++;
        else if (emit_shared_text_is(t, ")") || emit_shared_text_is(t, "]") || emit_shared_text_is(t, "}")) depth--;
        else if (depth == 0 && emit_shared_text_is(t, "=")) {
            size_t q = p + 1, d2 = 0;
            for (; q < n->end; q++) {
                KToken u = emit_shared_tok(ast, q);
                if (emit_shared_text_is(u, "(") || emit_shared_text_is(u, "[") || emit_shared_text_is(u, "{")) d2++;
                else if (emit_shared_text_is(u, ")") || emit_shared_text_is(u, "]") || emit_shared_text_is(u, "}")) d2--;
                else if (d2 == 0 && (emit_shared_text_is(u, ",") || emit_shared_text_is(u, ";"))) break;
            }
            if (ncut >= MAX_EDITS) { emit_shared_limit(e, K_EMIT_LIMIT_EDITS); return; }
            size_t cs = emit_shared_tok_end(ast, p - 1), ce = emit_shared_tok_off(ast, q);
            if (ce > b) ce = b;
            cut[ncut][0] = cs; cut[ncut][1] = ce; ncut++;
            p = q;
        }
    }



    size_t from = a;
    for (size_t c = 0; c <= ncut && e->ok; c++) {
        size_t to = c < ncut ? cut[c][0] : b;
        if (to > b) to = b;
        if (to > from) {
            for (size_t j = i; j < ast->nodes.len; j++) {
                const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, j);
                if (d->first != n->first) break;
                emit_nodes_node_edits(e, d, from, to, ed, &cnt);
            }
            emit_lines_comment_edits(e, from, to, ed, &cnt);
        }
        if (c < ncut && cut[c][1] > from) from = cut[c][1];
    }
    for (size_t c = 0; c < ncut; c++) {
        if (cut[c][1] <= cut[c][0]) continue;
        emit_shared_push_edit(e, ed, &cnt, (Edit){ .kind = EDIT_DROP, .at = cut[c][0], .skip = cut[c][1] - cut[c][0], .name_tok = 0, .is_type = false });
    }
    emit_shared_sort_edits(ed, 0, cnt);
    emit_lines_drop_nested(ed, &cnt);
    if (!e->ok) return;
    e->n = 0;
    emit_shared_put_bytes(e, "extern ", 7);
    if (aggregate) emit_shared_put_aggregate_ref(e, aggregate);
    emit_lines_copy_edited(e, emit_shared_line_at(e, a), a, b, ed, cnt);
    emit_shared_put_bytes(e, ";\n", 2);
    if (e->ok && !emit_writer_at(&e->w, emit_shared_line_at(e, a), (keel_slice_char){ e->n, e->buf })) e->ok = false;
}





void emit_decls_emit_constexpr_c11(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0) + 1;
    size_t ln = emit_shared_line_at(e, emit_shared_first_off(e, n));
    size_t ts = emit_shared_tok_off(ast, k), te = emit_shared_tok_off(ast, n->name_first);
    while (te > ts && (ast->source.ptr[te - 1] == ' ' || ast->source.ptr[te - 1] == '\t')) te--;
    bool paren = n->end - 2 > n->name_first + 2;
    const char *s = ast->source.ptr;
    e->n = 0;
    emit_shared_put_bytes(e, "#define ", 8);
    emit_shared_put_mangled(e, n->name_first, false);
    emit_shared_put_bytes(e, " ((", 3);
    emit_shared_put_bytes(e, s + ts, te - ts);
    emit_shared_put_bytes(e, ")", 1);
    if (paren) emit_shared_put_bytes(e, "(", 1);
    size_t n0 = e->n;
    emit_shared_put_range(e, n->name_first + 2, n->end - 1);
    emit_shared_continue_from(e, n0);
    if (paren) emit_shared_put_bytes(e, ")", 1);
    emit_shared_put_bytes(e, ")\n", 2);
    if (e->ok && !emit_writer_at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    e->n = 0;
    emit_shared_put_bytes(e, "static const ", 13);
    emit_shared_put_bytes(e, s + ts, te - ts);
    emit_shared_put_bytes(e, " ", 1);
    emit_shared_put_mangled(e, n->name_first, false);
    emit_shared_put_bytes(e, "__chk = ", 8);
    if (paren) emit_shared_put_bytes(e, "(", 1);
    emit_shared_put_range(e, n->name_first + 2, n->end - 1);
    if (paren) emit_shared_put_bytes(e, ")", 1);

    emit_shared_put_bytes(e, "; _Static_assert(sizeof(", 24);
    emit_shared_put_mangled(e, n->name_first, false);
    emit_shared_put_bytes(e, "__chk) > 0, \"constexpr\");\n", 26);
    if (e->ok && !emit_writer_at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
}






bool emit_decls_extern_c_type_h(const KAst *ast, const KAstNode *n) {
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
    return k + 1 < n->end && emit_shared_text_is(emit_shared_tok(ast, k + 1), "[");
}

bool emit_decls_extern_c_priv(const KAst *ast, const KAstNode *n) {
    return emit_shared_text_is(emit_shared_tok(ast, n->first), "priv");
}



void emit_decls_extern_c_lines(const Emit *e, const KAstNode *n, size_t *a, size_t *b) {
    *a = emit_shared_line_end(e, emit_shared_tok_off(e->ast, n->body_first - 1));
    *b = emit_shared_line_start(e, emit_shared_tok_off(e->ast, n->body_end));
}




bool emit_decls_extern_c_inline(const KAst *ast, const KAstNode *n) {
    return !memchr(ast->source.ptr + emit_shared_tok_off(ast, n->body_first - 1), '\n',
                   emit_shared_tok_off(ast, n->body_end) - emit_shared_tok_off(ast, n->body_first - 1));
}



void emit_decls_extern_c_text(Emit *e, const KAstNode *n) {
    if (n->body_first >= n->body_end) return;
    size_t a = emit_shared_tok_off(e->ast, n->body_first), b = emit_shared_tok_end(e->ast, n->body_end - 1);
    emit_lines_emit_line(e, emit_shared_line_at(e, a), a, b);
}







bool emit_decls_handles_import_c(const KAst *ast, const KAstNode *n) {
    if (n->end - n->first < 3) return false;
    if (emit_shared_tok(ast, n->first + 1).ptr[0] == '"') {
        if (n->end - n->first != 3) return false;
    } else {
        if (n->end - n->first < 5) return false;
        if (emit_shared_tok(ast, n->first + 1).ptr[0] != '<') return false;
        if (!emit_shared_text_is(emit_shared_tok(ast, n->end - 2), ">")) return false;
    }
    return emit_shared_text_is(emit_shared_tok(ast, n->end - 1), ";");
}






bool emit_decls_handles_type(const KAst *ast, const KAstNode *n, const KAstNode *prev) {
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
    if (emit_shared_text_is(emit_shared_tok(ast, k), "extent")) return emit_shared_is_extent(ast, n);
    if (k >= n->end) return false;
    if (!emit_shared_text_is(emit_shared_tok(ast, k), "typedef") && !emit_shared_text_is(emit_shared_tok(ast, k), "struct") &&
        !emit_shared_text_is(emit_shared_tok(ast, k), "union")) return false;
    if (prev && prev->first == n->first && prev->kind != K_AST_TYPE) return false;
    return emit_arrays_supported_struct_arrays(ast, n);
}



bool emit_decls_handles_tags(const KAst *ast, const KAstNode *n) {
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
    if (n->name_first >= n->name_end || n->name_first != k + 1) return false;
    if (n->end - n->name_first < 4 || !emit_shared_text_is(emit_shared_tok(ast, n->name_first + 1), "[")) return false;
    for (size_t i = n->name_first + 2; i + 2 < n->end; i++) {
        if (!emit_shared_text_is(emit_shared_tok(ast, i), "=")) continue;
        size_t v = i + 1;
        if (emit_shared_text_is(emit_shared_tok(ast, v), "-")) v++;
        char c = emit_shared_tok(ast, v).ptr[0];
        if (c < '0' || c > '9') return false;
    }
    return true;
}


bool emit_decls_handles_constexpr(const KAst *ast, const KAstNode *n) {
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
    if (n->name_first >= n->name_end || n->name_first + 2 >= n->end - 1 || n->name_first <= k + 1) return false;
    if (!emit_shared_text_is(emit_shared_tok(ast, k), "constexpr") || !emit_shared_text_is(emit_shared_tok(ast, n->name_first + 1), "=")) return false;
    return ast->source.len != 0;
}



bool emit_decls_handles_variable(const KAst *ast, const KAstNode *n) {
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
    bool arr = k < n->end && emit_shared_text_is(emit_shared_tok(ast, k), "array");
    size_t depth = 0;
    for (size_t p = n->first; p < n->end && arr; p++) {
        KToken t = emit_shared_tok(ast, p);
        if (emit_shared_text_is(t, "(") || emit_shared_text_is(t, "[") || emit_shared_text_is(t, "{")) depth++;
        else if (emit_shared_text_is(t, ")") || emit_shared_text_is(t, "]") || emit_shared_text_is(t, "}")) depth--;
        else if (depth == 0 && emit_shared_text_is(t, ",") &&
                 !(p + 2 < n->end && emit_shared_text_is(emit_shared_tok(ast, p + 2), "["))) return false;
    }
    return true;
}




static bool emit_decls_decls_alone_on_line(const Emit *e, const KAstNode *n) {
    size_t a = emit_shared_line_start(e, emit_shared_first_off(e, n)), b = emit_shared_line_end(e, emit_shared_last_end(e, n));
    for (size_t i = 0; i < e->ast->nodes.len; i++) {
        const KAstNode *m = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (m != n && emit_shared_overlaps(e, m, a, b)) return false;
    }
    return true;
}


bool emit_decls_handles_extern_c(const Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
    if (k + 1 >= n->end || !emit_shared_text_is(emit_shared_tok(ast, k), "extern_c")) return false;
    if (emit_shared_text_is(emit_shared_tok(ast, k + 1), "[")) {
        if (k + 4 >= n->end || !emit_shared_text_is(emit_shared_tok(ast, k + 2), "type_h") ||
            !emit_shared_text_is(emit_shared_tok(ast, k + 3), "]") || !emit_shared_text_is(emit_shared_tok(ast, k + 4), "{")) return false;
    } else {

        if (!emit_shared_text_is(emit_shared_tok(ast, k + 1), "{")) return false;
    }
    if (n->body_first == (size_t)-1 || n->body_end == (size_t)-1) return false;

    if (emit_decls_extern_c_inline(ast, n) && !emit_decls_decls_alone_on_line(e, n)) return false;
    return true;
}



bool emit_decls_handles_function(const Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    if (n->body_first == (size_t)-1)
        return emit_shared_text_is(emit_shared_tok(ast, n->end - 1), ";");
    if (n->body_first < 2) return false;
    if (!emit_shared_text_is(emit_shared_tok(ast, n->body_first - 1), "{") || !emit_shared_text_is(emit_shared_tok(ast, n->body_first - 2), ")"))
        return false;
    return emit_constexpr_block_supported_constblock(e, n);
}




bool emit_decls_uses_share(const Emit *e) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (emit_decls_skip(e, n)) continue;
        for (size_t j = n->first; j < n->end; j++) {
            KToken t = emit_shared_tok(ast, j);
            if (!token_is_ident(t)) continue;
            const KAstNode *d = emit_shared_declared_at(e, j);
            if (d && !emit_generic_generic_out(ast, d) && (d->kind == K_AST_TYPE || d->kind == K_AST_CONSTEXPR || d->kind == K_AST_TAGS))
                return true;
        }
    }
    return false;
}



bool emit_decls_skip(const Emit *e, const KAstNode *n) {
    if (n->is_draft) return true;
    bool out = emit_generic_generic_out(e->ast, n);

    if (!e->inst) return out;
    if (e->inst->proto_fn.len) {
        if (n->kind != K_AST_FUNCTION || !emit_generic_over_protocol(e->ast, n)) return true;
        KToken t = emit_shared_tok(e->ast, n->name_first);
        return t.len != e->inst->proto_fn.len || memcmp(t.ptr, e->inst->proto_fn.ptr, t.len) != 0;
    }
    if (out && n->kind == K_AST_TYPE && emit_shared_is_extent(e->ast, n)) return false;
    if (!(out && n->kind == K_AST_FUNCTION && !emit_generic_over_protocol(e->ast, n))) return true;
    if (emit_generic_other_modifier(e, n)) return true;

    KToken name = emit_shared_tok(e->ast, n->name_first);
    size_t arity = emit_roles_param_count(e->ast, n);
    for (size_t k = 0; k < e->inst->unavailable_count; k++) {
        const KUnavailable *u = &e->inst->unavailable[k];
        if (u->arity == arity && u->verb.len == name.len && memcmp(u->verb.ptr, name.ptr, name.len) == 0) return true;
    }
    return false;
}
