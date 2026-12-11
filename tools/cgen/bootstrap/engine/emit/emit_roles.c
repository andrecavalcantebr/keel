/* emit/emit_roles.c — generated from emit/roles.k by cgen, C11 profile. */
#include "emit/emit_roles.h"
#include "emit/emit_mangle.h"
#include "emit/emit_shared.h"
#line 1 "emit/roles.k"


























static void emit_roles_put(char *buf, size_t *w, const char *s, size_t n) { memcpy(buf + *w, s, n); *w += n; }

static keel_slice_char emit_roles_k_diag_text_len(const char *s, size_t n) { return (keel_slice_char){ n, (char *)s }; }

static bool emit_roles_is_role(KToken t) {
    return emit_shared_text_is(t, "child") || emit_shared_text_is(t, "parent") || emit_shared_text_is(t, "invalidates") ||
           emit_shared_text_is(t, "consumes");
}

static size_t emit_roles_blanks_after(const KAst *ast, size_t i) {
    size_t p = emit_shared_tok_end(ast, i), lim = emit_shared_tok_off(ast, i + 1);
    const char *s = ast->source.ptr;
    while (p < lim && (s[p] == ' ' || s[p] == '\t')) p++;
    return p - emit_shared_tok_end(ast, i);
}


static size_t emit_roles_params_close(const KAstNode *fn) {
    return fn->body_first == SIZE_MAX ? fn->end - 2 : fn->body_first - 2;
}


static size_t emit_roles_count_params(const KAst *ast, const KAstNode *fn) {
    size_t open = fn->name_first + 1, close = emit_roles_params_close(fn);
    if (open >= close) return 0;
    if (close == open + 2 && emit_shared_text_is(emit_shared_tok(ast, open + 1), "void")) return 0;
    if (close == open + 1) return 0;
    size_t n = 1, depth = 0;
    for (size_t i = open + 1; i < close; i++) {
        KToken t = emit_shared_tok(ast, i);
        if (emit_shared_text_is(t, "(") || emit_shared_text_is(t, "[") || emit_shared_text_is(t, "{")) depth++;
        else if (emit_shared_text_is(t, ")") || emit_shared_text_is(t, "]") || emit_shared_text_is(t, "}")) depth--;
        else if (depth == 0 && emit_shared_text_is(t, ",")) n++;
    }
    return n;
}


static bool emit_roles_has_params(const KAst *ast, const KAstNode *fn) {
    return fn->kind == K_AST_FUNCTION && !fn->is_draft && fn->end >= 2 &&
           fn->name_first < fn->name_end && emit_shared_text_is(emit_shared_tok(ast, fn->name_first + 1), "(") &&
           emit_shared_text_is(emit_shared_tok(ast, emit_roles_params_close(fn)), ")");
}

size_t emit_roles_param_count(const KAst *ast, const KAstNode *fn) { return emit_roles_has_params(ast, fn) ? emit_roles_count_params(ast, fn) : 0; }

bool emit_roles_name_overloaded(const KAst *ast, const char *name, size_t len) {
    bool seen = false;
    size_t first = 0;
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *o = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (!emit_roles_has_params(ast, o)) continue;
        KToken t = emit_shared_tok(ast, o->name_first);
        if (t.len != len || memcmp(t.ptr, name, len) != 0) continue;
        size_t c = emit_roles_count_params(ast, o);
        if (!seen) { first = c; seen = true; }
        else if (c != first) return true;
    }
    return false;
}

size_t emit_roles_arity_suffix(const KAst *ast, const KAstNode *fn, char *out) {
    out[0] = '\0';
    if (!emit_roles_has_params(ast, fn)) return 0;
    size_t mine = emit_roles_count_params(ast, fn);
    if (mine < 2) return 0;
    KToken name = emit_shared_tok(ast, fn->name_first);
    if (!emit_roles_name_overloaded(ast, name.ptr, name.len)) return 0;
    size_t v = mine - 1, digits = 0;
    char rev[8];
    do { rev[digits++] = (char)('0' + v % 10); v /= 10; } while (v && digits < 7);
    for (size_t i = 0; i < digits; i++) out[i] = rev[digits - 1 - i];
    out[digits] = '\0';
    return digits;
}

bool emit_roles_nodiscard(const KAst *ast, const KAstNode *fn) {
    if (!emit_roles_has_params(ast, fn)) return false;
    bool child = false;
    for (size_t i = fn->first; i < fn->name_first; i++) {
        if (emit_shared_text_is(emit_shared_tok(ast, i), "child")) child = true;
        else if (child && emit_shared_text_is(emit_shared_tok(ast, i), "*")) return true;
    }
    return false;
}




static void emit_roles_proto_edits(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const KEmitInstance *in = e->inst;
    size_t after = emit_shared_tok_end(ast, fn->name_first);
    if (after >= a && after <= b) {
        char *txt = emit_shared_scratch(e, 1 + in->proto_concrete.len);
        if (!txt) return;
        size_t w = 0;
        emit_roles_put(txt, &w, "_", 1); emit_roles_put(txt, &w, in->proto_concrete.ptr, in->proto_concrete.len);
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = after, .skip = 0, .text = txt, .text_len = w });
    }
    size_t p0 = fn->name_first + 2;
    if (emit_shared_text_is(emit_shared_tok(ast, p0), "parent") || emit_shared_text_is(emit_shared_tok(ast, p0), "child")) p0++;

    bool no_alias = emit_shared_text_is(emit_shared_tok(ast, p0 + 2), ",") || emit_shared_text_is(emit_shared_tok(ast, p0 + 2), ")");
    size_t x = no_alias ? p0 + 1 : p0 + 2;
    size_t at = emit_shared_tok_off(ast, p0);
    if (at < a || at >= b || !token_is_ident(emit_shared_tok(ast, x))) return;
    keel_slice_char head = in->proto_array ? in->proto_elem : in->proto_concrete;
    char *txt = emit_shared_scratch(e, head.len + 2);
    if (!txt) return;
    size_t w = 0;
    emit_roles_put(txt, &w, head.ptr, head.len);
    emit_roles_put(txt, &w, in->proto_byref && !in->proto_array ? " *" : " ", in->proto_byref && !in->proto_array ? 2 : 1);
    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok_off(ast, x) - at, .text = txt, .text_len = w });
    if (in->proto_array)
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, x), .skip = 0,
            .text = "[], size_t keel__N", .text_len = 18 });
}

void emit_roles_edits_roles(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (!emit_roles_has_params(ast, fn)) return;
    size_t close = emit_roles_params_close(fn);


    for (size_t i = fn->first; i < close; i++) {
        KToken t = emit_shared_tok(ast, i);
        size_t at = emit_shared_tok_off(ast, i);
        if (!emit_roles_is_role(t) || at < a || at >= b) continue;
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = t.len + emit_roles_blanks_after(ast, i) });
    }


    char suf[8];
    keel_slice_char rank;
    size_t sl = e->inst && emit_instances_rank_suffix(e, fn, &rank) ? 0 : emit_roles_arity_suffix(ast, fn, suf);
    size_t after = emit_shared_tok_end(ast, fn->name_first);
    if (sl && after >= a && after <= b) {
        char *txt = emit_shared_scratch(e, sl);
        if (!txt) return;
        memcpy(txt, suf, sl);
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = after, .skip = 0, .text = txt, .text_len = sl });
    }
    if (e->inst && e->inst->proto_fn.len) emit_roles_proto_edits(e, fn, a, b, ed, cnt);


    for (size_t i = fn->name_first + 2; i + 1 < close + 1; i++) {
        if (!emit_shared_text_is(emit_shared_tok(ast, i), "type") || !token_is_ident(emit_shared_tok(ast, i + 1))) continue;
        KToken x = emit_shared_tok(ast, i + 1);
        size_t at = emit_shared_tok_off(ast, i);
        keel_slice_char sel;
        if (e->inst && emit_instances_binder_arg(e, x, &sel)) {


            size_t to = emit_shared_tok_end(ast, i + 1);
            if (emit_shared_text_is(emit_shared_tok(ast, i + 2), ",")) to = emit_shared_tok_off(ast, i + 3);
            if (at >= a && at < b) emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = to - at });
            continue;
        }
        if (at >= a && at < b) {
            char *txt = emit_shared_scratch(e, 2 * (13 + x.len + 6) + 2);
            if (!txt) return;
            size_t w = 0;
            emit_roles_put(txt, &w, "size_t keel__", 13); emit_roles_put(txt, &w, x.ptr, x.len); emit_roles_put(txt, &w, "_size, ", 7);
            emit_roles_put(txt, &w, "size_t keel__", 13); emit_roles_put(txt, &w, x.ptr, x.len); emit_roles_put(txt, &w, "_align", 6);
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok_end(ast, i + 1) - at, .text = txt, .text_len = w });
        }

        for (size_t r = fn->first; r + 1 < fn->name_first; r++) {
            KToken rt = emit_shared_tok(ast, r);
            size_t rat = emit_shared_tok_off(ast, r);
            if (rt.len == x.len && memcmp(rt.ptr, x.ptr, x.len) == 0 && emit_shared_text_is(emit_shared_tok(ast, r + 1), "*") && rat >= a && rat < b)
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = rat, .skip = rt.len, .text = "void", .text_len = 4 });
        }



        if (fn->body_first != SIZE_MAX && fn->body_first > 0) {
            bool size_read = false, align_read = false, other = false;
            for (size_t j = fn->body_first; j < fn->end; j++) {
                KToken w0 = emit_shared_tok(ast, j);
                if (!(w0.len == x.len && memcmp(w0.ptr, x.ptr, x.len) == 0)) continue;
                KToken pre = emit_shared_tok(ast, j - 2);
                bool wrapped = emit_shared_text_is(emit_shared_tok(ast, j - 1), "(") && emit_shared_text_is(emit_shared_tok(ast, j + 1), ")");
                if (wrapped && emit_shared_text_is(pre, "sizeof")) size_read = true;
                else if (wrapped && (emit_shared_text_is(pre, "alignof") || emit_shared_text_is(pre, "_Alignof"))) align_read = true;
                else other = true;
            }
            size_t bat = emit_shared_tok_end(ast, fn->body_first - 1);
            if (!other && (!size_read || !align_read) && bat >= a && bat < b) {
                char *txt = emit_shared_scratch(e, 2 * (13 + x.len + 7));
                if (!txt) return;
                size_t w = 0;
                if (!size_read) { emit_roles_put(txt, &w, " (void)keel__", 13); emit_roles_put(txt, &w, x.ptr, x.len); emit_roles_put(txt, &w, "_size;", 6); }
                if (!align_read) { emit_roles_put(txt, &w, " (void)keel__", 13); emit_roles_put(txt, &w, x.ptr, x.len); emit_roles_put(txt, &w, "_align;", 7); }
                emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = bat, .skip = 0, .text = txt, .text_len = w });
            }
        }

        for (size_t j = fn->body_first; j != SIZE_MAX && j + 3 < fn->end; j++) {
            KToken w0 = emit_shared_tok(ast, j), w2 = emit_shared_tok(ast, j + 2);
            bool sz = emit_shared_text_is(w0, "sizeof"), al = emit_shared_text_is(w0, "alignof") || emit_shared_text_is(w0, "_Alignof");
            if (!(sz || al) || !emit_shared_text_is(emit_shared_tok(ast, j + 1), "(") || !emit_shared_text_is(emit_shared_tok(ast, j + 3), ")")) continue;
            if (w2.len != x.len || memcmp(w2.ptr, x.ptr, x.len) != 0) continue;
            size_t jat = emit_shared_tok_off(ast, j);
            if (jat < a || jat >= b) continue;
            char *txt = emit_shared_scratch(e, 6 + x.len + 6);
            if (!txt) return;
            size_t w = 0;
            emit_roles_put(txt, &w, "keel__", 6); emit_roles_put(txt, &w, x.ptr, x.len);
            if (sz) emit_roles_put(txt, &w, "_size", 5); else emit_roles_put(txt, &w, "_align", 6);
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = jat, .skip = emit_shared_tok_end(ast, j + 3) - jat, .text = txt, .text_len = w });
        }
    }
}



static bool emit_roles_param_name(const KAst *ast, const KAstNode *fn, size_t k, KToken *name, KToken *binder) {
    size_t open = fn->name_first + 1, close = emit_roles_params_close(fn), q = 0, depth = 0, start = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        KToken t = emit_shared_tok(ast, i);
        bool end = i == close || (depth == 0 && emit_shared_text_is(t, ","));
        if (!end) {
            if (emit_shared_text_is(t, "(") || emit_shared_text_is(t, "[")) depth++;
            else if (emit_shared_text_is(t, ")") || emit_shared_text_is(t, "]")) depth--;
            continue;
        }
        if (q++ == k) {
            binder->len = 0;
            name->len = 0;
            size_t d = 0;
            for (size_t j = start; j < i; j++) {
                KToken x = emit_shared_tok(ast, j);
                if (emit_shared_text_is(x, "[")) { d++; continue; }
                if (emit_shared_text_is(x, "]")) { d--; continue; }
                if (!token_is_ident(x)) continue;
                if (d == 0) *name = x;
                else if (j + 1 < i && (emit_shared_text_is(emit_shared_tok(ast, j + 1), "]") || emit_shared_text_is(emit_shared_tok(ast, j + 1), ",")) &&
                         emit_shared_text_is(emit_shared_tok(ast, start), "array") && binder->len == 0) *binder = x;
            }
            return name->len > 0;
        }
        start = i + 1;
    }
    return false;
}

void emit_roles_edits_range_check(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (fn->body_first == SIZE_MAX || !emit_roles_has_params(ast, fn) ||
        !emit_shared_text_is(emit_shared_tok(ast, fn->name_first), "as_slice") || emit_roles_count_params(ast, fn) != 3) return;
    size_t brace = fn->body_first - 1;
    size_t at = emit_shared_tok_end(ast, brace);
    const char *src = ast->source.ptr;
    size_t nl = at;
    while (nl < ast->source.len && (src[nl] == ' ' || src[nl] == '\t')) nl++;
    if (nl >= ast->source.len || src[nl] != '\n') return;
    KToken x, pa, pb, bx, unused;
    if (!emit_roles_param_name(ast, fn, 0, &x, &bx) || !emit_roles_param_name(ast, fn, 1, &pa, &unused) || !emit_roles_param_name(ast, fn, 2, &pb, &unused)) return;
    char len_buf[NAME_CAP];
    size_t ll;
    if (bx.len) {
        if (bx.len + 6 > sizeof len_buf) return;
        memcpy(len_buf, "keel__", 6); memcpy(len_buf + 6, bx.ptr, bx.len); ll = 6 + bx.len;
    } else {
        size_t pl;
        if (e->inst) {
            pl = e->inst->symbol.len;
            if (pl + 8 + 2 + x.len + 1 > sizeof len_buf) return;
            memcpy(len_buf, e->inst->symbol.ptr, pl);
            memcpy(len_buf + pl, "_length", 7); pl += 7;
        } else {
            pl = emit_mangle_decl(e->module, emit_roles_k_diag_text_len("length", 6), false, (keel_slice_char){ sizeof len_buf, len_buf });
            if (pl + 2 + x.len + 1 > sizeof len_buf) return;
        }
        len_buf[pl++] = '(';
        memcpy(len_buf + pl, x.ptr, x.len); pl += x.len;
        len_buf[pl++] = ')';
        ll = pl;
    }


    size_t ln = emit_shared_line_at(e, emit_shared_tok_off(ast, brace));
    char lnum[24];
    size_t lw = 0;
    { char rev[24]; size_t v = ln, d = 0; do { rev[d++] = (char)('0' + v % 10); v /= 10; } while (v); while (d) lnum[lw++] = rev[--d]; }
    static const char head[] = "    KEEL_CHECK(", tail[] = ", \"range-index-out-of-bounds\");";
    size_t n = 1 + lw + 1 + sizeof head - 1 + pa.len + 4 + pb.len + 4 + pb.len + 4 + ll + sizeof tail - 1;
    char *txt = emit_shared_scratch(e, n);
    if (!txt) return;
    size_t w = 0;
    emit_roles_put(txt, &w, "L", 1); emit_roles_put(txt, &w, lnum, lw); emit_roles_put(txt, &w, "|", 1);
    emit_roles_put(txt, &w, head, sizeof head - 1);
    emit_roles_put(txt, &w, pa.ptr, pa.len); emit_roles_put(txt, &w, " <= ", 4); emit_roles_put(txt, &w, pb.ptr, pb.len);
    emit_roles_put(txt, &w, " && ", 4); emit_roles_put(txt, &w, pb.ptr, pb.len); emit_roles_put(txt, &w, " <= ", 4);
    emit_roles_put(txt, &w, len_buf, ll);
    emit_roles_put(txt, &w, tail, sizeof tail - 1);


    size_t at2 = nl + 1;
    if (at2 < a || at2 >= b) return;
    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_LINES, .at = at2, .skip = 0, .text = txt, .text_len = w });
}
