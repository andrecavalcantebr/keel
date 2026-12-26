/*
   FILE: instances.k
   DESC: The headers of an instance of a generic module
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/instances.k — the headers of an instance of a generic module
 * (codegen design §7; backend §4.3.2, §4.4.1). The instance is the declarations
 * of the generic module that name a binder or a modifier (emit_generic_generic_out),
 * copied from the generic source with the binders replaced by the arguments and
 * the module's names by the instance's:
 *
 *   .type.h  the modifier, as `typedef struct <symbol> { ... } <symbol>;`;
 *   .h       the prototype of each `pub` function, then the bodies of the
 *            `pub inline` ones (`static inline`); the body of a `pub` without
 *            `inline` is the business of the module that places the instance.
 *
 * A type or a constant that names a parameter goes to the .type.h of the instance,
 * with the header's name as prefix (backend §4.3, rule 1). A `priv inline`
 * function is `static inline` in the .h, prototype and body, under the instance's
 * name (backend §4.3, rule 6).
 *
 * Refused (K_EMIT_UNSUPPORTED): a prototype or a constant that spans lines; a
 * generic module with dimension or tag binders. A modifier may span lines (its
 * line breaks stay, one `#line` for the block), and a comment inside a
 * declaration leaves the text with its blanks as written (backend §6, rule 3).
 *
 * A `priv` function that is not inline is the instance's, and not the header's:
 * its body goes to the .c of the module that places the instance, as `static`
 * (backend §4.4). */
module emit.instances;
import emit.roles;
import_c <string.h>;
import emit.decls;
import emit.generic;
import emit.lines;
import emit.mangle;
import emit.shared;
import emit.supported;
import emit.use_paths;
import emit.uses;
import emit.writer;
import_c "engine/emit/emit_types.h";
import_c "engine/islands.h";   /* the instance read again (parser_islands_collect_instance) */
#define EM_DASH "\xE2\x80\x94"  /* U+2014: the dash of every header comment */

priv bool same_text(KToken a, KToken b) { return a.len == b.len && memcmp(a.ptr, b.ptr, a.len) == 0; }

priv bool same_slice(KToken t, keel_slice_char s) { return t.len == s.len && memcmp(t.ptr, s.ptr, s.len) == 0; }

priv void raw(Emit *e, const char *s) { emit.writer.raw(&e->w, (keel_slice_char){ strlen(s), (char *)s }); }
priv void raw_slice(Emit *e, keel_slice_char s) { emit.writer.raw(&e->w, s); }

priv void put_slice(Emit *e, keel_slice_char s) { emit.shared.put_bytes(e, s.ptr, s.len); }

/* the number of tags binders of the module line */
priv size_t tags_count(const KAst *ast) {
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    size_t k = 0;
    for (size_t j = m->tags_first; j < m->tags_end; j++) {
        KToken x = emit.shared.tok(ast, j);
        if (token_is_ident(x) && !emit.shared.text_is(x, "tags")) k++;
    }
    return k;
}

/* the argument bound to the binder spelled like `t` (a dimension: its value;
 * a type: its symbol), or false */
pub bool binder_arg(const Emit *e, KToken t, keel_slice_char *arg);

pub keel_slice_char unqualified(keel_slice_char s) {
    for (;;) {
        if (s.len > 6 && memcmp(s.ptr, "const ", 6) == 0) { s.ptr += 6; s.len -= 6; continue; }
        if (s.len > 9 && memcmp(s.ptr, "volatile ", 9) == 0) { s.ptr += 9; s.len -= 9; continue; }
        return s;
    }
}
pub bool binder_arg(const Emit *e, KToken t, keel_slice_char *arg) {
    const KAst *ast = e->ast;
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    /* the arguments run in the order of the module line: tags, then types */
    size_t first[3] = { m->dim_first, m->tags_first, m->type_first }, end[3] = { m->dim_end, m->tags_end, m->type_end };
    size_t k = 0;
    for (int r = 0; r < 3; r++) {
        if (r == 1) k = 0;
        for (size_t j = first[r]; j < end[r]; j++) {
            KToken x = emit.shared.tok(ast, j);
            if (!token_is_ident(x) || emit.shared.text_is(x, "dim") || emit.shared.text_is(x, "type") || emit.shared.text_is(x, "tags")) continue;
            if (same_text(x, t)) {
                if (r == 0) {
                    if (k >= e->inst->dimc) return false;
                    *arg = e->inst->dim[k];
                    return true;
                }
                if (k >= e->inst->argc) return false;
                *arg = e->inst->arg[k];
                /* a type argument as C writes it (`const char`), when the closure has it */
                if (e->inst->arg_spell[k].len) *arg = e->inst->arg_spell[k];
                return true;
            }
            k++;
        }
        if (r == 1) k = tags_count(ast);
    }
    return false;
}

/* the number of binders in [first, end) of the module line */
priv size_t binders(const KAst *ast, size_t first, size_t end) {
    size_t k = 0;
    for (size_t j = first; j < end; j++) {
        KToken x = emit.shared.tok(ast, j);
        if (token_is_ident(x) && !emit.shared.text_is(x, "dim") && !emit.shared.text_is(x, "type")) k++;
    }
    return k;
}

/* The rank suffix of a vector accessor (backend §2.1.1, rule 6): the function's
 * second parameter is `size_t idx[static N]`, with N a `dim` binder, and the
 * suffix is `_<value of N>`. False for any other function. */
pub bool rank_suffix(const Emit *e, const KAstNode *fn, keel_slice_char *value) {
    const KAst *ast = e->ast;
    if (fn->kind != K_AST_FUNCTION || fn->name_first + 1 >= fn->end || !emit.shared.text_is(emit.shared.tok(ast, fn->name_first + 1), "(")) return false;
    size_t depth = 0, param = 0;
    for (size_t j = fn->name_first + 2; j + 3 < fn->end; j++) {
        KToken t = emit.shared.tok(ast, j);
        if (emit.shared.text_is(t, "(")) depth++;
        else if (emit.shared.text_is(t, ")")) { if (depth == 0) break; depth--; }
        else if (depth == 0 && emit.shared.text_is(t, ",")) param++;
        else if (param == 1 && emit.shared.text_is(t, "[") && emit.shared.text_is(emit.shared.tok(ast, j + 1), "static") &&
                 emit.shared.text_is(emit.shared.tok(ast, j + 3), "]")) {
            const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
            size_t k = 0;
            for (size_t b = m->dim_first; b < m->dim_end; b++) {
                KToken x = emit.shared.tok(ast, b);
                if (!token_is_ident(x) || emit.shared.text_is(x, "dim")) continue;
                if (same_text(x, emit.shared.tok(ast, j + 2))) {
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

/* Whether the function takes the modifier itself as the type of a parameter
 * (`const slot *s`; `slice slot s` does not: its type is the slice's), the same
 * test as the parser's receiver. In an instance that is a unit of its own, such
 * a verb carries the modifier's symbol, the others the unit's (backend §5.10, rule 1). */
pub bool verb_on_modifier(const Emit *e, const KAstNode *fn) {
    const KAst *ast = e->ast;
    if (!e->inst->unit_len) return true;
    if (fn->kind != K_AST_FUNCTION || fn->name_first + 1 >= fn->end || !emit.shared.text_is(emit.shared.tok(ast, fn->name_first + 1), "(")) return true;
    size_t depth = 0;
    bool head = true;
    for (size_t j = fn->name_first + 2; j < fn->end; j++) {
        KToken t = emit.shared.tok(ast, j);
        if (emit.shared.text_is(t, "(")) depth++;
        else if (emit.shared.text_is(t, ")")) { if (depth == 0) break; depth--; }
        else if (depth == 0 && emit.shared.text_is(t, ",")) head = true;
        else if (depth == 0 && head && !emit.shared.text_is(t, "const") && !emit.shared.text_is(t, "volatile")) {
            if (same_slice(t, e->inst->modifier)) return true;
            head = false;
        }
    }
    return false;
}

/* the last component of the module name `m` ("keel.routine" -> "routine") */
priv keel_slice_char last_component(keel_slice_char m) {
    size_t last = m.len;
    while (last > 0 && m.ptr[last - 1] != '.') last--;
    return (keel_slice_char){ m.len - last, m.ptr + last };
}

/* Whether `n` is the typedef that names the instance's unit: a typedef spelled
 * like the module's last component, as `routine` in keel.routine (backend §5.10,
 * rule 1). Any other typedef of a generic module is a declaration of the
 * instance, named by its header (backend §4.3, rule 1). */
priv bool unit_typedef(const KAst *ast, const KAstNode *n, keel_slice_char m) {
    if (n->kind != K_AST_TYPE || n->name_first >= n->name_end) return false;
    KToken t = emit.shared.tok(ast, n->name_first);
    keel_slice_char last = last_component(m);
    return t.len == last.len && memcmp(t.ptr, last.ptr, t.len) == 0;
}

pub bool is_unit_typedef(const Emit *e, const KAstNode *d) {
    return e->inst && unit_typedef(e->ast, d, e->inst->module);
}

pub size_t unit_symbol(const KAst *user, const KClosure *c, char *buf, size_t cap) {
    if (!c->module || !c->module->ast || !c->modifier.len || !emit.generic.module_is_generic(c->module->ast)) return 0;
    const KAst *g = c->module->ast;
    keel_slice_char m = c->module->name;
    size_t last = m.len;
    while (last > 0 && m.ptr[last - 1] != '.') last--;
    if (m.len - last == c->modifier.len && memcmp(m.ptr + last, c->modifier.ptr, c->modifier.len) == 0) return 0;
    bool typedefs = false;
    for (size_t i = 0; i < g->nodes.len && !typedefs; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&g->nodes, i);
        typedefs = unit_typedef(g, n, m) && emit.generic.generic_out(g, n);
    }
    if (!typedefs) return 0;
    size_t n = emit.mangle.module_name(m, (keel_slice_char){ cap, buf });
    for (size_t k = 0; k < c->argc && n <= cap; k++) {
        if (n + 1 + c->arg_len[k] > cap) return 0;
        buf[n++] = '_';
        memcpy(buf + n, user->closure_text.ptr + c->arg_text[k], c->arg_len[k]);
        n += c->arg_len[k];
    }
    return n <= cap ? n : 0;
}

pub keel_slice_char closure_file_symbol(const KAst *user, const KClosure *c, char *buf, size_t cap) {
    size_t n = unit_symbol(user, c, buf, cap);
    return n ? (keel_slice_char){ n, buf } : (keel_slice_char){ c->symbol_len, (char *)c->symbol };
}

/* token `i` of the generic source, as the instance spells it; in the fields of
 * the modifier (`fields`) a name is a member, and only a type is renamed */
priv void put_token(Emit *e, size_t i, bool fields) {
    const KAst *ast = e->ast;
    KToken t = emit.shared.tok(ast, i);
    bool member = i > 0 && (emit.shared.text_is(emit.shared.tok(ast, i - 1), ".") || emit.shared.text_is(emit.shared.tok(ast, i - 1), "->"));
    keel_slice_char arg;
    if (!member && token_is_ident(t)) {
        if (binder_arg(e, t, &arg)) { put_slice(e, arg); return; }
        if (same_slice(t, e->inst->modifier)) { put_slice(e, e->inst->symbol); return; }
        const KAstNode *d = emit.shared.declared_at(e, i);
        if (d && fields && d->kind != K_AST_TYPE && d->kind != K_AST_TAGS) d = NULL;
        if (d) {
            if (emit.generic.generic_out(ast, d) && is_unit_typedef(e, d)) {
                put_slice(e, k_emit_unit(e->inst));   /* the unit's own typedef (backend §5.10) */
            } else if (emit.generic.generic_out(ast, d)) {
                put_slice(e, d->kind == K_AST_FUNCTION && !verb_on_modifier(e, d) ? k_emit_unit(e->inst) : e->inst->symbol);
                emit.shared.put_bytes(e, "_", 1);
                emit.shared.put_bytes(e, t.ptr, t.len);
                keel_slice_char rank;
                if (rank_suffix(e, d, &rank)) { emit.shared.put_bytes(e, "_", 1); put_slice(e, rank); }
            } else {
                emit.shared.put_mangled(e, d->name_first, d->kind == K_AST_TYPE || d->kind == K_AST_TAGS);
            }
            return;
        }
    }
    emit.shared.put_bytes(e, t.ptr, t.len);
}

/* A gap between two tokens: blanks and breaks, as written. A comment leaves its
 * text and nothing else: the blanks around it stay (backend §6, rule 3), and so
 * does the break that ends a `//` comment. A block comment over several lines
 * would drop breaks and shift the .k lines: refused. */
priv void put_gap(Emit *e, size_t g0, size_t g1) {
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
            emit.shared.put_bytes(e, s + p, 1);
            p++;
        }
    }
}

/* The tokens of `n` in the source bytes [a, b), with the gaps as written. The
 * visibility word is dropped with the blanks after it (vis_static false), or
 * becomes `static` (true). `ed` are the renames of another module's names
 * (emit_uses_edits_uses), by position: a replaced name is written whole. */
priv void put_span(Emit *e, const KAstNode *n, size_t a, size_t b, bool vis_static, const Edit *ed, size_t ned) {
    bool fields = n->kind == K_AST_MODIFIER;
    const KAst *ast = e->ast;
    size_t pos = a;
    for (size_t i = n->first; i < n->end && e->ok; i++) {
        size_t off = emit.shared.tok_off(ast, i), end = emit.shared.tok_end(ast, i);
        if (end <= a) continue;
        if (off >= b) break;
        if (i == n->first && emit.shared.is_visibility(emit.shared.tok(ast, i))) {
            if (vis_static) { put_gap(e, pos, off); emit.shared.put_bytes(e, "static", 6); }
            else if (i + 1 < n->end) { pos = emit.shared.tok_off(ast, i + 1); continue; }
            pos = end;
            continue;
        }
        /* a name the generic declares for its instances (the typedef) is the unit's, whatever
           island the parser put there */
        const KAstNode *own = emit.shared.declared_at(e, i);
        size_t x = own && emit.generic.generic_out(ast, own) ? ned : 0;
        while (x < ned && !(ed[x].at == off && (ed[x].kind == EDIT_TEXT || ed[x].kind == EDIT_DROP) && ed[x].skip > 0)) x++;
        if (x < ned) {
            put_gap(e, pos, off);
            if (ed[x].kind == EDIT_TEXT) emit.shared.put_bytes(e, ed[x].text, ed[x].text_len);
            pos = off + ed[x].skip;
            while (i + 1 < n->end && emit.shared.tok_off(ast, i + 1) < pos) i++;
            continue;
        }
        put_gap(e, pos, off);
        put_token(e, i, fields);
        pos = end;
    }
    if (e->ok && pos < b) put_gap(e, pos, b);
}

priv bool one_line(const Emit *e, size_t a, size_t b) {
    return memchr(e->ast->source.ptr + a, '\n', b - a) == NULL;
}

/* writes e->buf as the .k line `ln`, and empties it */
priv void flush(Emit *e, size_t ln) {
    if (e->ok && !emit.writer.at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    e->n = 0;
}

/* `pub modifier stack byref { ... }` -> `typedef struct S { ... } S;` */
priv void emit_modifier(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t open = n->first, close = n->end;
    while (open < n->end && !emit.shared.text_is(emit.shared.tok(ast, open), "{")) open++;
    while (close > open && !emit.shared.text_is(emit.shared.tok(ast, close - 1), "}")) close--;
    if (open >= n->end || close <= open + 1) { e->ok = false; return; }
    /* between the name and the `{` only `byref` */
    for (size_t j = n->name_first + 1; j < open; j++)
        if (!emit.shared.text_is(emit.shared.tok(ast, j), "byref")) { e->ok = false; return; }
    size_t a = emit.shared.tok_off(ast, open), b = emit.shared.tok_end(ast, close - 1);
    e->at_line = emit.shared.line_at(e, a);
    Edit ed[MAX_EDITS];
    size_t ned = 0;
    emit.uses.edits_uses(e, n, a, b, ed, &ned);
    emit.arrays.edits_struct_arrays(e, n, a, b, ed, &ned);
    emit.shared.sort_edits(ed, 0, ned);
    e->n = 0;
    emit.shared.put_bytes(e, "typedef struct ", 15);
    put_slice(e, e->inst->symbol);
    emit.shared.put_bytes(e, " ", 1);
    /* a value field of a binder bound to `void` is omitted, with the blanks
     * after it (spec §4.3, rule 11); `T *field` stays */
    size_t from = a;
    for (size_t j = open + 1; j + 2 < close && e->ok; j++) {
        keel_slice_char arg;
        KToken t = emit.shared.tok(ast, j);
        if (!token_is_ident(t) || !binder_arg(e, t, &arg) || arg.len != 4 || memcmp(arg.ptr, "void", 4) != 0) continue;
        if (!token_is_ident(emit.shared.tok(ast, j + 1)) || !emit.shared.text_is(emit.shared.tok(ast, j + 2), ";")) continue;
        put_span(e, n, from, emit.shared.tok_off(ast, j), false, ed, ned);
        from = emit.shared.tok_off(ast, j + 3);
    }
    put_span(e, n, from, b, false, ed, ned);
    emit.shared.put_bytes(e, " ", 1);
    put_slice(e, e->inst->symbol);
    emit.shared.put_bytes(e, ";\n", 2);
    flush(e, emit.shared.line_at(e, emit.shared.first_off(e, n)));
}

/* `pub typedef corot (*routine)(C *ctx);` -> the same line: no visibility word, the
 * binders replaced, the module's names by the instance's */
priv void emit_typedef(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t a = emit.shared.first_off(e, n), b = emit.shared.last_end(e, n);
    if (!one_line(e, a, b)) { e->ok = false; return; }
    Edit ed[MAX_EDITS];
    size_t ned = 0;
    emit.uses.edits_uses(e, n, a, b, ed, &ned);
    emit.arrays.edits_struct_arrays(e, n, a, b, ed, &ned);
    emit.shared.sort_edits(ed, 0, ned);
    e->n = 0;
    /* `typedef struct { … } Name;`: the anonymous struct takes the tag of its first
     * declarator (backend §2.1, rule 6), the instance's name for it */
    size_t s = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
    bool anonymous = s + 2 < n->end && emit.shared.text_is(emit.shared.tok(ast, s), "typedef") &&
                     (emit.shared.text_is(emit.shared.tok(ast, s + 1), "struct") || emit.shared.text_is(emit.shared.tok(ast, s + 1), "union")) && emit.shared.text_is(emit.shared.tok(ast, s + 2), "{") &&
                     n->name_first < n->name_end;
    if (anonymous) {
        size_t cut = emit.shared.tok_end(ast, s + 1);
        put_span(e, n, a, cut, false, ed, ned);
        emit.shared.put_bytes(e, " ", 1);
        put_token(e, n->name_first, false);
        emit.shared.put_bytes(e, " ", 1);
        put_span(e, n, emit.shared.tok_off(ast, s + 2), b, false, ed, ned);
    } else {
        put_span(e, n, a, b, false, ed, ned);
    }
    emit.shared.put_bytes(e, "\n", 1);
    flush(e, emit.shared.line_at(e, a));
}

/* `constexpr T N = INIT;` of the generic, as the instance's constant (backend §4.3,
 * rule 1): under C23 the declaration with the instance's name; under C11 the form
 * of §9.2, a macro of that name and the checking object, both on its line. */
priv void emit_constexpr(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t a = emit.shared.first_off(e, n), b = emit.shared.last_end(e, n);
    if (!one_line(e, a, b)) { e->ok = false; return; }
    e->n = 0;
    if (e->opt.c23) {
        put_span(e, n, a, b, false, NULL, 0);
        emit.shared.put_bytes(e, "\n", 1);
        flush(e, emit.shared.line_at(e, a));
        return;
    }
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0) + 1;   /* past `constexpr` */
    size_t ts = emit.shared.tok_off(ast, k), te = emit.shared.tok_off(ast, n->name_first);
    while (te > ts && (ast->source.ptr[te - 1] == ' ' || ast->source.ptr[te - 1] == '\t')) te--;
    bool paren = n->end - 2 > n->name_first + 2;   /* the INIT is more than one token */
    size_t ia = emit.shared.tok_off(ast, n->name_first + 2), ib = emit.shared.tok_end(ast, n->end - 2);
    size_t ln = emit.shared.line_at(e, a);
    emit.shared.put_bytes(e, "#define ", 8);
    put_token(e, n->name_first, false);
    emit.shared.put_bytes(e, " ((", 3);
    emit.shared.put_bytes(e, ast->source.ptr + ts, te - ts);
    emit.shared.put_bytes(e, ")", 1);
    if (paren) emit.shared.put_bytes(e, "(", 1);
    put_span(e, n, ia, ib, false, NULL, 0);
    if (paren) emit.shared.put_bytes(e, ")", 1);
    emit.shared.put_bytes(e, ")\n", 2);
    flush(e, ln);
    emit.shared.put_bytes(e, "static const ", 13);
    emit.shared.put_bytes(e, ast->source.ptr + ts, te - ts);
    emit.shared.put_bytes(e, " ", 1);
    put_token(e, n->name_first, false);
    emit.shared.put_bytes(e, "__chk = ", 8);
    if (paren) emit.shared.put_bytes(e, "(", 1);
    put_span(e, n, ia, ib, false, NULL, 0);
    if (paren) emit.shared.put_bytes(e, ")", 1);
    emit.shared.put_bytes(e, "; _Static_assert(sizeof(", 24);
    put_token(e, n->name_first, false);
    emit.shared.put_bytes(e, "__chk) > 0, \"constexpr\");\n", 26);
    flush(e, ln);
}

/* the declarations of the generic that name a parameter, and go to the .type.h of
 * the instance, in the order of the source (backend §4.3, rule 1): a constant, a
 * typedef or the modifier */
/* a file-level `static_assert` of the generic module that names a binder: a check of the
 * instance's own values (`W <= 8 * sizeof(T)`), written once and carried into every instance */
priv bool is_static_assert(const KAst *ast, const KAstNode *n) {
    return n->kind == K_AST_OPAQUE && n->first < n->end && emit.shared.text_is(emit.shared.tok(ast, n->first), "static_assert");
}

priv bool type_h_node(const KAst *ast, const KAstNode *n) {
    return emit.generic.generic_out(ast, n) && (n->kind == K_AST_TYPE || n->kind == K_AST_CONSTEXPR || is_static_assert(ast, n));
}

/* whether an earlier node of the tree shares the span of `n` (the declarators of
 * one declaration, `typedef struct {…} P, *PP;`): the first one writes it all */
priv bool shares_earlier_span(const KAst *ast, const KAstNode *n) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (d == n) return false;
        if (d->first == n->first) return true;
    }
    return false;
}

priv bool is_function_with_body(const Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    return n->kind == K_AST_FUNCTION && n->body_first != (size_t)-1 && n->body_first >= 2 &&
           emit.shared.text_is(emit.shared.tok(ast, n->body_first - 1), "{") && emit.shared.text_is(emit.shared.tok(ast, n->body_first - 2), ")");
}

/* whether the declaration is one the instance can carry */
priv bool carried(const Emit *e, const KAstNode *n) {
    if (n->kind == K_AST_MODIFIER || n->kind == K_AST_TYPE || n->kind == K_AST_CONSTEXPR || is_static_assert(e->ast, n)) return true;
    return is_function_with_body(e, n) ||
           (n->kind == K_AST_FUNCTION && n->body_first == SIZE_MAX);
}

priv bool has_modifier(const KAst *ast) {
    for (size_t i = 0; i < ast->nodes.len; i++)
        if (keel_buffer_KAstNode_ptr(&ast->nodes, i)->kind == K_AST_MODIFIER) return true;
    return false;
}

priv bool instance_supported(const Emit *e) {
    const KAst *ast = e->ast;
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    if (e->inst->argc > K_EMIT_INSTANCE_ARGS || e->inst->dimc > K_EMIT_INSTANCE_ARGS) return false;
    if (binders(ast, m->dim_first, m->dim_end) != e->inst->dimc ||
        tags_count(ast) + binders(ast, m->type_first, m->type_end) != e->inst->argc)
        return false;
    bool named = false;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->first >= n->end || !emit.generic.generic_out(ast, n) || emit.generic.other_modifier(e, n)) continue;
        if (!carried(e, n)) return false;
        /* Both ordinary and instantiated declarations must satisfy the shape
         * assumed by their emitter. Modifiers and checks have instance-only
         * forms; the other kinds use the same validation as a module. */
        if (n->kind != K_AST_MODIFIER && !is_static_assert(ast, n)) {
            const KAstNode *prev = i > 0 ? keel_buffer_KAstNode_ptr(&ast->nodes, i - 1) : NULL;
            if (!emit.supported.supported_declaration(e, n, prev)) return false;
        }
        if (n->kind == K_AST_MODIFIER) {
            if (!same_slice(emit.shared.tok(ast, n->name_first), e->inst->modifier)) return false;
            named = true;
        }
    }
    /* a generic without a modifier (`keel.array`, backend §5.2, rule 8): the
     * instance is the family of verbs of its arguments */
    return named || (!has_modifier(ast) && !e->inst->modifier.len);
}

/* How the modifier's fields hold type binder k: 0 not at all, 1 only by
 * pointer, 2 by value */
pub int binder_use(const Emit *e, size_t k);
pub int binder_use(const Emit *e, size_t k) {
    const KAst *ast = e->ast;
    const KAstNode *m = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    KToken name = {0};
    size_t q = 0;
    for (size_t j = m->type_first; j < m->type_end; j++) {
        KToken x = emit.shared.tok(ast, j);
        if (!token_is_ident(x) || emit.shared.text_is(x, "type")) continue;
        if (q++ == k) { name = x; break; }
    }
    if (!name.len) return 0;
    int use = 0;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        bool fields = n->kind == K_AST_MODIFIER || (emit.shared.is_extent(ast, n) && emit.generic.generic_out(ast, n));
        if (!fields || emit.generic.other_modifier(e, n)) continue;
        for (size_t j = n->name_first + 1; j < n->end; j++)
            if (same_text(emit.shared.tok(ast, j), name)) {
                if (j + 1 < n->end && emit.shared.text_is(emit.shared.tok(ast, j + 1), "*")) { if (use < 1) use = 1; }
                else use = 2;
            }
    }
    return use;
}

/* the argument of binder `k` as C spells it, without its qualifiers */
priv keel_slice_char arg_type(const Emit *e, size_t k) {
    return unqualified(e->inst->arg_spell[k].len ? e->inst->arg_spell[k] : e->inst->arg[k]);
}

/* the same without the `struct` of a tag reference: the name a header is found by */
priv keel_slice_char arg_name(const Emit *e, size_t k) {
    keel_slice_char s = arg_type(e, k);
    for (size_t i = 0; i < s.len; i++)
        if (s.ptr[i] == ' ') return (keel_slice_char){ s.len - i - 1, s.ptr + i + 1 };
    return s;
}

/* Whether binder k's C spelling is a bare tag reference (`struct recs_Person`, written
 * by the user as `struct Person` when naming the argument): C forward-declares a tag with
 * the keyword alone, so a field that holds it only by pointer needs no further declaration.
 * A plain name (a `typedef`, built-in or not) carries no such keyword and has no tag to
 * forward-declare — a pointer field needs its real .type.h just as a by-value one does. */
priv bool arg_is_tag_ref(const Emit *e, size_t k) {
    keel_slice_char sp = arg_type(e, k);
    return (sp.len > 7 && memcmp(sp.ptr, "struct ", 7) == 0) ||
           (sp.len > 6 && memcmp(sp.ptr, "union ", 6) == 0) ||
           (sp.len > 5 && memcmp(sp.ptr, "enum ", 5) == 0);
}

/* The other modifiers of the generic that a field of this instance's modifier
 * names (spec §4.3: a module may declare several), each spelled as the instance
 * of its own modifier with the same dimensions and arguments. By value (`pass`
 * 0) its .type.h is included; by pointer (`pass` 1) a declaration ahead is
 * enough (backend §4.3.2, rule 2). */
priv void sibling_refs(Emit *e, int pass, bool *ahead) {
    const KAst *ast = e->ast;
    if (!e->inst->modifier.len || e->inst->proto_fn.len) return;
    char own[NAME_CAP], me[NAME_CAP];
    size_t ol = emit.mangle.decl(e->inst->module, e->inst->modifier, true, (keel_slice_char){ sizeof own, own });
    if (ol > sizeof own || ol > e->inst->symbol.len) return;
    const KAstNode *m = NULL;
    for (size_t i = 0; i < ast->nodes.len && !m; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind == K_AST_MODIFIER && n->name_first < n->name_end && same_slice(emit.shared.tok(ast, n->name_first), e->inst->modifier)) m = n;
    }
    if (!m) return;
    keel_slice_char done[8];
    size_t ndone = 0;
    for (size_t j = m->name_end; j + 1 < m->end && e->ok; j++) {
        KToken t = emit.shared.tok(ast, j);
        if (!token_is_ident(t) || same_slice(t, e->inst->modifier)) continue;
        if (j > 0 && (emit.shared.text_is(emit.shared.tok(ast, j - 1), ".") || emit.shared.text_is(emit.shared.tok(ast, j - 1), "->"))) continue;
        bool pointer = emit.shared.text_is(emit.shared.tok(ast, j + 1), "*");
        if (!pointer && !token_is_ident(emit.shared.tok(ast, j + 1))) continue;   /* a type is followed by a name or a star */
        bool sibling = false;
        for (size_t i = 0; i < ast->nodes.len && !sibling; i++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
            sibling = n->kind == K_AST_MODIFIER && n->name_first < n->name_end && same_text(emit.shared.tok(ast, n->name_first), t);
        }
        bool seen = false;
        for (size_t i = 0; i < ndone; i++) seen = seen || (done[i].len == t.len && memcmp(done[i].ptr, t.ptr, t.len) == 0);
        if (!sibling || seen || ndone == sizeof done / sizeof done[0]) continue;
        done[ndone++] = (keel_slice_char){ t.len, (char *)t.ptr };
        size_t nl = emit.mangle.decl(e->inst->module, (keel_slice_char){ t.len, (char *)t.ptr }, true, (keel_slice_char){ sizeof me, me });
        size_t rest = e->inst->symbol.len - ol;
        if (nl > sizeof me || nl + rest > sizeof me) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return; }
        memcpy(me + nl, e->inst->symbol.ptr + ol, rest);
        keel_slice_char sym = { nl + rest, me };
        if (pass == 0 && !pointer) {
            char path[NAME_CAP];
            size_t pl = emit.mangle.instance_path(e->inst->module, sym, ".type.h", (keel_slice_char){ sizeof path, path });
            if (pl > sizeof path) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return; }
            raw(e, "#include \""); raw_slice(e, (keel_slice_char){ pl, path }); raw(e, "\"\n");
        } else if (pass == 1 && pointer) {
            if (!*ahead) raw(e, "\n");
            *ahead = true;
            raw(e, "typedef struct "); raw_slice(e, sym); raw(e, " "); raw_slice(e, sym); raw(e, ";\n");
        }
    }
}

priv void emit_type_header(Emit *e) {
    char path_buf[NAME_CAP], guard_buf[NAME_CAP];
    size_t pn = emit.mangle.instance_path(e->inst->module, k_emit_unit(e->inst), ".type.h", (keel_slice_char){ NAME_CAP, path_buf });
    if (pn > NAME_CAP) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return; }
    keel_slice_char path = { pn, path_buf };
    size_t gn = emit.mangle.guard(path, (keel_slice_char){ NAME_CAP, guard_buf });
    if (gn > NAME_CAP) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return; }
    keel_slice_char guard = { gn, guard_buf };

    raw(e, "/* ");
    raw_slice(e, path);
    raw(e, " " EM_DASH " generated from ");
    raw_slice(e, e->src_path);
    raw(e, e->opt.c23 ? " by cgen, C23 profile. */\n" : " by cgen, C11 profile. */\n");
    raw(e, "#ifndef "); raw_slice(e, guard);
    raw(e, "\n#define "); raw_slice(e, guard);
    raw(e, "\n\n");
    raw(e, "#include \"keel.type.h\"\n");
    /* an argument that is an instance: its .type.h when a field holds it by
     * value, a declaration ahead when only by pointer (backend §4.3.2, rule 2) */
    if (e->inst->unit_len) emit.uses.instance_type_includes(e);
    bool ahead = false;
    for (int pass = 0; pass < 2; pass++) {
        if (!e->inst->unit_len) sibling_refs(e, pass, &ahead);
        for (size_t k = 0; k < e->inst->argc && e->ok && !e->inst->unit_len; k++) {
            if (!e->inst->arg_module[k].len) {
                /* A plain type of a module (a `typedef` of `box`). By value, its .type.h. By pointer, the
                 * declaration ahead, which also lets the module that declares the type hold the
                 * instance by value; a type C cannot declare ahead (a scalar) needs its .type.h. */
                const KAstNode *mn = keel_buffer_KAstNode_ptr(&e->ast->nodes, e->ast->module);
                size_t pre = 0;   /* the `dim` and `tags` binders come before the `type` ones in the arguments */
                for (size_t j = mn->dim_first; j < mn->dim_end; j++) if (token_is_ident(emit.shared.tok(e->ast, j))) pre++;
                for (size_t j = mn->tags_first; j < mn->tags_end; j++) if (token_is_ident(emit.shared.tok(e->ast, j))) pre++;
                int bu = e->inst->user && k >= pre ? binder_use(e, k - pre) : 0;
                if (bu == 2 || (bu == 1 && !arg_is_tag_ref(e, k))) {
                    keel_slice_char arg = arg_name(e, k);
                    char name[NAME_CAP];
                    size_t al = bu == 1 ? emit.use_paths.declared_ahead(e->inst->user, arg.ptr, arg.len, name, sizeof name) : 0;
                    if (al && pass == 1) {
                        if (!ahead) raw(e, "\n");
                        ahead = true;
                        raw(e, "typedef "); raw_slice(e, (keel_slice_char){ al, name }); raw(e, " "); raw_slice(e, arg); raw(e, ";\n");
                    } else if (!al && pass == 0) {
                        size_t pl = emit.use_paths.header_of(e->inst->user, arg.ptr, arg.len, ".type.h", name, sizeof name);
                        if (pl) { raw(e, "#include \""); raw_slice(e, (keel_slice_char){ pl, name }); raw(e, "\"\n"); }
                    }
                }
                continue;
            }
            int use = binder_use(e, k);
            if (use == 2 && pass == 0) {
                char inc[NAME_CAP];
                size_t pl = emit.mangle.instance_path(e->inst->arg_module[k], k_emit_arg_file(e->inst, k), ".type.h", (keel_slice_char){ sizeof inc, inc });
                if (pl > sizeof inc) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return; }
                raw(e, "#include \""); raw_slice(e, (keel_slice_char){ pl, inc }); raw(e, "\"\n");
            } else if (use == 1 && pass == 1) {
                /* after the includes and a blank (E6, R1); the declarations that follow take no blank (R6) */
                if (!ahead) raw(e, "\n");
                ahead = true;
                raw(e, "typedef struct "); raw_slice(e, e->inst->arg[k]); raw(e, " "); raw_slice(e, e->inst->arg[k]); raw(e, ";\n");
            }
        }
        if (!e->inst->unit_len) emit.uses.instance_field_types(e, pass, &ahead);
    }
    /* without a modifier the instance defines no type: the header only
     * includes keel.type.h (backend §5.2, rule 8) */
    if (has_modifier(e->ast) && !e->inst->proto_fn.len && !ahead) raw(e, "\n");
    for (size_t i = 0; i < e->ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (n->kind == K_AST_MODIFIER && !e->inst->proto_fn.len && !emit.generic.other_modifier(e, n)) emit_modifier(e, n);
        else if (type_h_node(e->ast, n) && !shares_earlier_span(e->ast, n)) {
            if (n->kind == K_AST_CONSTEXPR) emit_constexpr(e, n);
            else if (emit.shared.is_extent(e->ast, n))
                emit.lines.emit_range(e, emit.shared.line_start(e, emit.shared.first_off(e, n)),
                                emit.shared.line_end(e, emit.shared.last_end(e, n) - 1), K_EMIT_TYPE_H);
            else emit_typedef(e, n);
        }
    }
    raw(e, "\n#endif /* "); raw_slice(e, guard); raw(e, " */\n");
}

priv bool is_base(keel_slice_char m) {
    return m.len >= 4 && memcmp(m.ptr, "keel", 4) == 0 && (m.len == 4 || m.ptr[4] == '.');
}

pub bool instance_of(const KAst *ast, const KClosure *c, KEmitInstance *inst) {
    if (c->kind != K_CLOSURE_INSTANCE || !c->module || !c->module->ast || c->argc > K_EMIT_INSTANCE_ARGS) return false;
    *inst = (KEmitInstance){ .symbol = { c->symbol_len, (char *)c->symbol }, .module = c->module->name,
                             .modifier = c->modifier, .argc = c->argc,
                             .unavailable = c->unavailable_count ? keel_buffer_KUnavailable_ptr(&ast->unavailable, c->unavailable_first) : NULL,
                             .unavailable_count = c->unavailable_count };
    for (size_t k = 0; k < c->argc; k++) {
        inst->arg[k] = (keel_slice_char){ c->arg_len[k], ast->closure_text.ptr + c->arg_text[k] };
        inst->arg_spell[k] = c->arg_spell_len[k] ? (keel_slice_char){ c->arg_spell_len[k], ast->closure_text.ptr + c->arg_spell[k] }
                                                 : inst->arg[k];
        /* an argument that is itself an instance of the closure: its module names its header */
        for (size_t q = 0; q < ast->closure.len; q++) {
            const KClosure *o = keel_buffer_KClosure_ptr(&ast->closure, q);
            if (o->kind == K_CLOSURE_INSTANCE && o->module && o->symbol_len == inst->arg[k].len &&
                memcmp(o->symbol, inst->arg[k].ptr, o->symbol_len) == 0)
            { inst->arg_module[k] = o->module->name;
              inst->arg_unit_len[k] = unit_symbol(ast, o, inst->arg_unit_buf[k], sizeof inst->arg_unit_buf[k]); }
        }
    }
    inst->user = ast;
    inst->unit_len = unit_symbol(ast, c, inst->unit_buf, sizeof inst->unit_buf);
    /* the dimensions: between "<module>_<modifier>_" and "_<args>" of the symbol */
    char pre[NAME_CAP];
    size_t pl = inst->modifier.len ? emit.mangle.decl(inst->module, inst->modifier, true, (keel_slice_char){ sizeof pre, pre })
                                   : emit.mangle.module_name(inst->module, (keel_slice_char){ sizeof pre, pre });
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

pub bool protocol_instance_of(const KClosure *c, const KModule *concrete_module,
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
            KToken t = emit.shared.tok(concrete_module->ast, j);
            if (t.len == 5 && memcmp(t.ptr, "byref", 5) == 0) out->proto_byref = true;
        }
    }
    return true;
}

/* the instances a module places with `instance`, outside the base, whose bodies go to its .c; the
 * ones it only uses (`coll.stack i32 s;`) are placed by some other module (keel-spec §4.9) */
priv bool placed(const KAst *ast, const KClosure *c) {
    if (c->origin != K_CLOSURE_WRITTEN || c->kind != K_CLOSURE_INSTANCE || !c->module || is_base(c->module->name)) return false;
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

pub bool places_instances(const KAst *ast) {
    bool any = false;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind == K_AST_INSTANCE) any = true;
    }
    return any;
}

/* a module that only places: nothing in it but `module`, `import` and `instance` */
pub bool only_places(const KAst *ast) {
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->is_draft) continue;
        KAstKind k = n->kind;
        if (k != K_AST_MODULE && k != K_AST_IMPORT && k != K_AST_INSTANCE) return false;
    }
    return true;
}

/* each instance the module places is one emit/instances.k writes */
pub bool placed_supported(const KAst *ast) {
    for (size_t i = 0; i < ast->closure.len; i++) {
        const KClosure *c = keel_buffer_KClosure_ptr(&ast->closure, i);
        if (!placed(ast, c)) continue;
        KEmitInstance inst;
        if (!instance_of(ast, c, &inst)) return false;
        Emit g = { .ast = c->module->ast, .module = inst.module, .inst = &inst, .ok = true, .cache_line = 1 };
        if (!instance_supported(&g)) return false;
    }
    return true;
}

pub bool supported_placement(const KAst *ast) {
    return only_places(ast) && placed_supported(ast);
}

/* The .h of closure entry `i` when this module places it, for the include of its .c: its length,
 * 0 when the entry is not placed here, SIZE_MAX when the name does not fit `cap`. */
pub size_t placed_header(const KAst *ast, size_t i, char *path, size_t cap) {
    const KClosure *c = keel_buffer_KClosure_ptr(&ast->closure, i);
    if (!placed(ast, c)) return 0;
    char unit[NAME_CAP];
    keel_slice_char file_symbol = closure_file_symbol(ast, c, unit, sizeof unit);
    size_t pl = emit.mangle.instance_path(c->module->name, file_symbol, ".h", (keel_slice_char){ cap, path });
    return pl > cap ? SIZE_MAX : pl;
}

/* whether `path` is the .h of an instance this module places */
priv bool places_header(const KAst *ast, const char *path, size_t len) {
    for (size_t i = 0; i < ast->closure.len; i++) {
        char p[NAME_CAP];
        size_t pl = placed_header(ast, i, p, sizeof p);
        if (pl == len && memcmp(p, path, len) == 0) return true;
    }
    return false;
}

/* The .c of a module that places instances (backend §4.4; keel-spec §4.9): the
 * .h of each instance, then the bodies of its `pub` functions without `inline`,
 * each mapped to the generic source. The module's own lines have no C. */
pub void placement_c(Emit *e) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->closure.len && e->ok; i++) {
        char path[NAME_CAP];
        size_t pl = placed_header(ast, i, path, sizeof path);
        if (pl == 0) continue;
        if (pl == SIZE_MAX) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return; }
        raw(e, "#include \"");
        raw_slice(e, (keel_slice_char){ pl, path });
        raw(e, "\"\n");
    }
    Includes s = { .n = 0 };
    placed_includes(e, &s);
    emit.uses.sort_includes(&s);
    for (size_t k = 0; k < s.n && e->ok; k++)
        if (!places_header(ast, s.path[k], s.len[k])) emit.use_paths.raw_include(e, s.path[k], s.len[k]);
    placement_bodies(e);
}

/* The bodies of the instance's functions without `inline`, each mapped to the generic source: a
 * `pub` one loses its visibility word, a `priv` one is `static` (backend §4.4). */
pub void out_of_line(Emit *e) {
    for (size_t i = 0; i < e->ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->is_inline || n->body_first == SIZE_MAX || emit.decls.skip(e, n)) continue;
        emit.lines.emit_range(e, emit.shared.line_start(e, emit.shared.first_off(e, n)), emit.shared.line_end(e, emit.shared.last_end(e, n)), K_EMIT_C);
    }
}

/* The emitter of closure entry `c`, placed by the module of `e`. The generic's tree is read again
 * as this instance, as the tool does for the headers (tool/stop_gen.k): its islands are the ones
 * of the arguments. `src_buf` (NAME_CAP bytes) holds the path; close_placed drops the islands. */
priv bool open_placed(Emit *e, const KClosure *c, KEmitInstance *inst, char *src_buf, Emit *g) {
    if (!instance_of(e->ast, c, inst)) { e->ok = false; return false; }
    if (inst->module.len + 2 > NAME_CAP) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return false; }
    for (size_t k = 0; k < inst->module.len; k++) src_buf[k] = inst->module.ptr[k] == '.' ? '/' : inst->module.ptr[k];
    memcpy(src_buf + inst->module.len, ".k", 2);
    KIslandInstance ii = { .self = c->module, .symbol = inst->symbol, .modifier = inst->modifier, .argc = inst->argc };
    for (size_t k = 0; k < inst->argc; k++) ii.arg[k] = inst->arg[k];
    KDiagnostic items[16];
    KDiagnosticSink scratch;   /* dropped: the tool has read the same instance, and reported, for its headers */
    diag_init(&scratch, items, 16);
    parser_islands_collect_instance((KAst *)c->module->ast, &ii, &scratch, true);
    *g = (Emit){ .ast = c->module->ast, .module = inst->module, .opt = e->opt, .inst = inst, .ok = true, .cache_line = 1,
                 .cmt_gap = SIZE_MAX, .refuse_tok = SIZE_MAX, .src_path = { inst->module.len + 2, src_buf } };
    return true;
}

priv void close_placed(Emit *e, const KClosure *c, const Emit *g) {
    KAst *generic = (KAst *)c->module->ast;
    generic->islands.len = 0;
    generic->island_text.len = 0;
    generic->traversals.len = 0;
    generic->closure.len = 0;
    generic->closure_text.len = 0;
    if (g->ok) return;
    if (g->limit) emit.shared.limit(e, g->limit); else e->ok = false;
}

/* the .h of what the bodies this module places call (backend §4.3.2, rule 3) */
pub void placed_includes(Emit *e, Includes *s) {
    for (size_t i = 0; i < e->ast->closure.len && e->ok; i++) {
        const KClosure *c = keel_buffer_KClosure_ptr(&e->ast->closure, i);
        if (!placed(e->ast, c)) continue;
        KEmitInstance inst;
        char src_buf[NAME_CAP];
        Emit g;
        if (!open_placed(e, c, &inst, src_buf, &g)) return;
        emit.uses.unit_includes(&g, s, NULL, 0);
        close_placed(e, c, &g);
    }
}

/* the bodies of the instances this module places, after the module's own code when it has any */
pub void placement_bodies(Emit *e) {
    for (size_t i = 0; i < e->ast->closure.len && e->ok; i++) {
        const KClosure *c = keel_buffer_KClosure_ptr(&e->ast->closure, i);
        if (!placed(e->ast, c)) continue;
        KEmitInstance inst;
        char src_buf[NAME_CAP];
        Emit g;
        if (!open_placed(e, c, &inst, src_buf, &g)) return;
        /* the same output, under the generic's path: every body starts with its #line */
        g.w = e->w;
        g.w.src_path = g.src_path;
        g.w.mapped = 0;
        out_of_line(&g);
        g.w.src_path = e->w.src_path;
        g.w.mapped = 0;
        e->w = g.w;
        close_placed(e, c, &g);
    }
}

pub size_t instance_file(const KAst *generic, const KEmitInstance *inst, keel_slice_char src_path,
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
    emit.writer.init(&e.w, out, src_path, opt.line_on);
    if (which != K_EMIT_TYPE_H && which != K_EMIT_H && which != K_EMIT_C) return K_EMIT_UNSUPPORTED;
    /* a function over a protocol (spec §4.14) is an instance of its own declaring module even
       when that module is not generic (no binders at all, the common case): only an ordinary
       instance (no `proto_fn`) requires one */
    if (!inst->proto_fn.len && (!emit.generic.module_is_generic(generic) || !instance_supported(&e))) return K_EMIT_UNSUPPORTED;
    if (which == K_EMIT_H && !emit.supported.instance_constructions(&e)) {
        emit_files_say_refusal(&e, opt.refusal);
        return K_EMIT_UNSUPPORTED;
    }
    if (which == K_EMIT_H) emit_files_instance_h(&e);
    else if (which == K_EMIT_C) emit_files_instance_c(&e);
    else emit_type_header(&e);
    if (!e.ok) return e.limit ? e.limit : K_EMIT_UNSUPPORTED;
    return emit.writer.len(&e.w);
}

pub bool instance_redundant(const KAst *generic) {
    for (size_t i = 0; i < generic->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&generic->nodes, i);
        if (emit.generic.generic_out(generic, n) && n->kind == K_AST_FUNCTION && !n->is_inline) return false;
    }
    return true;
}

pub bool generic_without_modifier(const KAst *generic, keel_slice_char *verb) {
    if (!emit.generic.module_is_generic(generic) || has_modifier(generic)) return false;
    for (size_t i = 0; i < generic->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&generic->nodes, i);
        if (n->kind != K_AST_FUNCTION || !n->is_public || !emit.generic.generic_out(generic, n)) continue;
        if (emit.roles.param_count(generic, n) != 1) continue;
        KToken t = emit.shared.tok(generic, n->name_first);
        *verb = (keel_slice_char){ t.len, (char *)t.ptr };
        return true;
    }
    return false;
}

pub bool module_is_generic(const KAst *ast) { return emit.generic.module_is_generic(ast); }

pub bool protocol_function(const KAst *ast, keel_slice_char name) {
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end || !emit.generic.generic_out(ast, n)) continue;
        KToken t = emit.shared.tok(ast, n->name_first);
        if (t.len == name.len && memcmp(t.ptr, name.ptr, t.len) == 0 && emit.generic.over_protocol(ast, n)) return true;
    }
    return false;
}
