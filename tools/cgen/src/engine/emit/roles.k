/*
   FILE: roles.k
   DESC: What a function signature says to keel and not to C
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/roles.k — what a function signature says to keel and not to C
 * (emit_internal.h; codegen design E5: one file per construction). Lowers:
 *   - the roles `child`, `parent`, `invalidates` (spec §4.3): the word goes;
 *   - `[[nodiscard]]` on a function that returns a `child` pointer (backend §5.2,
 *     rule 5; C23 only, §9.1);
 *   - the erased `type T` parameter (backend §5.16, rule 1): two `size_t`
 *     parameters, `sizeof(T)` and `alignof(T)` in the body read them, and a
 *     `T *` return is `void *`;
 *   - the arity suffix of a function of the module declared in more than one
 *     arity (backend §2.1.1, rules 1, 2, 4 and 5);
 *   - the range check the backend writes at the top of a three-parameter
 *     `as_slice` (backend §5.17, rule 7a). */
module emit.roles;
import emit.shared;
import emit.mangle;
import_c <string.h>;
import_c "engine/emit/emit_types.h";

/* appends `n` bytes of `s` at buf[*w] */
priv void put(char *buf, size_t *w, const char *s, size_t n) { memcpy(buf + *w, s, n); *w += n; }

priv keel_slice_char k_diag_text_len(const char *s, size_t n) { return (keel_slice_char){ n, (char *)s }; }

priv bool is_role(KToken t) {
    return emit.shared.text_is(t, "child") || emit.shared.text_is(t, "parent") || emit.shared.text_is(t, "invalidates") ||
           emit.shared.text_is(t, "consumes");
}

priv size_t blanks_after(const KAst *ast, size_t i) {
    size_t p = emit.shared.tok_end(ast, i), lim = emit.shared.tok_off(ast, i + 1);
    const char *s = ast->source.ptr;
    while (p < lim && (s[p] == ' ' || s[p] == '\t')) p++;
    return p - emit.shared.tok_end(ast, i);
}

/* the `)` that closes the parameter list of `fn` */
priv size_t params_close(const KAstNode *fn) {
    return fn->body_first == SIZE_MAX ? fn->end - 2 : fn->body_first - 2;
}

/* the number of parameters written: a `(void)` or `()` has none; a `type T` is one */
priv size_t count_params(const KAst *ast, const KAstNode *fn) {
    size_t open = fn->name_first + 1, close = params_close(fn);
    if (open >= close) return 0;
    if (close == open + 2 && emit.shared.text_is(emit.shared.tok(ast, open + 1), "void")) return 0;
    if (close == open + 1) return 0;
    size_t n = 1, depth = 0;
    for (size_t i = open + 1; i < close; i++) {
        KToken t = emit.shared.tok(ast, i);
        if (emit.shared.text_is(t, "(") || emit.shared.text_is(t, "[") || emit.shared.text_is(t, "{")) depth++;
        else if (emit.shared.text_is(t, ")") || emit.shared.text_is(t, "]") || emit.shared.text_is(t, "}")) depth--;
        else if (depth == 0 && emit.shared.text_is(t, ",")) n++;
    }
    return n;
}


priv bool has_params(const KAst *ast, const KAstNode *fn) {
    return fn->kind == K_AST_FUNCTION && !fn->is_draft && fn->end >= 2 &&
           fn->name_first < fn->name_end && emit.shared.text_is(emit.shared.tok(ast, fn->name_first + 1), "(") &&
           emit.shared.text_is(emit.shared.tok(ast, params_close(fn)), ")");
}

size_t param_count(const KAst *ast, const KAstNode *fn) { return has_params(ast, fn) ? count_params(ast, fn) : 0; }

bool name_overloaded(const KAst *ast, const char *name, size_t len) {
    bool seen = false;
    size_t first = 0;
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *o = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (!has_params(ast, o)) continue;
        KToken t = emit.shared.tok(ast, o->name_first);
        if (t.len != len || memcmp(t.ptr, name, len) != 0) continue;
        size_t c = count_params(ast, o);
        if (!seen) { first = c; seen = true; }
        else if (c != first) return true;
    }
    return false;
}

size_t arity_suffix(const KAst *ast, const KAstNode *fn, char *out) {
    out[0] = '\0';
    if (!has_params(ast, fn)) return 0;
    size_t mine = count_params(ast, fn);
    if (mine < 2) return 0;   /* only the container: no suffix (rule 2) */
    KToken name = emit.shared.tok(ast, fn->name_first);
    if (!name_overloaded(ast, name.ptr, name.len)) return 0;
    size_t v = mine - 1, digits = 0;
    char rev[8];
    do { rev[digits++] = (char)('0' + v % 10); v /= 10; } while (v && digits < 7);
    for (size_t i = 0; i < digits; i++) out[i] = rev[digits - 1 - i];
    out[digits] = '\0';
    return digits;
}

bool nodiscard(const KAst *ast, const KAstNode *fn) {
    if (!has_params(ast, fn)) return false;
    bool child = false;
    for (size_t i = fn->first; i < fn->name_first; i++) {
        if (emit.shared.text_is(emit.shared.tok(ast, i), "child")) child = true;
        else if (child && emit.shared.text_is(emit.shared.tok(ast, i), "*")) return true;
    }
    return false;
}

/* A function over a protocol, on one concrete type (backend §5.19, rules 1 and 2):
 * the concrete type after the name, and the protocol parameter `Proto C x` as
 * the type's value is passed */
priv void proto_edits(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const KEmitInstance *in = e->inst;
    size_t after = emit.shared.tok_end(ast, fn->name_first);
    if (after >= a && after <= b) {
        char *txt = emit.shared.scratch(e, 1 + in->proto_concrete.len);
        if (!txt) return;
        size_t w = 0;
        put(txt, &w, "_", 1); put(txt, &w, in->proto_concrete.ptr, in->proto_concrete.len);
        emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = after, .skip = 0, .text = txt, .text_len = w });
    }
    size_t p0 = fn->name_first + 2;                                   /* `Proto C x`, or `Proto x` (spec §4.14: the alias is optional) */
    if (emit.shared.text_is(emit.shared.tok(ast, p0), "parent") || emit.shared.text_is(emit.shared.tok(ast, p0), "child")) p0++;
    /* no alias: the parameter's name is the next token, and ends it (`,` or `)` follows) */
    bool no_alias = emit.shared.text_is(emit.shared.tok(ast, p0 + 2), ",") || emit.shared.text_is(emit.shared.tok(ast, p0 + 2), ")");
    size_t x = no_alias ? p0 + 1 : p0 + 2;
    size_t at = emit.shared.tok_off(ast, p0);
    if (at < a || at >= b || !token_is_ident(emit.shared.tok(ast, x))) return;
    keel_slice_char head = in->proto_array ? in->proto_elem : in->proto_concrete;
    char *txt = emit.shared.scratch(e, head.len + 2);
    if (!txt) return;
    size_t w = 0;
    put(txt, &w, head.ptr, head.len);
    put(txt, &w, in->proto_byref && !in->proto_array ? " *" : " ", in->proto_byref && !in->proto_array ? 2 : 1);
    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit.shared.tok_off(ast, x) - at, .text = txt, .text_len = w });
    if (in->proto_array)
        emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_end(ast, x), .skip = 0,
            .text = "[], size_t keel__N", .text_len = 18 });
}

void edits_roles(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (!has_params(ast, fn)) return;
    size_t close = params_close(fn);

    /* the roles */
    for (size_t i = fn->first; i < close; i++) {
        KToken t = emit.shared.tok(ast, i);
        size_t at = emit.shared.tok_off(ast, i);
        if (!is_role(t) || at < a || at >= b) continue;
        emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = t.len + blanks_after(ast, i) });
    }

    /* the arity suffix, after the renamed name */
    char suf[8];
    keel_slice_char rank;
    size_t sl = e->inst && emit_instances_rank_suffix(e, fn, &rank) ? 0 : arity_suffix(ast, fn, suf);
    size_t after = emit.shared.tok_end(ast, fn->name_first);
    if (sl && after >= a && after <= b) {
        char *txt = emit.shared.scratch(e, sl);
        if (!txt) return;
        memcpy(txt, suf, sl);
        emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = after, .skip = 0, .text = txt, .text_len = sl });
    }
    if (e->inst && e->inst->proto_fn.len) proto_edits(e, fn, a, b, ed, cnt);

    /* `type T`: sized and aligned */
    for (size_t i = fn->name_first + 2; i + 1 < close + 1; i++) {
        if (!emit.shared.text_is(emit.shared.tok(ast, i), "type") || !token_is_ident(emit.shared.tok(ast, i + 1))) continue;
        KToken x = emit.shared.tok(ast, i + 1);
        size_t at = emit.shared.tok_off(ast, i);
        keel_slice_char sel;
        if (e->inst && emit_instances_binder_arg(e, x, &sel)) {
            /* selection (backend §5.16, rule 3): the parameter leaves the signature,
             * with the comma and the blanks after it */
            size_t to = emit.shared.tok_end(ast, i + 1);
            if (emit.shared.text_is(emit.shared.tok(ast, i + 2), ",")) to = emit.shared.tok_off(ast, i + 3);
            if (at >= a && at < b) emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = to - at });
            continue;
        }
        if (at >= a && at < b) {
            char *txt = emit.shared.scratch(e, 2 * (13 + x.len + 6) + 2);
            if (!txt) return;
            size_t w = 0;
            put(txt, &w, "size_t keel__", 13); put(txt, &w, x.ptr, x.len); put(txt, &w, "_size, ", 7);
            put(txt, &w, "size_t keel__", 13); put(txt, &w, x.ptr, x.len); put(txt, &w, "_align", 6);
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit.shared.tok_end(ast, i + 1) - at, .text = txt, .text_len = w });
        }
        /* `X *` in the return type is `void *` */
        for (size_t r = fn->first; r + 1 < fn->name_first; r++) {
            KToken rt = emit.shared.tok(ast, r);
            size_t rat = emit.shared.tok_off(ast, r);
            if (rt.len == x.len && memcmp(rt.ptr, x.ptr, x.len) == 0 && emit.shared.text_is(emit.shared.tok(ast, r + 1), "*") && rat >= a && rat < b)
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = rat, .skip = rt.len, .text = "void", .text_len = 4 });
        }
        /* the hidden parameters the body never reads would make the C compiler warn of a valid
         * program: the opening `{` casts those to void. `sizeof(X)` reads the size, `alignof(X)`
         * the alignment; any other mention of X is taken as a read of both. */
        if (fn->body_first != SIZE_MAX && fn->body_first > 0) {
            bool size_read = false, align_read = false, other = false;
            for (size_t j = fn->body_first; j < fn->end; j++) {
                KToken w0 = emit.shared.tok(ast, j);
                if (!(w0.len == x.len && memcmp(w0.ptr, x.ptr, x.len) == 0)) continue;
                KToken pre = emit.shared.tok(ast, j - 2);
                bool wrapped = emit.shared.text_is(emit.shared.tok(ast, j - 1), "(") && emit.shared.text_is(emit.shared.tok(ast, j + 1), ")");
                if (wrapped && emit.shared.text_is(pre, "sizeof")) size_read = true;
                else if (wrapped && (emit.shared.text_is(pre, "alignof") || emit.shared.text_is(pre, "_Alignof"))) align_read = true;
                else other = true;
            }
            size_t bat = emit.shared.tok_end(ast, fn->body_first - 1);
            if (!other && (!size_read || !align_read) && bat >= a && bat < b) {
                char *txt = emit.shared.scratch(e, 2 * (13 + x.len + 7));
                if (!txt) return;
                size_t w = 0;
                if (!size_read) { put(txt, &w, " (void)keel__", 13); put(txt, &w, x.ptr, x.len); put(txt, &w, "_size;", 6); }
                if (!align_read) { put(txt, &w, " (void)keel__", 13); put(txt, &w, x.ptr, x.len); put(txt, &w, "_align;", 7); }
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = bat, .skip = 0, .text = txt, .text_len = w });
            }
        }
        /* the body: `sizeof(X)` and `alignof(X)` */
        for (size_t j = fn->body_first; j != SIZE_MAX && j + 3 < fn->end; j++) {
            KToken w0 = emit.shared.tok(ast, j), w2 = emit.shared.tok(ast, j + 2);
            bool sz = emit.shared.text_is(w0, "sizeof"), al = emit.shared.text_is(w0, "alignof") || emit.shared.text_is(w0, "_Alignof");
            if (!(sz || al) || !emit.shared.text_is(emit.shared.tok(ast, j + 1), "(") || !emit.shared.text_is(emit.shared.tok(ast, j + 3), ")")) continue;
            if (w2.len != x.len || memcmp(w2.ptr, x.ptr, x.len) != 0) continue;
            size_t jat = emit.shared.tok_off(ast, j);
            if (jat < a || jat >= b) continue;
            char *txt = emit.shared.scratch(e, 6 + x.len + 6);
            if (!txt) return;
            size_t w = 0;
            put(txt, &w, "keel__", 6); put(txt, &w, x.ptr, x.len);
            if (sz) put(txt, &w, "_size", 5); else put(txt, &w, "_align", 6);
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = jat, .skip = emit.shared.tok_end(ast, j + 3) - jat, .text = txt, .text_len = w });
        }
    }
}

/* the last identifier of parameter k (0-based) of fn: its name; and for an
 * `array ... [T N]` parameter, the binder N in *binder */
priv bool param_name(const KAst *ast, const KAstNode *fn, size_t k, KToken *name, KToken *binder) {
    size_t open = fn->name_first + 1, close = params_close(fn), q = 0, depth = 0, start = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        KToken t = emit.shared.tok(ast, i);
        bool end = i == close || (depth == 0 && emit.shared.text_is(t, ","));
        if (!end) {
            if (emit.shared.text_is(t, "(") || emit.shared.text_is(t, "[")) depth++;
            else if (emit.shared.text_is(t, ")") || emit.shared.text_is(t, "]")) depth--;
            continue;
        }
        if (q++ == k) {
            binder->len = 0;
            name->len = 0;
            size_t d = 0;
            for (size_t j = start; j < i; j++) {
                KToken x = emit.shared.tok(ast, j);
                if (emit.shared.text_is(x, "[")) { d++; continue; }
                if (emit.shared.text_is(x, "]")) { d--; continue; }
                if (!token_is_ident(x)) continue;
                if (d == 0) *name = x;
                else if (j + 1 < i && (emit.shared.text_is(emit.shared.tok(ast, j + 1), "]") || emit.shared.text_is(emit.shared.tok(ast, j + 1), ",")) &&
                         emit.shared.text_is(emit.shared.tok(ast, start), "array") && binder->len == 0) *binder = x;
            }
            return name->len > 0;
        }
        start = i + 1;
    }
    return false;
}

void edits_range_check(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (fn->body_first == SIZE_MAX || !has_params(ast, fn) ||
        !emit.shared.text_is(emit.shared.tok(ast, fn->name_first), "as_slice") || count_params(ast, fn) != 3) return;
    size_t brace = fn->body_first - 1;
    size_t at = emit.shared.tok_end(ast, brace);
    const char *src = ast->source.ptr;
    size_t nl = at;
    while (nl < ast->source.len && (src[nl] == ' ' || src[nl] == '\t')) nl++;
    if (nl >= ast->source.len || src[nl] != '\n') return;   /* the `{` ends its line */
    KToken x, pa, pb, bx, unused;
    if (!param_name(ast, fn, 0, &x, &bx) || !param_name(ast, fn, 1, &pa, &unused) || !param_name(ast, fn, 2, &pb, &unused)) return;
    char len_buf[NAME_CAP];
    size_t ll;
    if (bx.len) {                                   /* over an `array`: the binder */
        if (bx.len + 6 > sizeof len_buf) return;
        memcpy(len_buf, "keel__", 6); memcpy(len_buf + 6, bx.ptr, bx.len); ll = 6 + bx.len;
    } else {                                        /* the `length` of the container's type */
        size_t pl;
        if (e->inst) {
            pl = e->inst->symbol.len;
            if (pl + 8 + 2 + x.len + 1 > sizeof len_buf) return;
            memcpy(len_buf, e->inst->symbol.ptr, pl);
            memcpy(len_buf + pl, "_length", 7); pl += 7;
        } else {
            pl = emit.mangle.decl(e->module, k_diag_text_len("length", 6), false, (keel_slice_char){ sizeof len_buf, len_buf });
            if (pl + 2 + x.len + 1 > sizeof len_buf) return;
        }
        len_buf[pl++] = '(';
        memcpy(len_buf + pl, x.ptr, x.len); pl += x.len;
        len_buf[pl++] = ')';
        ll = pl;
    }
    /* a line of its own before the body's first line, mapped to the verb's
     * declaration (backend §6): the position the abort reports (§5.17, rule 4) */
    size_t ln = emit.shared.line_at(e, emit.shared.tok_off(ast, brace));
    char lnum[24];
    size_t lw = 0;
    { char rev[24]; size_t v = ln, d = 0; do { rev[d++] = (char)('0' + v % 10); v /= 10; } while (v); while (d) lnum[lw++] = rev[--d]; }
    static const char head[] = "    KEEL_CHECK(", tail[] = ", \"range-index-out-of-bounds\");";
    size_t n = 1 + lw + 1 + sizeof head - 1 + pa.len + 4 + pb.len + 4 + pb.len + 4 + ll + sizeof tail - 1;
    char *txt = emit.shared.scratch(e, n);
    if (!txt) return;
    size_t w = 0;
    put(txt, &w, "L", 1); put(txt, &w, lnum, lw); put(txt, &w, "|", 1);   /* EDIT_LINES: an output line of its own */
    put(txt, &w, head, sizeof head - 1);
    put(txt, &w, pa.ptr, pa.len); put(txt, &w, " <= ", 4); put(txt, &w, pb.ptr, pb.len);
    put(txt, &w, " && ", 4); put(txt, &w, pb.ptr, pb.len); put(txt, &w, " <= ", 4);
    put(txt, &w, len_buf, ll);
    put(txt, &w, tail, sizeof tail - 1);
    /* at the start of the next line: its first half is empty, and the line
     * itself follows the check without a #line, the counter is already there */
    size_t at2 = nl + 1;
    if (at2 < a || at2 >= b) return;
    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_LINES, .at = at2, .skip = 0, .text = txt, .text_len = w });
}
