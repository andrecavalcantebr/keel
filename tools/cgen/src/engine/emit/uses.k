/*
   FILE: uses.k
   DESC: The uses of another module's names
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/uses.k — the uses of another module's names (backend §4.3.2,
 * rules 4 and 7; keel-spec §4.4). The parser resolved every use into an
 * island whose detail is `<written> → <symbol> [marks]`:
 *
 *   type  `stack i32 → coll_stack_i32`             the type, by the instance's name
 *   name  `coll.EMPTY → coll_EMPTY`                a constant or variable of a module
 *   call  `length/1 → coll_stack_i32_length &1`    a verb; `&k`: argument k by address
 *
 * A use whose name the module declares itself is renamed by the lexical rule of
 * emit/core.k (emit.shared.declared_at); the rest, the foreign uses, are renamed here: the
 * written tokens are replaced by the symbol, and `&` goes before each argument
 * a mark names. The .c then includes the .h of each module and instance it
 * uses (rule 4): the imported modules in the order of the imports, then the
 * instances in the order of the closure. */

module emit.uses;

import_c <string.h>;
import emit.shared;
import emit.generic;
import emit.mangle;
import emit.common;
import emit.use_paths;
import emit.parallels;
import emit.decls;
import emit.extents;
import emit.writer;
import_c "engine/emit/emit_types.h";
import_c "engine/names.h";
import_c "engine/symtab.h";

#define NO_TOKEN ((size_t)-1)
/* The tokens the written name spans, from the anchor: each token must be the
 * next bytes of the name (blanks in the name are skipped). The end token, or
 * NO_TOKEN. */
priv size_t span_end(const KAst *ast, size_t anchor, const Detail *d) {
    size_t q = 0, i = anchor;
    while (q < d->left_len) {
        if (d->left[q] == ' ') { q++; continue; }
        if (i >= ast->tokens.len) return NO_TOKEN;
        KToken t = emit.shared.tok(ast, i);
        if (t.len == 0 || q + t.len > d->left_len || memcmp(d->left + q, t.ptr, t.len) != 0) return NO_TOKEN;
        q += t.len;
        i++;
    }
    return i;
}

/* The qualifier from its first identifier through its last. */
priv const KModule *qualifier_at(const KAst *ast, size_t first, size_t last, bool published) {
    KToken start = emit.shared.tok(ast, first), end = emit.shared.tok(ast, last);
    keel_slice_char name = { (size_t)(end.ptr + end.len - start.ptr), start.ptr };
    return names_module_qualifier(ast->symbols, name, published);
}

/* A published path names the owner even when a direct import has the same
   mangled prefix, or the owner is beyond the legacy indirect-import walk. */
priv size_t header_of_use(const KAst *ast, const KIsland *is, const Detail *d,
                            const char *ext, char *path, size_t cap) {
    const KModule *owner = NULL;
    size_t i = is->anchor;
    KToken first = emit.shared.tok(ast, i);
    if (is->kind == K_ISLAND_TYPE &&
        (emit.shared.text_is(first, "struct") || emit.shared.text_is(first, "union") || emit.shared.text_is(first, "enum")))
        first = emit.shared.tok(ast, ++i);

    if (ast->symbols && token_is_ident(first)) {
        size_t last = i;
        while (emit.shared.text_is(emit.shared.tok(ast, last + 1), ".") && token_is_ident(emit.shared.tok(ast, last + 2)))
            last += 2;
        /* Leave at least one component for the member. A tag may leave two. */
        for (size_t q = last; q >= i + 4 && !owner; q -= 2)
            owner = qualifier_at(ast, i, q - 2, true);
    }
    return emit.use_paths.header_of_module(ast, owner, d->sym, d->sym_len, ext, path, cap);
}

/* whether the module declares the written name itself (the rule of emit/core.k) */
priv bool declared_here(const KAst *ast, const Detail *d) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->name_first >= n->name_end) continue;
        /* `import bview types;` names a module, not a declaration of this one: the type `bview` it
           injects is foreign (an import's name is a qualifier, spec §4.1) */
        if (n->kind == K_AST_IMPORT || n->kind == K_AST_IMPORT_C || k == ast->module) continue;
        KToken t = emit.shared.tok(ast, n->name_first);
        size_t nm = 0;
        while (nm < d->left_len && d->left[nm] != ' ') nm++;
        if (t.len == nm && memcmp(t.ptr, d->left, nm) == 0) return true;
    }
    return false;
}

/* a call of the module's own function over a protocol (spec §4.14): one instance per
   concrete type, so its island symbol is never the simple mangle `own_call_rewritten`
   looks for (an arity suffix of digits alone) — it is rewritten whole all the same */
priv bool own_protocol_call(const KAst *ast, const Detail *d) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end) continue;
        KToken t = emit.shared.tok(ast, n->name_first);
        size_t nm = 0;
        while (nm < d->left_len && d->left[nm] != ' ') nm++;
        if (t.len == nm && memcmp(t.ptr, d->left, nm) == 0) return emit.generic.over_protocol(ast, n);
    }
    return false;
}

/* The marks are `&<k>` (argument k by address), `*<k>` (argument k, a value
 * parameter given a pointer, by dereference: spec §4.4, rule 5) and `type:<k>`
 * (argument k is a type, erased into its size and alignment: backend §5.16); out:
 * a bit per argument (1-based) for each. */

/* the four marks; `dim:<k>`: argument k is an `array`, and its dimension 0
 * goes after it as an argument (backend §5.2, §5.18) */
priv bool marks_of3(const Detail *d, unsigned *amp, unsigned *tyk, unsigned *dmk, unsigned *deref) {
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

/* The first token of each argument of the call whose `(` is `open`; false when
 * the call is not well formed. */
priv bool call_args(const KAst *ast, size_t open, size_t first[17], size_t last[17], size_t *argc) {
    if (open >= ast->tokens.len || !emit.shared.text_is(emit.shared.tok(ast, open), "(")) return false;
    size_t depth = 0, start = open + 1;
    *argc = 0;
    for (size_t j = open + 1; j < ast->tokens.len; j++) {
        KToken t = emit.shared.tok(ast, j);
        if (emit.shared.text_is(t, "(") || emit.shared.text_is(t, "[") || emit.shared.text_is(t, "{")) depth++;
        else if (depth > 0 && (emit.shared.text_is(t, ")") || emit.shared.text_is(t, "]") || emit.shared.text_is(t, "}"))) depth--;
        else if (depth == 0 && (emit.shared.text_is(t, ",") || emit.shared.text_is(t, ")"))) {
            if (j > start) {
                if (*argc == 16) return false;
                first[++*argc] = start;
                last[*argc] = j;
            }
            start = j + 1;
            if (emit.shared.text_is(t, ")")) return true;
        }
    }
    return false;
}

/* A call of the module's own verb that is more than a rename: an erased `type`
 * argument or a dimension (marks), or an arity suffix on the symbol (backend
 * §2.1.1, §5.16). It is rewritten whole, as a call of another module is. */
priv bool own_call_rewritten(const Detail *d) {
    for (size_t k = 0; k + 5 <= d->marks_len; k++)
        if (memcmp(d->marks + k, "type:", 5) == 0) return true;
    for (size_t k = 0; k + 4 <= d->marks_len; k++)
        if (memcmp(d->marks + k, "dim:", 4) == 0) return true;
    size_t n = d->sym_len;
    while (n > 0 && d->sym[n - 1] >= '0' && d->sym[n - 1] <= '9') n--;
    return n < d->sym_len && n >= d->left_len && memcmp(d->sym + n - d->left_len, d->left, d->left_len) == 0;
}

pub bool foreign_island(const KAst *ast, const KIsland *is) {
    if (is->kind != K_ISLAND_TYPE && is->kind != K_ISLAND_NAME && is->kind != K_ISLAND_CALL) return false;
    Detail d;
    if (!emit.common.detail_of(ast, is, &d)) return false;
    /* a generic's tree has islands only as one of its instances reads it: the type
       and the call carry the instance's symbol (parser_islands_collect_instance) */
    if (emit.generic.module_is_generic(ast) && (is->kind == K_ISLAND_TYPE || is->kind == K_ISLAND_CALL)) return true;
    if (!declared_here(ast, &d)) return true;
    return is->kind == K_ISLAND_CALL && (own_call_rewritten(&d) || own_protocol_call(ast, &d));
}

/* The module a callee names: `M.f` by the alias M, `f` by the symbol table. */
priv const KAst *callee_module(const KAst *ast, size_t anchor, size_t end, size_t *name) {
    if (!ast->symbols) return NULL;
    *name = end - 1;
    if (end - anchor >= 3 && emit.shared.text_is(emit.shared.tok(ast, end - 2), ".")) {
        const KModule *mod = qualifier_at(ast, anchor, end - 3, false);
        return mod ? mod->ast : NULL;
    }
    if (end - anchor != 1) return NULL;
    KToken f = emit.shared.tok(ast, anchor);
    const KSymbol *s = names_resolve(ast->symbols, (keel_slice_char){ f.len, (char *)f.ptr });
    if (s && s->kind == K_SYM_FUNCTION && s->origin) return s->origin->ast;
    for (size_t k = 0; k < ast->nodes.len; k++) {   /* a verb of this module */
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->name_first < n->name_end) {
            KToken t = emit.shared.tok(ast, n->name_first);
            if (t.len == f.len && memcmp(t.ptr, f.ptr, f.len) == 0) return ast;
        }
    }
    return NULL;
}

/* Whether the verb `name` of module `m` with `argc` parameters returns `X *`,
 * X the `type X` parameter k (backend §5.16, rule 2: the call gets the cast).
 * 1 yes, 0 no, -1 the declaration was not found. */
priv int returns_type_pointer(const KAst *m, KToken name, size_t argc, size_t k) {
    for (size_t i = 0; i < m->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&m->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end || n->name_first < 2) continue;
        KToken t = emit.shared.tok(m, n->name_first);
        if (t.len != name.len || memcmp(t.ptr, name.ptr, t.len) != 0) continue;
        size_t open = n->name_first + 1;
        if (open >= n->end || !emit.shared.text_is(emit.shared.tok(m, open), "(")) continue;
        /* the parameters: their first tokens, top-level */
        size_t pf[17], count = 0, depth = 0, start = open + 1;
        for (size_t j = open + 1; j < n->end; j++) {
            KToken x = emit.shared.tok(m, j);
            if (emit.shared.text_is(x, "(") || emit.shared.text_is(x, "[")) depth++;
            else if (depth > 0 && (emit.shared.text_is(x, ")") || emit.shared.text_is(x, "]"))) depth--;
            else if (depth == 0 && (emit.shared.text_is(x, ",") || emit.shared.text_is(x, ")"))) {
                if (j > start && !(j == start + 1 && emit.shared.text_is(emit.shared.tok(m, start), "void"))) {
                    if (count == 16) break;
                    pf[++count] = start;
                }
                start = j + 1;
                if (emit.shared.text_is(x, ")")) break;
            }
        }
        if (count != argc || k > count) continue;
        if (!emit.shared.text_is(emit.shared.tok(m, pf[k]), "type")) continue;
        KToken x = emit.shared.tok(m, pf[k] + 1);
        bool ptr = emit.shared.text_is(emit.shared.tok(m, n->name_first - 1), "*");
        KToken r = emit.shared.tok(m, n->name_first - 2);
        return ptr && r.len == x.len && memcmp(r.ptr, x.ptr, x.len) == 0;
    }
    return -1;
}

/* The arguments of a call of verb `name` of module `m` with `argc` parameters
 * that select the instance (backend §5.16, rule 3): the parameter is `type X`,
 * with X a type binder of `m`, and the argument leaves the call. A bit per
 * argument, 1-based; 0 when there is none or the declaration is not found. */
priv unsigned selection_mask(const KAst *m, KToken name, size_t argc) {
    const KAstNode *mn = keel_buffer_KAstNode_ptr(&m->nodes, m->module);
    unsigned mask = 0;
    for (size_t i = 0; i < m->nodes.len && !mask; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&m->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end) continue;
        KToken t = emit.shared.tok(m, n->name_first);
        if (t.len != name.len || memcmp(t.ptr, name.ptr, t.len) != 0) continue;
        size_t open = n->name_first + 1;
        if (open >= n->end || !emit.shared.text_is(emit.shared.tok(m, open), "(")) continue;
        size_t pf[17], count = 0, depth = 0, start = open + 1;
        for (size_t j = open + 1; j < n->end; j++) {
            KToken x = emit.shared.tok(m, j);
            if (emit.shared.text_is(x, "(") || emit.shared.text_is(x, "[")) depth++;
            else if (depth > 0 && (emit.shared.text_is(x, ")") || emit.shared.text_is(x, "]"))) depth--;
            else if (depth == 0 && (emit.shared.text_is(x, ",") || emit.shared.text_is(x, ")"))) {
                if (j > start && count < 16) pf[++count] = start;
                start = j + 1;
                if (emit.shared.text_is(x, ")")) break;
            }
        }
        if (count != argc) continue;
        for (size_t k = 1; k <= count; k++) {
            if (!emit.shared.text_is(emit.shared.tok(m, pf[k]), "type")) continue;
            KToken x = emit.shared.tok(m, pf[k] + 1);
            for (size_t b = mn->type_first; b < mn->type_end; b++) {
                KToken y = emit.shared.tok(m, b);
                if (token_is_ident(y) && y.len == x.len && memcmp(y.ptr, x.ptr, x.len) == 0) mask |= 1u << k;
            }
        }
    }
    return mask;
}

/* whether a foreign island anchors in the tokens [a, b) */
priv bool foreign_in(const KAst *ast, size_t a, size_t b) {
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->anchor >= a && is->anchor < b && foreign_island(ast, is)) return true;
    }
    return false;
}

pub bool handles_use(const KAst *ast, const KIsland *is) {
    Detail d;
    if (!foreign_island(ast, is) || !emit.common.detail_of(ast, is, &d)) return false;
    if (d.sym_len == 4 && memcmp(d.sym, "core", 4) == 0) return false;   /* lowered by the core: not a rename */
    unsigned amp, tyk, dmk, deref;
    if (!marks_of3(&d, &amp, &tyk, &dmk, &deref)) return false;
    size_t end = span_end(ast, is->anchor, &d);
    if (end == NO_TOKEN) return false;
    if (is->kind != K_ISLAND_CALL) return amp == 0 && tyk == 0 && dmk == 0 && deref == 0;
    size_t first[17], last[17], argc;
    if (!call_args(ast, end, first, last, &argc)) return false;
    for (unsigned k = 1; k <= 16; k++) {
        if (((amp | tyk | dmk | deref) & (1u << k)) && k > argc) return false;
        const char *dp;
        size_t dl;
        if ((dmk & (1u << k)) && (last[k] != first[k] + 1 || !emit.common.array_dim0(ast, first[k], &dp, &dl, NULL))) return false;
        if (!(tyk & (1u << k))) continue;
        /* the type argument is copied twice: it must not hold another rename */
        if (foreign_in(ast, first[k], last[k])) return false;
        size_t name;
        const KAst *m = callee_module(ast, is->anchor, end, &name);
        if (!m || returns_type_pointer(m, emit.shared.tok(ast, name), argc, k) < 0) return false;
    }
    return true;
}

/* the implicit `= {0}` of an `arena` defined without initializer (backend §5.2,
 * rule 8): the island's anchor is the declarator's name */
pub bool handles_implicit_init(const KAst *ast, const KIsland *is) {
    if (is->kind != K_ISLAND_IMPLICIT_INIT || is->anchor + 1 >= ast->tokens.len) return false;
    KToken next = emit.shared.tok(ast, is->anchor + 1);
    return emit.shared.text_is(next, ";") || emit.shared.text_is(next, ",");
}

/* `ref` in a declaration (spec §4.12) is the language's: the word goes, with
 * the blanks after it */
pub bool handles_ref(const KAst *ast, const KIsland *is) {
    return is->kind == K_ISLAND_REF && is->anchor + 1 < ast->tokens.len && emit.shared.text_is(emit.shared.tok(ast, is->anchor), "ref");
}

/* whether a use can edit the line [a, b): a type or a name only where it is written, a call from its name to
   the end of its statement. Asked before the use is classified, which costs much more, line by line. */
priv bool reaches(const KAst *ast, const KIsland *is, size_t a, size_t b) {
    size_t at = emit.shared.tok_off(ast, is->anchor);
    if (at >= b) return false;
    if (at >= a) return true;
    if (is->kind != K_ISLAND_CALL) return false;
    size_t depth = 0;
    for (size_t i = is->anchor; i < ast->tokens.len && emit.shared.tok_off(ast, i) < a; i++) {
        KToken t = emit.shared.tok(ast, i);
        if (t.len != 1) continue;
        char c = t.ptr[0];
        if (c == '(' || c == '[' || c == '{') depth++;
        else if (c == ')' || c == ']' || c == '}') { if (depth-- == 0) return false; }
        else if (c == ';' && depth == 0) return false;
    }
    return true;
}

pub void edits_uses(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const char *align = e->opt.c23 ? "alignof(" : "_Alignof(";
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->anchor < n->first || is->anchor >= n->end) continue;
        if (emit.parallels.parallel_interrupted(e, is, a, b, ed, cnt)) continue;
        if (handles_implicit_init(ast, is)) {
            size_t at = emit.shared.tok_end(ast, is->anchor);
            if (at > a && at <= b)
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = " = {0}", .text_len = 6 });
            continue;
        }
        if (handles_ref(ast, is)) {
            size_t at = emit.shared.tok_off(ast, is->anchor), to = emit.shared.tok_off(ast, is->anchor + 1);
            if (at >= a && at < b)
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = to - at });
            continue;
        }
        if (!reaches(ast, is, a, b)) continue;
        if (!handles_use(ast, is)) {
            /* a call of the module's own verb: the name is renamed by emit/core.k, the `&` are here */
            Detail o;
            unsigned amp, tyk, dmk, deref;
            size_t f[17], l[17], n_args, end;
            if (is->kind != K_ISLAND_CALL || foreign_island(ast, is) || !emit.common.detail_of(ast, is, &o) ||
                !marks_of3(&o, &amp, &tyk, &dmk, &deref) || dmk || (amp | deref) == 0 ||
                (end = span_end(ast, is->anchor, &o)) == NO_TOKEN || !call_args(ast, end, f, l, &n_args)) continue;
            for (size_t k = 1; k <= n_args; k++) {
                size_t p = emit.shared.tok_off(ast, f[k]);
                if ((amp & (1u << k)) && p >= a && p < b)
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "&", .text_len = 1 });
                if ((deref & (1u << k)) && p >= a && p < b)
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "*", .text_len = 1 });
            }
            continue;
        }
        Detail d;
        emit.common.detail_of(ast, is, &d);
        if (is->kind == K_ISLAND_TYPE && emit.common.own_declaration(e, d.sym, d.sym_len)) continue;   /* decls.k names it */
        size_t end = span_end(ast, is->anchor, &d);
        size_t at = emit.shared.tok_off(ast, is->anchor);
        unsigned amp = 0, tyk = 0, dmk = 0, deref = 0;
        size_t first[17], last[17], argc = 0;
        unsigned sel = 0;
        if (is->kind == K_ISLAND_CALL) {
            marks_of3(&d, &amp, &tyk, &dmk, &deref);
            call_args(ast, end, first, last, &argc);
            size_t name;
            const KAst *m = callee_module(ast, is->anchor, end, &name);
            if (m && m != ast) sel = selection_mask(m, emit.shared.tok(ast, name), argc);
        }
        if (at >= a && at < b) {
            /* the written name is replaced whole: a rename inside it (`grid(DIM) f32`) goes */
            emit.shared.drop_edits_within(ed, cnt, at, emit.shared.tok_end(ast, end - 1));
            /* the cast of a `X *` result, before the call (backend §5.16, rule 2) */
            for (size_t k = 1; k <= argc; k++) {
                if (!(tyk & (1u << k))) continue;
                size_t name;
                const KAst *m = callee_module(ast, is->anchor, end, &name);
                if (m && returns_type_pointer(m, emit.shared.tok(ast, name), argc, k) == 1) {
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = "(", .text_len = 1 });
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TOKS, .at = at, .skip = 0, .tok_a = first[k], .tok_b = last[k] });
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = 0, .text = " *)", .text_len = 3 });
                }
            }
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit.shared.tok_end(ast, end - 1) - at,
                .text = d.sym, .text_len = d.sym_len });
        }
        for (size_t k = 1; k <= argc; k++) {
            size_t p = emit.shared.tok_off(ast, first[k]), q = emit.shared.tok_end(ast, last[k] - 1);
            if (p < a || p >= b) continue;
            if (sel & (1u << k)) {
                /* a selecting type leaves the call, with its comma (backend §5.16, rule 3) */
                size_t from = p, to = k < argc ? emit.shared.tok_off(ast, first[k + 1]) : q;
                if (k == argc && k > 1) from = emit.shared.tok_end(ast, last[k - 1] - 1);
                if (to > b) { e->ok = false; return; }
                emit.shared.drop_edits(ed, cnt, from, to);
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = from, .skip = to - from });
                continue;
            }
            if (amp & (1u << k))
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "&", .text_len = 1 });
            if (deref & (1u << k))
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "*", .text_len = 1 });
            if (dmk & (1u << k)) {
                /* the array's dimension 0, from the declaration, as one argument more */
                const char *dp;
                size_t dl;
                bool bound;
                if (!emit.common.array_dim0(ast, first[k], &dp, &dl, &bound) || q > b) {
                    emit.shared.refuse(e, first[k], "an `array` dimension that is not a number or a binder");
                    return;
                }
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = ", ", .text_len = 2 });
                if (bound) emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = "keel__", .text_len = 6 });
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = dp, .text_len = dl });
            }
            if (tyk & (1u << k)) {
                /* T -> sizeof(T), alignof(T): the type is copied twice, with its renames */
                if (q > b) { e->ok = false; return; }
                emit.shared.drop_edits(ed, cnt, p, q);
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = p, .skip = 0, .text = "sizeof(", .text_len = 7 });
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TOKS, .at = p, .skip = q - p, .tok_a = first[k], .tok_b = last[k] });
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = "), ", .text_len = 3 });
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = align, .text_len = strlen(align) });
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TOKS, .at = q, .skip = 0, .tok_a = first[k], .tok_b = last[k] });
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = q, .skip = 0, .text = ")", .text_len = 1 });
            }
        }
    }
    /* C11 spells the C23 keywords of alignment with an underscore (backend §9.1) */
    if (!e->opt.c23)
        for (size_t i = emit.shared.first_tok_from(ast, n->first, n->end, a); i < n->end && e->ok; i++) {
            KToken t = emit.shared.tok(ast, i);
            size_t at = emit.shared.tok_off(ast, i);
            if (at >= b) break;
            bool taken = false;   /* already rewritten whole (an erased `alignof(T)`) */
            for (size_t k = 0; k < *cnt; k++) if (ed[k].at == at && ed[k].skip > t.len) taken = true;
            if (taken) continue;
            if (emit.shared.text_is(t, "alignof"))
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = t.len, .text = "_Alignof", .text_len = 8 });
            else if (emit.shared.text_is(t, "alignas"))
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = t.len, .text = "_Alignas", .text_len = 8 });
        }
    emit.shared.sort_edits(ed, 0, *cnt);
}

/* For emit.shared.put_range, the copy by tokens: the use anchored at token i. 1 with
 * the symbol to write instead of tokens [i, end) (none for a call of the
 * module's own verb, which emit/core.k renames) and the first tokens of the
 * arguments that take `&`; 0 when there is no use there; -1 when the use needs
 * more than a rename (a `type:` or `dim:` argument). */
pub int range_use(const KAst *ast, size_t i, KRangeUse *r) {
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor != i || (is->kind != K_ISLAND_TYPE && is->kind != K_ISLAND_NAME && is->kind != K_ISLAND_CALL)) continue;
        Detail d;
        if (!emit.common.detail_of(ast, is, &d)) continue;
        bool foreign = handles_use(ast, is);
        if (!foreign && (is->kind != K_ISLAND_CALL || foreign_island(ast, is))) continue;
        unsigned amp, tyk, dmk, deref;
        if (!marks_of3(&d, &amp, &tyk, &dmk, &deref)) return -1;
        if (tyk || dmk) return -1;
        size_t end = span_end(ast, is->anchor, &d);
        if (end == NO_TOKEN) return -1;
        *r = (KRangeUse){ .sym = foreign ? d.sym : NULL, .sym_len = foreign ? d.sym_len : 0, .end = end };
        if (is->kind == K_ISLAND_CALL && (amp | deref)) {
            size_t first[17], last[17], argc;
            if (!call_args(ast, end, first, last, &argc)) return -1;
            for (size_t a = 1; a <= argc; a++) {
                if (amp & (1u << a)) r->amp[r->namp++] = first[a];
                if (deref & (1u << a)) r->star[r->nstar++] = first[a];
            }
        }
        return 1;
    }
    return 0;
}

/* ---- the .h: another module's types in the signatures (rule 2) ---- */

/* whether the type island names another modifier of the generic module being instantiated: a
 * function that takes both reads the fields of both, so the .h holds the .type.h of the sibling
 * even when the signature takes it by pointer (spec §4.3) */
priv bool sibling_type(const Emit *e, const KIsland *is) {
    if (!e->inst || e->inst->proto_fn.len) return false;
    KToken t = emit.shared.tok(e->ast, is->anchor);
    if (t.len == e->inst->modifier.len && memcmp(t.ptr, e->inst->modifier.ptr, t.len) == 0) return false;
    return emit.generic.names_modifier(e->ast, t);
}

/* `typedef struct X X;` for each type of another module (an instance, a
 * struct) a public signature takes by pointer, once, in the order they appear;
 * by value it would need the #include of its .type.h, which is not here yet:
 * refused. */
pub void h_forward_decls(Emit *e) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->nodes.len && e->ok; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_FUNCTION || !n->is_public || n->body_first == NO_TOKEN || n->body_first < 1 || emit.decls.skip(e, n)) continue;
        for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
            const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
            if (is->kind != K_ISLAND_TYPE || is->anchor < n->first || is->anchor >= n->body_first - 1) continue;
            if (!handles_use(ast, is)) continue;
            Detail d;
            emit.common.detail_of(ast, is, &d);
            size_t end = span_end(ast, is->anchor, &d);
            if (end >= ast->tokens.len || !emit.shared.text_is(emit.shared.tok(ast, end), "*")) continue;   /* by value: h_type_includes */
            if (emit.use_paths.sym_is_tags_named(ast, d.sym, d.sym_len, d.left, d.left_len)) continue;   /* an enum: its .type.h, see h_type_includes */
            if (emit.use_paths.own_instance(e, d.sym, d.sym_len) || sibling_type(e, is)) continue;
            char own[NAME_CAP], hp[NAME_CAP];
            size_t ol = emit.use_paths.own_type_path(e, own, sizeof own);
            size_t hl = ol ? header_of_use(ast, is, &d, ".type.h", hp, sizeof hp) : 0;
            if (ol && hl == ol && memcmp(hp, own, ol) == 0) continue;
            /* once: not if an earlier island of a public signature has the same symbol */
            bool seen = false;
            for (size_t j = 0; j < i && !seen; j++) {
                const KIsland *o = keel_buffer_KIsland_ptr(&ast->islands, j);
                Detail od;
                if (o->kind != K_ISLAND_TYPE || !handles_use(ast, o) || !emit.common.detail_of(ast, o, &od)) continue;
                size_t oe = span_end(ast, o->anchor, &od);
                if (oe >= ast->tokens.len || !emit.shared.text_is(emit.shared.tok(ast, oe), "*")) continue;
                const KAstNode *on = NULL;
                for (size_t q = 0; q < ast->nodes.len; q++) {
                    const KAstNode *x = keel_buffer_KAstNode_ptr(&ast->nodes, q);
                    if (x->kind == K_AST_FUNCTION && x->is_public && x->body_first != NO_TOKEN &&
                        o->anchor >= x->first && o->anchor < x->body_first - 1) on = x;
                }
                seen = on && od.sym_len == d.sym_len && memcmp(od.sym, d.sym, d.sym_len) == 0;
            }
            if (seen) continue;
            emit.writer.raw(&e->w, (keel_slice_char){ 15, (char *)"typedef struct " });
            emit.writer.raw(&e->w, (keel_slice_char){ d.sym_len, (char *)d.sym });
            emit.writer.raw(&e->w, (keel_slice_char){ 1, (char *)" " });
            emit.writer.raw(&e->w, (keel_slice_char){ d.sym_len, (char *)d.sym });
            emit.writer.raw(&e->w, (keel_slice_char){ 2, (char *)";\n" });
        }
    }
}

/* whether the declaration ahead `t` is of a struct or a union: a scalar repeated is already whole */
priv bool is_aggregate(const char *t, size_t len) {
    return (len > 7 && memcmp(t, "struct ", 7) == 0) || (len > 6 && memcmp(t, "union ", 6) == 0);
}

/* The types of other modules the fields of a .type.h name, in the order of the imports and then of the
 * first use: the .type.h of each one held by value, and the islands whose type, held by pointer, is
 * declared ahead, once each (backend §4.3.2, rule 2). */
typedef struct {
    Includes s;
    size_t rank[MAX_INCLUDES];
    size_t ahead[MAX_INCLUDES], na;
} FieldTypes;

/* whether the declaration goes to the .type.h being written: a type of the module, or, of an instance,
 * its modifier and the typedefs that name a binder */
priv bool field_node(const Emit *e, const KAstNode *n) {
    if (!e->inst) return n->kind == K_AST_TYPE && !emit.decls.skip(e, n);
    return (n->kind == K_AST_TYPE || n->kind == K_AST_MODIFIER) && !emit.shared.is_extent(e->ast, n) &&
           emit.generic.generic_out(e->ast, n) && !emit.generic.other_modifier(e, n);
}

/* the declaration ahead of a type: an instance's tree has an empty closure, and the types its binders
 * reach are the program's */
priv size_t ahead_of(const Emit *e, const Detail *d, char *out, size_t cap) {
    size_t n = emit.use_paths.declared_ahead(e->ast, d->sym, d->sym_len, out, cap);
    return n || !e->inst || !e->inst->user ? n : emit.use_paths.declared_ahead(e->inst->user, d->sym, d->sym_len, out, cap);
}

/* whether the instance's .type.h already has the type: it is the instance, one of its module's
 * modifiers, or one of its arguments (emit/instances.k writes those) */
priv bool written_by_instance(const Emit *e, const KIsland *is, const Detail *d) {
    if (!e->inst) return false;
    if (emit.use_paths.own_instance(e, d->sym, d->sym_len) || emit.generic.names_modifier(e->ast, emit.shared.tok(e->ast, is->anchor))) return true;
    for (size_t k = 0; k < e->inst->argc; k++)
        if (e->inst->arg[k].len == d->sym_len && memcmp(e->inst->arg[k].ptr, d->sym, d->sym_len) == 0) return emit_instances_binder_use(e, k) == 2;
    return false;
}

/* whether token `at` of the declaration `n` is in the parameters of a pointer to function: C takes there a
 * type that is only declared, by value too */
priv bool in_parameters(const KAst *ast, const KAstNode *n, size_t at) {
    size_t depth = 0;
    for (size_t i = n->first; i < at; i++) {
        if (emit.shared.text_is(emit.shared.tok(ast, i), "(")) depth++;
        else if (emit.shared.text_is(emit.shared.tok(ast, i), ")") && depth) depth--;
    }
    return depth > 0;
}

priv bool field_types(Emit *e, FieldTypes *f) {
    const KAst *ast = e->ast;
    f->s.n = 0;
    f->na = 0;
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind != K_ISLAND_TYPE || !handles_use(ast, is)) continue;
        bool field = false, parameter = false;
        for (size_t k = 0; k < ast->nodes.len && !field; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            field = is->anchor >= n->first && is->anchor < n->end && field_node(e, n);
            if (field) parameter = in_parameters(ast, n, is->anchor);
        }
        if (!field) continue;
        Detail d;
        emit.common.detail_of(ast, is, &d);
        if (written_by_instance(e, is, &d)) continue;
        size_t end = span_end(ast, is->anchor, &d);
        char path[NAME_CAP];
        if (parameter || (end < ast->tokens.len && emit.shared.text_is(emit.shared.tok(ast, end), "*"))) {
            KToken before = is->anchor > 0 ? emit.shared.tok(ast, is->anchor - 1) : (KToken){0};
            if (emit.shared.text_is(before, "struct") || emit.shared.text_is(before, "union")) continue;   /* the tag is enough */
            if (ahead_of(e, &d, path, sizeof path)) {
                bool seen = false;
                for (size_t k = 0; k < f->na && !seen; k++) {
                    Detail o;
                    emit.common.detail_of(ast, keel_buffer_KIsland_ptr(&ast->islands, f->ahead[k]), &o);
                    seen = o.sym_len == d.sym_len && memcmp(o.sym, d.sym, d.sym_len) == 0;
                }
                if (seen) continue;
                if (f->na == MAX_INCLUDES) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
                f->ahead[f->na++] = i;
                continue;
            }
        }
        size_t pl = header_of_use(ast, is, &d, ".type.h", path, sizeof path);
        if (!pl && e->inst && e->inst->user) pl = emit.use_paths.header_of(e->inst->user, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (!pl) { e->ok = false; return false; }
        size_t before = f->s.n;
        if (!emit.use_paths.add_include(&f->s, path, pl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
        if (f->s.n > before) f->rank[f->s.n - 1] = emit.use_paths.import_rank(ast, d.sym, d.sym_len);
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

priv void write_ahead(Emit *e, const FieldTypes *f, size_t k) {
    Detail d;
    char name[NAME_CAP];
    emit.common.detail_of(e->ast, keel_buffer_KIsland_ptr(&e->ast->islands, f->ahead[k]), &d);
    size_t nl = ahead_of(e, &d, name, sizeof name);
    emit.writer.raw(&e->w, (keel_slice_char){ 8, (char *)"typedef " });
    emit.writer.raw(&e->w, (keel_slice_char){ nl, name });
    emit.writer.raw(&e->w, (keel_slice_char){ 1, (char *)" " });
    emit.writer.raw(&e->w, (keel_slice_char){ d.sym_len, (char *)d.sym });
    emit.writer.raw(&e->w, (keel_slice_char){ 2, (char *)";\n" });
}

/* The .h of what the translation of a construction calls: the verbs of the container of `x[i]` and
 * `x[a..b]` (the island's symbol), and of `foreach` and `walk` (the traversal's). False when the
 * list is full. */
priv bool construction_includes(const KAst *ast, const KIsland *is, const char *self, size_t sl, Includes *s) {
    keel_slice_char sym = {0};
    char verb[NAME_CAP];
    if (is->kind == K_ISLAND_INDEX || is->kind == K_ISLAND_RANGE_INDEX) {
        Detail d;
        if (emit.common.detail_of(ast, is, &d)) sym = (keel_slice_char){ d.sym_len, (char *)d.sym };
    } else if (is->kind == K_ISLAND_FOREACH || is->kind == K_ISLAND_WALK) {
        const KTraversal *t = keel_buffer_KTraversal_ptr(&ast->traversals, is->trav);
        if (t->container != K_TRAV_TYPED) return true;
        sym = (keel_slice_char){ t->verbs_len, (char *)k_text_at(&ast->island_text, t->verbs) };
        /* verbs of a name of the chain (spec §5.1, rule 3): only the module's prefix, and any verb finds it */
        if (t->chain) {
            if (sym.len + 1 > sizeof verb) return true;
            memcpy(verb, sym.ptr, sym.len);
            verb[sym.len] = '_';
            sym = (keel_slice_char){ sym.len + 1, verb };
        }
    }
    if (!sym.len || (sym.len == 4 && memcmp(sym.ptr, "core", 4) == 0)) return true;
    char path[NAME_CAP];
    size_t pl = emit.use_paths.header_of(ast, sym.ptr, sym.len, ".h", path, sizeof path);
    if (!pl || (self && pl == sl && memcmp(path, self, pl) == 0)) return true;
    return emit.use_paths.add_include(s, path, pl);
}

/* whether the .h being written holds the body of `n` */
priv bool body_in_h(const Emit *e, const KAstNode *n) {
    bool proto_instance = e->inst && e->inst->proto_fn.len;
    return n->kind == K_AST_FUNCTION && n->is_public && (n->is_inline || proto_instance) && n->body_first != NO_TOKEN &&
           !emit.decls.skip(e, n);
}

/* .h, section 3: the .h of each module and instance a `pub inline` body calls,
 * in the order of the path; not this file's own, nor the instance's own verbs */
priv bool body_calls(Emit *e, Includes *s) {
    const KAst *ast = e->ast;
    char self[NAME_CAP];
    size_t sl = e->inst ? emit.mangle.instance_path(e->inst->module, k_emit_unit(e->inst), ".h", (keel_slice_char){ sizeof self, self })
                        : emit.mangle.path(e->module, ".h", (keel_slice_char){ sizeof self, self });
    s->n = 0;
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        Detail d;
        /* a function over a protocol (spec §4.14) lives in its own header, apart from its
           declaring mod's: a call to that mod's own other verbs — not `foreign` by
           foreign_island, since they share the .k — still needs that mod's .h here */
        bool proto_instance = e->inst && e->inst->proto_fn.len;
        bool body = false;
        for (size_t k = 0; k < ast->nodes.len && !body; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            body = is->anchor >= n->body_first && is->anchor < n->end && body_in_h(e, n);   /* the test of the body is the dear one */
        }
        if (!body) continue;
        if (!construction_includes(ast, is, self, sl, s)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
        if (is->kind != K_ISLAND_CALL || !(proto_instance || handles_use(ast, is)) || !emit.common.detail_of(ast, is, &d)) continue;
        /* emit.use_paths.own_instance treats "this module already declares it" as "already in this
           very file" — true of an ordinary mod's one .h, false of a protocol function's
           own, separate one: there, only the instance's own symbol is truly here */
        bool own;
        if (proto_instance) {
            keel_slice_char u = e->inst->symbol;
            own = d.sym_len == u.len ? memcmp(d.sym, u.ptr, u.len) == 0
                : d.sym_len > u.len && memcmp(d.sym, u.ptr, u.len) == 0 && d.sym[u.len] == '_';
        } else own = emit.use_paths.own_instance(e, d.sym, d.sym_len);
        if (own) continue;
        char path[NAME_CAP];
        size_t pl = header_of_use(ast, is, &d, ".h", path, sizeof path);
        if (!pl || (pl == sl && memcmp(path, self, pl) == 0)) continue;
        if (!emit.use_paths.add_include(s, path, pl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
    }
    sort_includes(s);
    return e->ok;
}

/* The .type.h the bodies of the .h need whole (backend §4.3.2, rule 3): a type of another module a body
 * names, or takes by pointer, and the aggregates a field points to, which the .type.h only declares
 * ahead (`s->owner->x`). One whose module the bodies also call comes with that .h, in section 3. */
priv bool body_types(Emit *e, Includes *s, size_t *rank) {
    const KAst *ast = e->ast;
    bool any = false;
    for (size_t k = 0; k < ast->nodes.len && !any; k++) any = body_in_h(e, keel_buffer_KAstNode_ptr(&ast->nodes, k));
    if (!any) return true;
    Includes calls;
    bool called_read = false;   /* what the bodies call, read at the first type that asks */
    FieldTypes f = { .na = 0 };
    if (!(e->inst && e->inst->proto_fn.len) && !field_types(e, &f)) return false;
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind != K_ISLAND_TYPE || !handles_use(ast, is)) continue;
        bool reached = false;
        for (size_t k = 0; k < f.na && !reached; k++) reached = f.ahead[k] == i;
        for (size_t k = 0; k < ast->nodes.len && !reached; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            reached = is->anchor >= n->first && is->anchor < n->end && body_in_h(e, n);
        }
        if (!reached) continue;
        Detail d;
        char path[NAME_CAP];
        emit.common.detail_of(ast, is, &d);
        if (emit.use_paths.own_instance(e, d.sym, d.sym_len) || sibling_type(e, is)) continue;
        if (!called_read && !body_calls(e, &calls)) return false;
        called_read = true;
        size_t pl = header_of_use(ast, is, &d, ".h", path, sizeof path);
        bool called = false;
        for (size_t k = 0; k < calls.n && !called; k++) called = pl == calls.len[k] && memcmp(calls.path[k], path, pl) == 0;
        if (called) continue;
        pl = emit.use_paths.arg_header(e, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (pl == SIZE_MAX) continue;
        if (!pl) pl = header_of_use(ast, is, &d, ".type.h", path, sizeof path);
        if (!pl && e->inst && e->inst->user) pl = emit.use_paths.header_of(e->inst->user, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (!pl) continue;
        size_t before = s->n;
        if (!emit.use_paths.add_include(s, path, pl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return false; }
        if (s->n > before) rank[s->n - 1] = emit.use_paths.import_rank(ast, d.sym, d.sym_len);
    }
    return true;
}

/* .h, section 1: the .type.h of each type of another module a public signature
 * takes by value, in the order of the imports, and of the first use within one
 * (codegen design E2: the include stands for the import) */
pub void h_type_includes(Emit *e) {
    const KAst *ast = e->ast;
    Includes s = { .n = 0 };
    size_t rank[MAX_INCLUDES];
    char own[NAME_CAP];
    size_t ol = emit.use_paths.own_type_path(e, own, sizeof own);
    if (ol && !emit.use_paths.add_include(&s, own, ol)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    size_t first = s.n;   /* the own .type.h is written by emit/core.k */
    if (e->inst && e->inst->proto_fn.len && !e->inst->proto_array) {
        /* the concrete type of a function over a protocol, ahead (backend §5.19, rule 4):
           its own header when it is a generic instance, or (the common case: an ordinary
           `typedef`) the header of its own mod, which emit.use_paths.header_of already tells apart */
        char cp[NAME_CAP];
        size_t cl = emit.use_paths.header_of(ast, e->inst->proto_concrete.ptr, e->inst->proto_concrete.len, ".type.h", cp, sizeof cp);
        if (cl) {
            if (!emit.use_paths.add_include(&s, cp, cl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
            rank[s.n - 1] = 0;
        }
    }
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->kind != K_ISLAND_TYPE || !handles_use(ast, is)) continue;
        bool sig = false;
        for (size_t k = 0; k < ast->nodes.len && !sig; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            sig = n->kind == K_AST_FUNCTION && n->is_public && n->body_first != NO_TOKEN && n->body_first >= 1 &&
                  is->anchor >= n->first && is->anchor < n->body_first - 1 && !emit.decls.skip(e, n);
        }
        if (!sig) continue;
        Detail d;
        emit.common.detail_of(ast, is, &d);
        size_t end = span_end(ast, is->anchor, &d);
        if (end < ast->tokens.len && emit.shared.text_is(emit.shared.tok(ast, end), "*") && !sibling_type(e, is) &&
            !emit.use_paths.sym_is_tags_named(ast, d.sym, d.sym_len, d.left, d.left_len)) continue;   /* by pointer: forward */
        if (emit.use_paths.own_instance(e, d.sym, d.sym_len)) continue;
        char path[NAME_CAP];
        size_t pl = emit.use_paths.arg_header(e, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (pl == SIZE_MAX) continue;
        if (!pl && e->inst && e->inst->user) pl = emit.use_paths.header_of_instance(e->inst->user, d.sym, d.sym_len, ".type.h", path, sizeof path);
        if (!pl) pl = header_of_use(ast, is, &d, ".type.h", path, sizeof path);
        if (!pl && emit.use_paths.plain_arg(e, d.sym, d.sym_len)) continue;   /* a C type: no header of keel */
        if (!pl) { e->ok = false; return; }
        size_t before = s.n;
        if (!emit.use_paths.add_include(&s, path, pl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
        if (s.n > before) rank[s.n - 1] = emit.use_paths.import_rank(ast, d.sym, d.sym_len);
    }
    /* A binder may need a complete type in a public signature or in an extent
     * column accessor. These references have no type island. */
    for (size_t k = 0; e->inst && e->inst->user && !e->inst->proto_fn.len && k < ast->nodes.len && e->ok; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (emit.decls.skip(e, n)) continue;
        bool ext_decl = n->kind == K_AST_TYPE && emit.shared.is_extent(ast, n);
        bool signature = n->kind == K_AST_FUNCTION && n->is_public && n->body_first != NO_TOKEN && n->body_first > 0;
        if (!ext_decl && !signature) continue;
        size_t end = ext_decl ? n->end : n->body_first - 1;
        for (size_t j = n->first; j < end && e->ok; j++) {
            keel_slice_char arg;
            KToken t = emit.shared.tok(ast, j);
            bool member = j > 0 && (emit.shared.text_is(emit.shared.tok(ast, j - 1), ".") || emit.shared.text_is(emit.shared.tok(ast, j - 1), "->"));
            if (member || !token_is_ident(t) || !emit_instances_binder_arg(e, t, &arg)) continue;
            if (ext_decl ? !emit.extents.extent_column_uses(ast, n, t) : emit.shared.text_is(emit.shared.tok(ast, j + 1), "*")) continue;
            char path[NAME_CAP];
            /* A pointer field may have left only a forward declaration. */
            size_t pl = emit.use_paths.arg_header(e, arg.ptr, arg.len, ".type.h", path, sizeof path);
            arg = emit_instances_unqualified(arg);
            if (!pl) pl = emit.use_paths.header_of(e->inst->user, arg.ptr, arg.len, ".type.h", path, sizeof path);
            if (!pl || pl == SIZE_MAX) continue;
            size_t before = s.n;
            if (!emit.use_paths.add_include(&s, path, pl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
            if (s.n > before) rank[s.n - 1] = (size_t)-1;
        }
    }
    /* An argument the instance's .type.h only declares ahead: the bodies may read it whole
     * (backend §4.3.2, rule 9). */
    for (size_t k = 0; e->inst && e->inst->user && !e->inst->unit_len && !e->inst->proto_fn.len && k < e->inst->argc && e->ok; k++) {
        if (e->inst->arg_module[k].len) continue;
        keel_slice_char arg = emit_instances_unqualified(e->inst->arg_spell[k].len ? e->inst->arg_spell[k] : e->inst->arg[k]);
        char path[NAME_CAP];
        size_t al = emit.use_paths.declared_ahead(e->inst->user, arg.ptr, arg.len, path, sizeof path);
        if (!is_aggregate(path, al)) continue;
        size_t pl = emit.use_paths.header_of(e->inst->user, arg.ptr, arg.len, ".type.h", path, sizeof path);
        size_t before = s.n;
        if (pl && !emit.use_paths.add_include(&s, path, pl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
        if (s.n > before) rank[s.n - 1] = (size_t)-1;
    }
    if (!body_types(e, &s, rank)) return;
    /* stable: by the import, then by the first use */
    for (size_t i = first + 1; i < s.n; i++)
        for (size_t j = i; j > first && rank[j - 1] > rank[j]; j--) {
            char t[NAME_CAP]; size_t tl = s.len[j], tr = rank[j];
            memcpy(t, s.path[j], tl); memcpy(s.path[j], s.path[j - 1], s.len[j - 1]); s.len[j] = s.len[j - 1]; rank[j] = rank[j - 1];
            memcpy(s.path[j - 1], t, tl); s.len[j - 1] = tl; rank[j - 1] = tr;
        }
    for (size_t k = first; k < s.n; k++) emit.use_paths.raw_include(e, s.path[k], s.len[k]);
}

/* whether the island is of the .c being written: all of a module's; of an instance, the ones
 * inside the bodies that are not `inline` (the others are the header's) */
priv bool in_unit(const Emit *e, const KIsland *is) {
    if (!e->inst) return true;
    for (size_t k = 0; k < e->ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && !n->is_inline && n->body_first != NO_TOKEN &&
            is->anchor >= n->body_first && is->anchor < n->end) return !emit.decls.skip(e, n);
    }
    return false;
}

/* the .h of each module and instance the .c uses, but `self` (NULL when there is none) */
pub void unit_includes(Emit *e, Includes *s, const char *self, size_t sl) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        Detail d;
        if (!in_unit(e, is)) continue;
        if (!construction_includes(ast, is, self, sl, s)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
        if (!handles_use(ast, is) || !emit.common.detail_of(ast, is, &d)) continue;
        if (e->inst && emit.use_paths.own_instance(e, d.sym, d.sym_len)) continue;
        char path[NAME_CAP];
        size_t pl = header_of_use(ast, is, &d, ".h", path, sizeof path);
        if (self && pl == sl && memcmp(path, self, pl) == 0) continue;
        if (pl && !emit.use_paths.add_include(s, path, pl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    }
    /* a range over an `array` (subscript.k) calls the verbs of the array's instance, which no
     * closure names: its header is the symbol less `_as_slice` and its arity (`keel_array_i32_as_slice2`
     * -> keel/keel_array_i32.h) */
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        Detail d;
        unsigned amp, tyk, dmk, deref;
        if (is->kind != K_ISLAND_RANGE_INDEX || !in_unit(e, is) || !emit.common.detail_of(ast, is, &d)) continue;
        /* an open end writes its `core` word before the marks (parser/islands.k) */
        if (d.marks_len >= 5 && memcmp(d.marks, " core", 5) == 0 && (d.marks_len == 5 || d.marks[5] == ' ')) {
            d.marks += 5; d.marks_len -= 5;
        }
        if (!marks_of3(&d, &amp, &tyk, &dmk, &deref) || !dmk) continue;
        size_t n = d.sym_len;
        while (n > 0 && d.sym[n - 1] >= '0' && d.sym[n - 1] <= '9') n--;
        if (n < 9 || memcmp(d.sym + n - 9, "_as_slice", 9) != 0) continue;
        size_t stem = n - 9;
        char path[NAME_CAP];
        if (5 + stem + 2 > sizeof path) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return; }
        memcpy(path, "keel/", 5);
        memcpy(path + 5, d.sym, stem);
        memcpy(path + 5 + stem, ".h", 2);
        if (!emit.use_paths.add_include(s, path, 5 + stem + 2)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    }
    /* the control symbol of a `parallel` block is a type of keel.parallel */
    for (size_t i = 0; i < ast->islands.len && e->ok; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (in_unit(e, is) && emit.parallels.handles_parallel(e, is) && !emit.use_paths.add_include(s, "keel/keel_parallel.h", 20)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    }
}

/* the order of the path: an insertion sort, few includes */
pub void sort_includes(Includes *s) {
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

/* .c: the .h of each module and instance the module uses, in the order of the path */
pub void use_includes(Emit *e) {
    const KAst *ast = e->ast;
    Includes s = { .n = 0 };
    char self[NAME_CAP];   /* the module's own .h is the first include already (a tag of its own set is a use too) */
    size_t sl = emit.mangle.path(e->module, ".h", (keel_slice_char){ sizeof self, self });
    unit_includes(e, &s, self, sl);
    if (!e->ok) return;
    /* a module that also places instances: their .h come with it, whether or not its own code uses them */
    for (size_t i = 0; i < ast->closure.len && e->ok; i++) {
        char path[NAME_CAP];
        size_t pl = emit_instances_placed_header(ast, i, path, sizeof path);
        if (pl == 0) continue;
        if (pl == SIZE_MAX) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return; }
        if (!emit.use_paths.add_include(&s, path, pl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
    }
    emit_instances_placed_includes(e, &s);   /* and what their bodies call */
    if (!e->ok) return;
    sort_includes(&s);
    for (size_t k = 0; k < s.n; k++) emit.use_paths.raw_include(e, s.path[k], s.len[k]);
}

pub bool h_body_includes(Emit *e) {
    Includes s;
    if (!body_calls(e, &s)) return false;
    for (size_t k = 0; k < s.n; k++) emit.use_paths.raw_include(e, s.path[k], s.len[k]);
    return s.n > 0;
}

/* .type.h: the .type.h of each type of another module a field of a struct of the module holds by
 * value; by pointer, the declaration ahead, after the includes and a blank (E6), or the .type.h of a
 * type C cannot declare ahead (an enum). True when it wrote a declaration. */
pub bool type_h_includes(Emit *e) {
    FieldTypes f;
    if (!field_types(e, &f)) return false;
    for (size_t k = 0; k < f.s.n; k++) emit.use_paths.raw_include(e, f.s.path[k], f.s.len[k]);
    if (f.na) emit.writer.raw(&e->w, (keel_slice_char){ 1, (char *)"\n" });
    for (size_t k = 0; k < f.na; k++) write_ahead(e, &f, k);
    return f.na > 0;
}

/* The same for the fields of an instance's modifier, in the two passes of its .type.h: 0, the
 * includes; 1, the declarations ahead, whose blank comes before the first (`ahead`). */
pub void instance_field_types(Emit *e, int pass, bool *ahead) {
    FieldTypes f;
    if (e->inst->proto_fn.len || !field_types(e, &f)) return;
    for (size_t k = 0; pass == 0 && k < f.s.n; k++) emit.use_paths.raw_include(e, f.s.path[k], f.s.len[k]);
    for (size_t k = 0; pass == 1 && k < f.na; k++) {
        if (!*ahead) emit.writer.raw(&e->w, (keel_slice_char){ 1, (char *)"\n" });
        *ahead = true;
        write_ahead(e, &f, k);
    }
}

/* .type.h of an instance that is a unit of its own: the .type.h of what the typedefs
 * and the modifier name, in order of first use (backend §4.3.2, rule 2). A type of
 * another module is an island (`corot`); a binder is the instance's argument, whose
 * header is the program's (`ag2.type.h` for `ag2_Ag`). The unit's own types, and the
 * C types (`i32`), need none. */
pub void instance_type_includes(Emit *e) {
    const KAst *ast = e->ast;
    Includes s = { .n = 0 };
    for (size_t i = 0; i < ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if ((n->kind != K_AST_TYPE && n->kind != K_AST_MODIFIER) ||
            !emit.generic.generic_out(ast, n) || emit.generic.other_modifier(e, n)) continue;
        for (size_t j = n->first; j < n->end && e->ok; j++) {
            char path[NAME_CAP];
            size_t pl = 0;
            keel_slice_char arg;
            KToken t = emit.shared.tok(ast, j);
            bool member = j > 0 && (emit.shared.text_is(emit.shared.tok(ast, j - 1), ".") || emit.shared.text_is(emit.shared.tok(ast, j - 1), "->"));
            if (!member && token_is_ident(t) && emit_instances_binder_arg(e, t, &arg)) {
                arg = emit_instances_unqualified(arg);
                if (e->inst->user) pl = emit.use_paths.header_of(e->inst->user, arg.ptr, arg.len, ".type.h", path, sizeof path);
            } else if (!(emit.shared.declared_at(e, j) && emit.generic.generic_out(ast, emit.shared.declared_at(e, j)))) {
                for (size_t q = 0; q < ast->islands.len && !pl; q++) {
                    const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, q);
                    Detail d;
                    if (is->kind != K_ISLAND_TYPE || is->anchor != j || !handles_use(ast, is) || !emit.common.detail_of(ast, is, &d)) continue;
                    pl = header_of_use(ast, is, &d, ".type.h", path, sizeof path);
                }
            }
            if (pl && pl != SIZE_MAX && !emit.use_paths.add_include(&s, path, pl)) { emit.shared.limit(e, K_EMIT_LIMIT_INCLUDES); return; }
        }
    }
    for (size_t k = 0; k < s.n; k++) emit.use_paths.raw_include(e, s.path[k], s.len[k]);
}
