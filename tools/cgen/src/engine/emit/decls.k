/*
   FILE: decls.k
   DESC: The module-level declarations, each in its file form
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/decls.k — the module-level declarations, each in its file form
 * (emit_types.h; backend §4.1, §4.2, §4.3.2, §5.6, §9.2): the prototype of a
 * public function, the extern of a public variable, the import_c line, the C11
 * form of a constexpr, and the three forms of extern_c. No I/O, no allocation. */
module emit.decls;
import_c <string.h>;
import emit.lines;
import emit.constexpr_block;
import emit.mangle;
import emit.shared;
import emit.writer;
import emit.arrays;
import emit.generic;
import emit.roles;
import emit.extents;
import_c "engine/emit/emit_types.h";

/* a `pub inline` function: its body goes to the .h as `static inline` (backend §4.3.2, rule 3) */
pub bool is_pub_inline(const KAst *ast, const KAstNode *n) {
    return n->kind == K_AST_FUNCTION && n->is_public && n->first + 1 < n->end &&
           emit.shared.text_is(emit.shared.tok(ast, n->first), "pub") && emit.shared.text_is(emit.shared.tok(ast, n->first + 1), "inline");
}

/* whether `n` is the first node of its declaration: the nodes of one declaration
 * with several declarators share its span, and only the first writes what they
 * share (a typedef's anonymous tag) */
priv bool first_of_span(const KAst *ast, const KAstNode *n) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (d == n) return true;
        if (d->first == n->first) return false;
    }
    return true;
}

/* whether the words before the declared name include `static` */
priv bool has_static(const KAst *ast, const KAstNode *n) {
    for (size_t j = n->first; j < n->name_first && j < n->end; j++)
        if (emit.shared.text_is(emit.shared.tok(ast, j), "static")) return true;
    return false;
}

/* the edits of a declaration that node_edits applies first: visibility, tags, typedef,
 * extent, and the renames of its names. False when a limit was hit (node_edits returns). */
pub bool decl_edits(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    bool value = emit.shared.declares_value(n->kind);
    if (n->kind == K_AST_TYPE || n->kind == K_AST_TAGS || value) {
        size_t at = emit.shared.tok_off(ast, n->first);
        if (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) && at >= a && at < b) {
            if (value && emit.shared.text_is(emit.shared.tok(ast, n->first), "priv") && has_static(ast, n)) {
                /* `priv static`: the author's `static` already says it, and a second one is invalid C */
                size_t width = emit.shared.tok(ast, n->first).len;
                while (at + width < b && (ast->source.ptr[at + width] == ' ' || ast->source.ptr[at + width] == '\t'))
                    width++;
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = width, .name_tok = 0, .is_type = false });
            } else if (value && emit.shared.text_is(emit.shared.tok(ast, n->first), "priv")) {
                /* a priv function or variable is internal linkage in the .c */
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_STATIC, .at = at, .skip = emit.shared.tok(ast, n->first).len, .name_tok = 0, .is_type = false });
            } else if (is_pub_inline(ast, n) || (e->inst && e->inst->proto_fn.len && emit.generic.over_protocol(ast, n))) {
                /* a function over a protocol is inline without the word too (spec §4.14, rule 8) */
                bool word = is_pub_inline(ast, n);
                bool nodiscard = e->opt.c23 && emit.roles.nodiscard(ast, n);
                const char *text = nodiscard ? (word ? "[[nodiscard]] static" : "[[nodiscard]] static inline")
                                             : (word ? "static" : "static inline");
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit.shared.tok(ast, n->first).len, .name_tok = 0, .is_type = false, .text = text, .text_len = strlen(text) });
            } else {
                /* the keyword and the blanks after it */
                size_t width = emit.shared.tok(ast, n->first).len;
                while (at + width < b && (ast->source.ptr[at + width] == ' ' || ast->source.ptr[at + width] == '\t'))
                    width++;
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = at, .skip = width, .name_tok = 0, .is_type = false });
            }
        }
    }
    if (n->kind == K_AST_TYPE && n->end >= 2 && emit.shared.text_is(emit.shared.tok(ast, n->end - 2), "byref") && n->end - 2 > n->name_first) {
        /* `typedef X name byref;`: the word is keel's, and leaves with the blanks before it */
        size_t from = emit.shared.tok_end(ast, n->end - 3), to = emit.shared.tok_end(ast, n->end - 2);
        if (from >= a && from < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = from, .skip = to - from, .name_tok = 0, .is_type = false });
    }
    if (n->kind == K_AST_TYPE && emit.shared.is_extent(ast, n)) {
        size_t before = *cnt;
        emit.extents.edits_extent(e, n, a, b, ed, cnt);
        emit.shared.sort_edits(ed, before, *cnt);
    }
    if (n->kind == K_AST_TAGS) {
        /* `tags N [A, B = 3];` -> `typedef enum M_N {M_N_A, M_N_B = 3} M_N;` (backend
         * §5.6, rule 1): the author's text stays; only the words around it change */
        size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
        size_t open = n->name_first + 1, close = n->end - 2;   /* `[` and `]` */
        if (emit.shared.tok_off(ast, k) >= a && emit.shared.tok_off(ast, k) < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, k), .skip = emit.shared.tok(ast, k).len, .name_tok = 0, .is_type = false, .text = "typedef enum", .text_len = 12 });
        if (emit.shared.tok_off(ast, n->name_first) >= a && emit.shared.tok_off(ast, n->name_first) < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_RENAME, .at = emit.shared.tok_off(ast, n->name_first), .skip = emit.shared.tok(ast, n->name_first).len, .name_tok = n->name_first, .is_type = true });
        if (emit.shared.tok_off(ast, open) >= a && emit.shared.tok_off(ast, open) < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, open), .skip = 1, .name_tok = 0, .is_type = false, .text = "{", .text_len = 1 });
        for (size_t i = open + 1; i < close; i++) {
            /* a tag name follows the `[` or a `,`; what follows an `=` is a value */
            if (!emit.shared.text_is(emit.shared.tok(ast, i - 1), "[") && !emit.shared.text_is(emit.shared.tok(ast, i - 1), ",")) continue;
            size_t at = emit.shared.tok_off(ast, i);
            if (at >= a && at < b)
                emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_ENUMERATOR, .at = at, .skip = emit.shared.tok(ast, i).len, .name_tok = n->name_first, .is_type = true });
        }
        if (emit.shared.tok_off(ast, close) >= a && emit.shared.tok_off(ast, close) < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_ENUM_CLOSE, .at = emit.shared.tok_off(ast, close), .skip = 1, .name_tok = n->name_first, .is_type = true });
    }
    if (!emit.shared.is_keel(e->module)) {   /* the prelude's names are not prefixed (backend §4.2) */
        if (n->kind == K_AST_TYPE) {
            /* only the declarator is a module name; the members are not */
            size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
            if (k + 2 < n->end && emit.shared.text_is(emit.shared.tok(ast, k), "typedef") && (emit.shared.text_is(emit.shared.tok(ast, k + 1), "struct") || emit.shared.text_is(emit.shared.tok(ast, k + 1), "union")) &&
                emit.shared.text_is(emit.shared.tok(ast, k + 2), "{") && n->name_first < n->name_end && first_of_span(ast, n)) {
                size_t at = emit.shared.tok_end(ast, k + 1);
                if (at >= a && at < b)
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TAG, .at = at, .skip = 0, .name_tok = n->name_first, .is_type = true });
            }
            for (size_t i = emit.shared.first_tok_from(ast, n->first, n->end, a); i < n->end; i++) {
                /* the declarator, and the module types the members use; a member
                 * or a value of the module is not renamed here */
                if (i == n->first && emit.shared.is_visibility(emit.shared.tok(ast, n->first))) continue;   /* the keyword, not a reference, even when its spelling also names a declaration */
                size_t at = emit.shared.tok_off(ast, i);
                if (at < a) continue;
                if (at >= b) break;
                KToken token = emit.shared.tok(ast, i);
                keel_slice_char arg;
                if (e->inst && token_is_ident(token) && emit_instances_binder_arg(e, token, &arg)) {
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at,
                        .skip = token.len, .text = arg.ptr, .text_len = arg.len });
                    continue;
                }
                const KAstNode *d = emit.shared.declared_at(e, i);
                if (d && (i == n->name_first || d->kind == K_AST_TYPE || d->kind == K_AST_TAGS))
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_RENAME, .at = at, .skip = emit.shared.tok(ast, i).len, .name_tok = d->name_first, .is_type = true });
            }
        } else if (value) {
            for (size_t i = emit.shared.first_tok_from(ast, n->first, n->end, a); i < n->end; i++) {
                if (i == n->first && emit.shared.is_visibility(emit.shared.tok(ast, n->first))) continue;   /* the keyword, not a reference, even when its spelling also names a declaration */
                size_t at = emit.shared.tok_off(ast, i);
                if (at < a) continue;
                if (at >= b) break;
                const KAstNode *d = emit.shared.declared_at(e, i);
                if (e->inst && emit.generic.generic_out(ast, n)) {
                    KToken t = emit.shared.tok(ast, i);
                    bool member = i > 0 && (emit.shared.text_is(emit.shared.tok(ast, i - 1), ".") || emit.shared.text_is(emit.shared.tok(ast, i - 1), "->"));
                    keel_slice_char arg;
                    const char *txt = NULL;
                    size_t tl = 0;
                    bool selection = i > 0 && emit.shared.text_is(emit.shared.tok(ast, i - 1), "type");   /* roles.k drops it */
                    if (selection) continue;
                    if (!member && token_is_ident(t) && emit_instances_binder_arg(e, t, &arg)) {
                        /* a binder: its argument; by value, without the top-level
                         * qualifier (spec §4.3, rule 14): `const char *` but `char` */
                        bool signature = n->kind == K_AST_FUNCTION && n->body_first != (size_t)-1 && i < n->body_first;
                        if (signature && !(i + 1 < n->end && emit.shared.text_is(emit.shared.tok(ast, i + 1), "*"))) arg = emit_instances_unqualified(arg);
                        txt = arg.ptr; tl = arg.len;
                    } else if (!member && t.len == e->inst->modifier.len && memcmp(t.ptr, e->inst->modifier.ptr, t.len) == 0) {
                        txt = e->inst->symbol.ptr; tl = e->inst->symbol.len;   /* the modifier: the instance */
                    } else if (d && i == n->name_first && e->inst->proto_fn.len) {
                        /* <module>_<name>; roles.k adds the arity suffix and the concrete type */
                        char *w = emit.shared.scratch(e, NAME_CAP);
                        if (!w) return false;
                        size_t q = emit.mangle.decl(e->module, (keel_slice_char){ t.len, (char *)t.ptr }, false, (keel_slice_char){ NAME_CAP, w });
                        if (q > NAME_CAP) { emit.shared.limit(e, K_EMIT_LIMIT_NAME); return false; }
                        txt = w; tl = q;
                    } else if (d && (d->kind == K_AST_TYPE || d->kind == K_AST_CONSTEXPR) && emit.generic.generic_out(ast, d)) {
                        /* a type or a constant of the generic: the instance's (backend §4.3, rule 1), the
                         * unit's own typedef by the unit's name alone */
                        bool own = emit_instances_is_unit_typedef(e, d);
                        keel_slice_char pre = own ? k_emit_unit(e->inst) : e->inst->symbol;
                        char *w = emit.shared.scratch(e, pre.len + (own ? 0 : 1 + t.len));
                        if (!w) return false;
                        memcpy(w, pre.ptr, pre.len);
                        if (!own) { w[pre.len] = '_'; memcpy(w + pre.len + 1, t.ptr, t.len); }
                        txt = w; tl = pre.len + (own ? 0 : 1 + t.len);
                    } else if (d && d->kind == K_AST_FUNCTION && emit.generic.generic_out(ast, d)) {
                        /* a verb of the instance: <symbol>_<name>, and the rank suffix */
                        keel_slice_char rank = {0};
                        bool r = d == n && emit_instances_rank_suffix(e, d, &rank);
                        keel_slice_char pre = emit_instances_verb_on_modifier(e, d) ? e->inst->symbol : k_emit_unit(e->inst);
                        char *w = emit.shared.scratch(e, pre.len + 1 + t.len + (r ? 1 + rank.len : 0));
                        if (!w) return false;
                        size_t q = 0;
                        memcpy(w + q, pre.ptr, pre.len); q += pre.len;
                        w[q++] = '_';
                        memcpy(w + q, t.ptr, t.len); q += t.len;
                        if (r) { w[q++] = '_'; memcpy(w + q, rank.ptr, rank.len); q += rank.len; }
                        txt = w; tl = q;
                    }
                    if (txt) {
                        emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = t.len, .text = txt, .text_len = tl });
                        continue;
                    }
                }
                /* A local or a parameter keeps the name the .k wrote: the rename
                 * is the module's, and the parser says where one is by leaving an
                 * island. The declaration's own name is its own. */
                if (d && (i == n->name_first || emit.shared.named_island_at(ast, i)))
                    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_RENAME, .at = at, .skip = emit.shared.tok(ast, i).len, .name_tok = d->name_first, .is_type = d->kind == K_AST_TYPE || d->kind == K_AST_TAGS });
            }
        }
    }
    return true;
}

/* import_c <x>; -> #include <x> (backend §4.1; the prelude and hello use only
 * the <...> form, supported() refuses the rest). The header is one slice of
 * the source: its tokens are contiguous. */
pub void emit_import(Emit *e, const KAstNode *n, size_t a) {
    const KAst *ast = e->ast;
    size_t hs = emit.shared.tok_off(ast, n->first + 1), he = emit.shared.tok_end(ast, n->end - 2);
    e->n = 0;
    emit.shared.put_bytes(e, "#include ", 9);
    emit.shared.put_bytes(e, ast->source.ptr + hs, he - hs);
    emit.shared.put_bytes(e, "\n", 1);
    if (e->ok && !emit.writer.at(&e->w, emit.shared.line_at(e, a), (keel_slice_char){ e->n, e->buf })) e->ok = false;
}

/* A public function's prototype (backend §4.1): the declaration up to the `)`
 * that closes the parameters, without the visibility, with the mangled name.
 * A prototype with one parameter per line is several source lines (achados
 * 2026-11-25, A6): the lines before the one that closes the parameters go out
 * one at a time, as a body does, so LINE_CAP measures a physical line, as the
 * message promises, not the whole declaration. */
pub void emit_proto(Emit *e, const KAstNode *n) {
    size_t a = emit.shared.first_off(e, n);
    size_t b = emit.shared.tok_end(e->ast, n->body_first - 2);
    size_t last_line = emit.shared.line_start(e, b);
    size_t tail = last_line > a ? last_line : a;   /* the `)` line alone, or the whole one-line prototype */
    if (tail > a) emit.lines.emit_range(e, a, tail, K_EMIT_H);
    if (!e->ok) return;
    Edit ed[MAX_EDITS];
    size_t cnt = 0;
    e->at_line = emit.shared.line_at(e, tail);
    emit_nodes_node_edits(e, n, tail, b, ed, &cnt);
    emit.lines.comment_edits(e, tail, b, ed, &cnt);
    if (!e->ok) return;
    e->n = 0;
    emit.lines.copy_edited(e, emit.shared.line_at(e, tail), tail, b, ed, cnt);
    emit.shared.put_bytes(e, ";\n", 2);
    if (e->ok && !emit.writer.at(&e->w, emit.shared.line_at(e, tail), (keel_slice_char){ e->n, e->buf })) e->ok = false;
}

/* A public variable's declaration for the .h (backend §4.1, rule 13): `extern`,
 * the declaration without the initializers; the definition stays in the .c.
 * `pub int x = 1, y = 2;` is one declaration of several declarators: the nodes
 * from `i` on that share its span are written together, once (`first` is the
 * one at `i`). Each `= INIT` goes, up to the `,` or `;` that ends it. */
pub void emit_extern(Emit *e, size_t i, const KAstNode *aggregate) {
    const KAst *ast = e->ast;
    const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
    size_t first = aggregate ? emit.shared.aggregate_declarators(ast, aggregate) : n->first;
    size_t a = emit.shared.tok_off(ast, first), b = emit.shared.tok_off(ast, n->end - 1);   /* up to the `;` */
    while (b > a && (ast->source.ptr[b - 1] == ' ' || ast->source.ptr[b - 1] == '\t')) b--;
    Edit ed[MAX_EDITS];
    size_t cnt = 0;
    e->at_line = emit.shared.line_at(e, a);
    /* the initializers: from the end of the declarator's name to the `,` or `;` after the INIT */
    size_t cut[MAX_EDITS][2], ncut = 0;
    for (size_t p = first, depth = 0; p < n->end; p++) {
        KToken t = emit.shared.tok(ast, p);
        if (emit.shared.text_is(t, "(") || emit.shared.text_is(t, "[") || emit.shared.text_is(t, "{")) depth++;
        else if (emit.shared.text_is(t, ")") || emit.shared.text_is(t, "]") || emit.shared.text_is(t, "}")) depth--;
        else if (depth == 0 && emit.shared.text_is(t, "=")) {
            size_t q = p + 1, d2 = 0;
            for (; q < n->end; q++) {
                KToken u = emit.shared.tok(ast, q);
                if (emit.shared.text_is(u, "(") || emit.shared.text_is(u, "[") || emit.shared.text_is(u, "{")) d2++;
                else if (emit.shared.text_is(u, ")") || emit.shared.text_is(u, "]") || emit.shared.text_is(u, "}")) d2--;
                else if (d2 == 0 && (emit.shared.text_is(u, ",") || emit.shared.text_is(u, ";"))) break;
            }
            if (ncut >= MAX_EDITS) { emit.shared.limit(e, K_EMIT_LIMIT_EDITS); return; }
            size_t cs = emit.shared.tok_end(ast, p - 1), ce = emit.shared.tok_off(ast, q);
            if (ce > b) ce = b;
            cut[ncut][0] = cs; cut[ncut][1] = ce; ncut++;
            p = q;
        }
    }
    /* The edits are made outside the initializers only: an initializer is cut from
     * the header, so its edits (a table of a thousand tags has a thousand) are never
     * made. The declaration's size does not bound its edit list. */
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
            emit.lines.comment_edits(e, from, to, ed, &cnt);
        }
        if (c < ncut && cut[c][1] > from) from = cut[c][1];
    }
    for (size_t c = 0; c < ncut; c++) {
        if (cut[c][1] <= cut[c][0]) continue;
        emit.shared.push_edit(e, ed, &cnt, (Edit){ .kind = EDIT_DROP, .at = cut[c][0], .skip = cut[c][1] - cut[c][0], .name_tok = 0, .is_type = false });
    }
    emit.shared.sort_edits(ed, 0, cnt);
    emit.lines.drop_nested(ed, &cnt);
    if (!e->ok) return;
    e->n = 0;
    emit.shared.put_bytes(e, "extern ", 7);
    if (aggregate) emit.shared.put_aggregate_ref(e, aggregate);
    emit.lines.copy_edited(e, emit.shared.line_at(e, a), a, b, ed, cnt);
    emit.shared.put_bytes(e, ";\n", 2);
    if (e->ok && !emit.writer.at(&e->w, emit.shared.line_at(e, a), (keel_slice_char){ e->n, e->buf })) e->ok = false;
}

/* A module-level constexpr under C11 (backend §9.2, rules 1 and 2): the macro
 * and the checking object, both on the line of the constexpr. The cast binds
 * tighter than most operators, so an initializer of more than one token is
 * parenthesized; a single token (`4`) is not, as in golden 008. */
pub void emit_constexpr_c11(Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0) + 1;   /* past `constexpr` */
    size_t ln = emit.shared.line_at(e, emit.shared.first_off(e, n));
    size_t ts = emit.shared.tok_off(ast, k), te = emit.shared.tok_off(ast, n->name_first);
    while (te > ts && (ast->source.ptr[te - 1] == ' ' || ast->source.ptr[te - 1] == '\t')) te--;
    bool paren = n->end - 2 > n->name_first + 2;   /* more than one token */
    const char *s = ast->source.ptr;
    e->n = 0;
    emit.shared.put_bytes(e, "#define ", 8);
    emit.shared.put_mangled(e, n->name_first, false);
    emit.shared.put_bytes(e, " ((", 3);
    emit.shared.put_bytes(e, s + ts, te - ts);
    emit.shared.put_bytes(e, ")", 1);
    if (paren) emit.shared.put_bytes(e, "(", 1);
    size_t n0 = e->n;
    emit.shared.put_range(e, n->name_first + 2, n->end - 1);   /* the INIT without its comments, its names renamed as uses (backend §9.2) */
    emit.shared.continue_from(e, n0);    /* each line break of the INIT continues the macro (backend §9.2, rule 1) */
    if (paren) emit.shared.put_bytes(e, ")", 1);
    emit.shared.put_bytes(e, ")\n", 2);
    if (e->ok && !emit.writer.at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
    e->n = 0;
    emit.shared.put_bytes(e, "static const ", 13);
    emit.shared.put_bytes(e, s + ts, te - ts);
    emit.shared.put_bytes(e, " ", 1);
    emit.shared.put_mangled(e, n->name_first, false);
    emit.shared.put_bytes(e, "__chk = ", 8);
    if (paren) emit.shared.put_bytes(e, "(", 1);
    emit.shared.put_range(e, n->name_first + 2, n->end - 1);
    if (paren) emit.shared.put_bytes(e, ")", 1);
    /* a use of the object that generates no code (backend §9.2, rule 2) */
    emit.shared.put_bytes(e, "; _Static_assert(sizeof(", 24);
    emit.shared.put_mangled(e, n->name_first, false);
    emit.shared.put_bytes(e, "__chk) > 0, \"constexpr\");\n", 26);
    if (e->ok && !emit.writer.at(&e->w, ln, (keel_slice_char){ e->n, e->buf })) e->ok = false;
}

/* ---- the header bodies ---- */

/* The three forms of extern_c (backend §4.3.2, rules 9 and 10): `[type_h]` goes
 * to the .type.h, a plain one to the .h in the order of the source, and `priv`
 * to the .c, where its text stays. */
pub bool extern_c_type_h(const KAst *ast, const KAstNode *n) {
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
    return k + 1 < n->end && emit.shared.text_is(emit.shared.tok(ast, k + 1), "[");
}

pub bool extern_c_priv(const KAst *ast, const KAstNode *n) {
    return emit.shared.text_is(emit.shared.tok(ast, n->first), "priv");
}

/* the lines between the braces of an extern_c: from the line after its `{` up
 * to the line of its `}` (not included) */
pub void extern_c_lines(const Emit *e, const KAstNode *n, size_t *a, size_t *b) {
    *a = emit.shared.line_end(e, emit.shared.tok_off(e->ast, n->body_first - 1));
    *b = emit.shared.line_start(e, emit.shared.tok_off(e->ast, n->body_end));
}

/* `extern_c { … }` with its braces on one line (backend §4.3.2, rule 9): its text
 * is a line of its own, the line of the `{`, and the blanks at the braces leave
 * it. No other construction may share that line (supported() checks it). */
pub bool extern_c_inline(const KAst *ast, const KAstNode *n) {
    return !memchr(ast->source.ptr + emit.shared.tok_off(ast, n->body_first - 1), '\n',
                   emit.shared.tok_off(ast, n->body_end) - emit.shared.tok_off(ast, n->body_first - 1));
}

/* the text of a one-line extern_c, on the line of its `{` (see extern_c_inline); an
 * empty one writes nothing */
pub void extern_c_text(Emit *e, const KAstNode *n) {
    if (n->body_first >= n->body_end) return;
    size_t a = emit.shared.tok_off(e->ast, n->body_first), b = emit.shared.tok_end(e->ast, n->body_end - 1);
    emit.lines.emit_line(e, emit.shared.line_at(e, a), a, b);
}

/* ---- supported(): the module-level declarations, each the shape its own
 * emission (above) already assumes. One function per K_AST_* kind of
 * supported's switch, named like the handles_* of an island, so
 * the dispatcher in supported.k stays a dispatcher. */

/* import_c <x>; (the <...> form, several tokens) or import_c "x"; (one token) */
pub bool handles_import_c(const KAst *ast, const KAstNode *n) {
    if (n->end - n->first < 3) return false;
    if (emit.shared.tok(ast, n->first + 1).ptr[0] == '"') {
        if (n->end - n->first != 3) return false;
    } else {
        if (n->end - n->first < 5) return false;
        if (emit.shared.tok(ast, n->first + 1).ptr[0] != '<') return false;
        if (!emit.shared.text_is(emit.shared.tok(ast, n->end - 2), ">")) return false;
    }
    return emit.shared.text_is(emit.shared.tok(ast, n->end - 1), ";");
}

/* [pub|priv] struct|union NAME { … }; and typedef (decl-struct, decl-typedef).
 * `extent struct`: a shape of its own (backend §5.15). `prev` is the node just
 * before `n`, or NULL at the first node of the module — a typedef's declarators
 * share its span (`typedef struct {…} P, *PP;`), and a struct node after
 * another node of the same span is refused: its variables come first. */
pub bool handles_type(const KAst *ast, const KAstNode *n, const KAstNode *prev) {
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
    if (emit.shared.text_is(emit.shared.tok(ast, k), "extent")) return emit.shared.is_extent(ast, n);
    if (k >= n->end) return false;
    if (!emit.shared.text_is(emit.shared.tok(ast, k), "typedef") && !emit.shared.text_is(emit.shared.tok(ast, k), "struct") &&
        !emit.shared.text_is(emit.shared.tok(ast, k), "union")) return false;
    if (prev && prev->first == n->first && prev->kind != K_AST_TYPE) return false;
    return emit.arrays.supported_struct_arrays(ast, n);
}

/* [pub|priv] tags N [A, B = 3]; both go to the .type.h (backend §5.6, rule 1);
 * a value is a number, optionally negative */
pub bool handles_tags(const KAst *ast, const KAstNode *n) {
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
    if (n->name_first >= n->name_end || n->name_first != k + 1) return false;
    if (n->end - n->name_first < 4 || !emit.shared.text_is(emit.shared.tok(ast, n->name_first + 1), "[")) return false;
    for (size_t i = n->name_first + 2; i + 2 < n->end; i++) {
        if (!emit.shared.text_is(emit.shared.tok(ast, i), "=")) continue;
        size_t v = i + 1;
        if (emit.shared.text_is(emit.shared.tok(ast, v), "-")) v++;
        char c = emit.shared.tok(ast, v).ptr[0];
        if (c < '0' || c > '9') return false;
    }
    return true;
}

/* [pub|priv] constexpr T NAME = INIT; INIT not naming the module */
pub bool handles_constexpr(const KAst *ast, const KAstNode *n) {
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
    if (n->name_first >= n->name_end || n->name_first + 2 >= n->end - 1 || n->name_first <= k + 1) return false;
    if (!emit.shared.text_is(emit.shared.tok(ast, k), "constexpr") || !emit.shared.text_is(emit.shared.tok(ast, n->name_first + 1), "=")) return false;
    return ast->source.len != 0;
}

/* several declarators (`pub int x = 1, y = 2;`): one node each, sharing the span;
 * an `array` list takes its declarators after the first as `name[` (arrays.k reads them) */
pub bool handles_variable(const KAst *ast, const KAstNode *n) {
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
    bool arr = k < n->end && emit.shared.text_is(emit.shared.tok(ast, k), "array");
    size_t depth = 0;
    for (size_t p = n->first; p < n->end && arr; p++) {
        KToken t = emit.shared.tok(ast, p);
        if (emit.shared.text_is(t, "(") || emit.shared.text_is(t, "[") || emit.shared.text_is(t, "{")) depth++;
        else if (emit.shared.text_is(t, ")") || emit.shared.text_is(t, "]") || emit.shared.text_is(t, "}")) depth--;
        else if (depth == 0 && emit.shared.text_is(t, ",") &&
                 !(p + 2 < n->end && emit.shared.text_is(emit.shared.tok(ast, p + 2), "["))) return false;
    }
    return true;
}

/* whether `e` holds one node alone on the line it occupies — the test an
 * inline extern_c needs (backend §4.3.2, rule 9): no other construction may
 * share its line */
priv bool decls_alone_on_line(const Emit *e, const KAstNode *n) {
    size_t a = emit.shared.line_start(e, emit.shared.first_off(e, n)), b = emit.shared.line_end(e, emit.shared.last_end(e, n));
    for (size_t i = 0; i < e->ast->nodes.len; i++) {
        const KAstNode *m = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (m != n && emit.shared.overlaps(e, m, a, b)) return false;
    }
    return true;
}

/* [pub|priv] extern_c [[type_h]] { … } (the plain, `[type_h]` and `priv` forms) */
pub bool handles_extern_c(const Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
    if (k + 1 >= n->end || !emit.shared.text_is(emit.shared.tok(ast, k), "extern_c")) return false;
    if (emit.shared.text_is(emit.shared.tok(ast, k + 1), "[")) {
        if (k + 4 >= n->end || !emit.shared.text_is(emit.shared.tok(ast, k + 2), "type_h") ||
            !emit.shared.text_is(emit.shared.tok(ast, k + 3), "]") || !emit.shared.text_is(emit.shared.tok(ast, k + 4), "{")) return false;
    } else {
        /* the plain form (.h, with or without `pub`) and `priv` (.c) */
        if (!emit.shared.text_is(emit.shared.tok(ast, k + 1), "{")) return false;
    }
    if (n->body_first == (size_t)-1 || n->body_end == (size_t)-1) return false;
    /* one line: its text is a line of its own, and no other construction may share it */
    if (extern_c_inline(ast, n) && !decls_alone_on_line(e, n)) return false;
    return true;
}

/* A forward declaration with a definition in this module stays in the .c.
 * The .h takes the public prototype from the definition. Drafts are omitted. */
pub bool handles_function(const Emit *e, const KAstNode *n) {
    const KAst *ast = e->ast;
    if (n->body_first == (size_t)-1)
        return emit.shared.text_is(emit.shared.tok(ast, n->end - 1), ";");
    if (n->body_first < 2) return false;
    if (!emit.shared.text_is(emit.shared.tok(ast, n->body_first - 1), "{") || !emit.shared.text_is(emit.shared.tok(ast, n->body_first - 2), ")"))
        return false;
    return emit.constexpr_block.supported_constblock(e, n);
}

/* whether a function of the instance names a declaration of the generic's
 * .type.h (a type, a constant, a set): it reaches it through that header
 * (backend §4.4.1, rule 4) */
pub bool uses_share(const Emit *e) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (skip(e, n)) continue;
        for (size_t j = n->first; j < n->end; j++) {
            KToken t = emit.shared.tok(ast, j);
            if (!token_is_ident(t)) continue;
            const KAstNode *d = emit.shared.declared_at(e, j);
            if (d && !emit.generic.generic_out(ast, d) && (d->kind == K_AST_TYPE || d->kind == K_AST_CONSTEXPR || d->kind == K_AST_TAGS))
                return true;
        }
    }
    return false;
}

/* whether this file leaves `n` out: a module writes its share (generic_out
 * false); an instance (e->inst), the functions that belong to it */
bool skip(const Emit *e, const KAstNode *n) {
    if (n->is_draft) return true;
    bool out = emit.generic.generic_out(e->ast, n);
    /* a function over a protocol is neither: one instance per concrete type (backend §5.19) */
    if (!e->inst) return out;
    if (e->inst->proto_fn.len) {   /* the functions of that name over the protocol */
        if (n->kind != K_AST_FUNCTION || !emit.generic.over_protocol(e->ast, n)) return true;
        KToken t = emit.shared.tok(e->ast, n->name_first);
        return t.len != e->inst->proto_fn.len || memcmp(t.ptr, e->inst->proto_fn.ptr, t.len) != 0;
    }
    if (out && n->kind == K_AST_TYPE && emit.shared.is_extent(e->ast, n)) return false;
    if (!(out && n->kind == K_AST_FUNCTION && !emit.generic.over_protocol(e->ast, n))) return true;
    if (emit.generic.other_modifier(e, n)) return true;
    /* a verb the instance loses (spec §4.3, rules 11 to 13): the parser's list */
    KToken name = emit.shared.tok(e->ast, n->name_first);
    size_t arity = emit.roles.param_count(e->ast, n);
    for (size_t k = 0; k < e->inst->unavailable_count; k++) {
        const KUnavailable *u = &e->inst->unavailable[k];
        if (u->arity == arity && u->verb.len == name.len && memcmp(u->verb.ptr, name.ptr, name.len) == 0) return true;
    }
    return false;
}
