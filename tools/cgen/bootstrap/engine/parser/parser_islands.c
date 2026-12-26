/* parser/parser_islands.c — generated from parser/islands.k by cgen, C11 profile. */
#include "parser/parser_islands.h"
#line 1 "parser/islands.k"





























































static KToken parser_islands_isl_tok(const KAst *a, size_t i);

static bool parser_islands_isl_live(const KAst *a, size_t i);

static bool parser_islands_isl_punct(const KAst *a, size_t i, const char *s);

static bool parser_islands_isl_word(const KAst *a, size_t i, const char *s);

static bool parser_islands_isl_ident(const KAst *a, size_t i);

static size_t parser_islands_isl_index_at(const KAst *a, size_t from, const char *ptr);

static KToken parser_islands_isl_enter(const KAst *a, size_t i, KLexer *lexer, TKPpKind *pp);

static size_t parser_islands_isl_close_paren(const KAst *a, size_t open, size_t end);

static size_t parser_islands_isl_close_bracket(const KAst *a, size_t open, size_t end);

static void parser_islands_isl_put(Text *t, const char *p, size_t n);

static void parser_islands_isl_put_str(Text *t, const char *s);

static void parser_islands_isl_put_uint(Text *t, size_t v);

static void parser_islands_isl_put_tokens(Text *t, const KAst *a, size_t first, size_t end);

static void parser_islands_isl_put_glued(Text *t, const KAst *a, size_t first, size_t end);

static void parser_islands_isl_put_source(Text *t, const char *p, const char *end);

static keel_slice_char parser_islands_isl_keep(Ctx *c, const Text *t);

static bool parser_islands_isl_emit(Ctx *c, KIslandKind kind, size_t anchor, const Text *t);

static bool parser_islands_isl_emit_traversal(Ctx *c, KIslandKind kind, size_t anchor, const Text *t, KTraversal tr, keel_slice_char sym, keel_slice_char verbs);

static const Local *parser_islands_isl_find_local(const Ctx *c, keel_slice_char name);

static bool parser_islands_isl_digits(keel_slice_char s, long *out);

static bool parser_islands_isl_decimal_of_token(const Ctx *c, KToken t, long *out);

static bool parser_islands_isl_decimal_of(const Ctx *c, Range r, long *out);

static size_t parser_islands_isl_dims_of(const Ctx *c, keel_slice_char text, long out[8]);

static void parser_islands_isl_add_local(Ctx *c, Local local);

static int parser_islands_isl_rank_of(const char *p, const char *end);

static const KAstNode *parser_islands_isl_node_at(const KAst *a, size_t i);

static const KAstNode *parser_islands_isl_module_node(const KAst *a);

static bool parser_islands_isl_generic(const KAst *a);

static void parser_islands_isl_put_module_prefix(Text *t, const KAst *a);

static bool parser_islands_isl_module_named(const KAst *a, const char *name);

static bool parser_islands_isl_module_in_base(const KAst *a);

static bool parser_islands_isl_binder(const KAst *a, keel_slice_char name);

static void parser_islands_unknown_arguments_of_type(Ctx *c, const KAstNode *n);

static keel_slice_char parser_islands_isl_modifier_of(const KAst *a);

static bool parser_islands_isl_is_modifier(const KAst *a, KToken t);

static bool parser_islands_isl_names_instance(const KAst *a, const KAstNode *fn);

static size_t parser_islands_isl_params_of(const KAst *a, const KAstNode *fn, Param *out, size_t cap, bool *variadic);

static Sig parser_islands_isl_find_verb(const KAst *a, keel_slice_char verb, size_t arity);

static bool parser_islands_isl_put_verb_suffix(const Ctx *c, const KType *k, const Sig *sig, size_t arity, Text *t);

static const KModule *parser_islands_isl_module_before_member(const KAst *a, size_t member);

static const KModule *parser_islands_isl_module_alias_at(const KSymbolTable *symbols, const KAst *a, size_t i, size_t *qlen);

static const KModule *parser_islands_isl_module_alias_at_ex(const KSymbolTable *symbols, const KAst *a, size_t i, size_t *qlen,
                                       bool *indirect);

static const KModule *parser_islands_isl_module_by_name(const KSymbolTable *symbols, const char *name);

static bool parser_islands_isl_protocol_decl(const Ctx *c, const KAst *home, keel_slice_char name, KProtocolDecl *out, int depth);

static bool parser_islands_isl_satisfies(Ctx *c, const KAst *own, keel_slice_char receiver, const KProtocolDecl *pd, Text *missing, KToken at);

static bool parser_islands_isl_returns_associated(const KAst *home, const KAstNode *fn);

static const KProtocolVerb *parser_islands_isl_verb_for_return(const KAst *home, const KAstNode *fn, const KProtocolDecl *pd);

static keel_slice_char parser_islands_isl_range_text(const KAst *a, Range r);

static void parser_islands_isl_diag3(Ctx *c, KDiagId id, keel_slice_char at, keel_slice_char x, keel_slice_char y, keel_slice_char z);

static keel_slice_char parser_islands_isl_alias_of(const KSymbolTable *symbols, const KModule *m);

static KToken parser_islands_isl_enter_text(keel_slice_char text, KLexer *lexer, TKPpKind *pp);

static Shape parser_islands_isl_container_shape(const KAst *a, Range r);

static const Local *parser_islands_isl_arg_local(const Ctx *c, Range r);

static KType *parser_islands_isl_kt(Ctx *c, int t);

static const char *parser_islands_isl_kt_symbol(const Ctx *c, int t);

static int parser_islands_isl_kt_new(Ctx *c);

static void parser_islands_isl_kt_set_symbol(KType *k, const char *s, size_t n);

static const KAst *parser_islands_isl_ast_of(const Ctx *c, const KModule *m);

static int parser_islands_isl_kt_from_text(Ctx *c, const KSymbolTable *symbols, keel_slice_char text);

static size_t parser_islands_isl_binders_of(const KAst *home, keel_slice_char out[8]);

static int parser_islands_isl_kt_from_home(Ctx *c, const KAst *home, keel_slice_char text, int inst);

static int parser_islands_isl_ret_type(Ctx *c, const KAst *home, const KAstNode *fn, int inst);

static int parser_islands_isl_type_of(Ctx *c, Range r);

static void parser_islands_isl_resolution_begin(Ctx *c);

static void parser_islands_isl_resolution_end(Ctx *c);

static bool parser_islands_isl_call_at(Ctx *c, size_t i);

static bool parser_islands_isl_tag_of_some_set(const KAst *where, keel_slice_char name);

static void parser_islands_isl_name_island(Ctx *c, size_t i);

static size_t parser_islands_isl_own_qualified_name(Ctx *c, size_t i);

static int parser_islands_isl_chain_search(Ctx *c, const KSymbol *via, int it, const char *const *protos, size_t nprotos, Range box, IslChain *out);

static size_t parser_islands_isl_qualified_name(Ctx *c, size_t i, size_t qlen, const KModule *module_);

static bool parser_islands_isl_tag_qualified(Ctx *c, size_t i);

static bool parser_islands_isl_proto_param(Ctx *c, size_t i, size_t *next);

static bool parser_islands_isl_is_arena(const KAst *a, const KSpecifier *spec);

static void parser_islands_isl_note_shadow(Ctx *c, KToken name);

static bool parser_islands_isl_binder_of(const KAst *a, const KAstNode *fn, KToken name);

static bool parser_islands_isl_c_declares(const KAst *a, size_t i, size_t from);

static bool parser_islands_isl_c_param_declares(const KAst *a, size_t i, size_t from);

static size_t parser_islands_isl_declaration(Ctx *c, size_t i, const KSpecifier *spec, KLexer *lexer, KToken next, bool signature,
                   bool declarators);

static size_t parser_islands_isl_array_decl(Ctx *c, size_t i, bool signature);

static bool parser_islands_isl_container_verb(const KType *k, const KAst *home, keel_slice_char verb, size_t arity, Text *tx, bool *adapt);

static bool parser_islands_isl_path_forms(Ctx *c, size_t i);

static bool parser_islands_path_groups(Ctx *c, size_t i, size_t j);

static bool parser_islands_isl_signature_of(const KAstNode *n, size_t i);

static void parser_islands_isl_block_constexpr(Ctx *c, size_t i);

static bool parser_islands_isl_assignment_op(const KAst *a, size_t i);

static bool parser_islands_isl_after_operand(const KAst *a, size_t i);

static void parser_islands_isl_check_uses(Ctx *c, size_t i);

static void parser_islands_isl_put_range(Text *t, const KAst *a, size_t first, size_t end);

static size_t parser_islands_isl_enclosing_brace(const KAst *a, size_t from, size_t i);

static const char *parser_islands_isl_control_before(const KAst *a, size_t from, size_t j);

static bool parser_islands_isl_tags_decl(const KAst *where, keel_slice_char name, KTagsDecl *out);

static void parser_islands_isl_extent_island(Ctx *c, const KAstNode *n);

static bool parser_islands_opens_parameters(const KAst *a, size_t i, size_t name);

static size_t parser_islands_parameter_type(const KAst *a, size_t i);

static void parser_islands_isl_struct_fields(Ctx *c, const KAstNode *n);

static void parser_islands_isl_typedef_specifier(Ctx *c, const KAstNode *n);

static size_t parser_islands_isl_column_access(Ctx *c, size_t i, size_t open, bool *any);

static void parser_islands_isl_walk(Ctx *c, const KAstNode *n);

static Range parser_islands_isl_param_type(const KAst *home, const Param *p);

static size_t parser_islands_isl_call_args(const KAst *a, size_t open, size_t close, Range *first);

static bool parser_islands_isl_verb_available(Ctx *c, const KAst *home, const KAstNode *fn, int t, const char **cause);

static size_t parser_islands_isl_instances_in(Ctx *c, int t, int *out, size_t n, size_t cap, int depth);

static int parser_islands_isl_kt_deep(Ctx *c, const KType *nodes, int t);

static int parser_islands_isl_local_of(const Ctx *c, Range r);

static bool parser_islands_isl_call_probe(Ctx *c, Range r, CallProbe *out);

static void parser_islands_isl_produce(Ctx *c, int p, const int *parents, int np);

static void parser_islands_isl_returned_from(Ctx *c, KToken at, const int *srcs, int ns, bool origin_too);

static void parser_islands_isl_check_return(Ctx *c, size_t i, size_t end);

static void parser_islands_isl_check_protocol_roles(Ctx *c, const KAstNode *fn);

static void parser_islands_isl_roles_at_call(Ctx *c, const KAst *home, const Sig *sig, const Range *args, size_t argc, size_t callee,
                   keel_slice_char verb);

static void parser_islands_isl_record_seed(Ctx *c, int t, const char *symbol, KClosureKind kind, const KModule *module_);

static void parser_islands_isl_record_protocol_seed_plain(Ctx *c, const char *symbol, const KModule *proto_module,
                                     const KModule *concrete_module, const char *concrete_symbol,
                                     size_t concrete_symbol_len, keel_slice_char fn_name);

static void parser_islands_isl_instance_decl(Ctx *c, const KAstNode *n);

static void parser_islands_isl_check_generic(Ctx *c);

static void parser_islands_isl_check_modifiers(Ctx *c);

static void parser_islands_isl_check_collisions(Ctx *c);

static void parser_islands_isl_check_alias_types(Ctx *c);

static void parser_islands_isl_check_name(Ctx *c, KToken name, bool top, bool function);

static bool parser_islands_isl_spec_byref(const KAst *a, const KSpecifier *spec);

static void parser_islands_isl_check_arguments(Ctx *c, const KSpecifier *spec, KToken at);

static void parser_islands_isl_check_declarations(Ctx *c);

static void parser_islands_isl_check_constexpr(Ctx *c, size_t kw, size_t end);

static void parser_islands_isl_check_protocols(Ctx *c);

static void parser_islands_isl_check_jumps(Ctx *c, const KAstNode *fn);

static void parser_islands_isl_check_layout(Ctx *c);

static bool parser_islands_pool(Ctx *c, const char *p, size_t n, size_t *at);

static const KModule *parser_islands_ast_module(const Ctx *c, const KAst *home);

static int parser_islands_call_core(Ctx *c, size_t callee, size_t verb, size_t open, const KModule *module_);

static bool parser_islands_tags_has_item(const KAst *where, keel_slice_char set, keel_slice_char item);

static size_t parser_islands_inst_arg_end(Ctx *c, size_t i, int depth);

static void parser_islands_check_type_params(Ctx *c, const KAstNode *fn);

static void parser_islands_check_protocol_body(Ctx *c, const KAstNode *fn);



static KToken parser_islands_isl_tok(const KAst *a, size_t i) { return keel_buffer_KLexeme_ptr(&a->tokens, i)->token; }

static bool parser_islands_isl_live(const KAst *a, size_t i) {
    return i < a->tokens.len && !keel_buffer_KLexeme_ptr(&a->tokens, i)->directive;
}

static bool parser_islands_isl_punct(const KAst *a, size_t i, const char *s) {
    if (!parser_islands_isl_live(a, i)) return false;

    if (s[0] == '.' && s[1] == '.' && !s[2]) return token_is_dots(parser_islands_isl_tok(a, i));
    return token_is_punct(parser_islands_isl_tok(a, i), s);
}

static bool parser_islands_isl_word(const KAst *a, size_t i, const char *s) { return parser_islands_isl_live(a, i) && token_spelled(parser_islands_isl_tok(a, i), s); }

static bool parser_islands_isl_ident(const KAst *a, size_t i) { return parser_islands_isl_live(a, i) && token_is_ident(parser_islands_isl_tok(a, i)); }


static size_t parser_islands_isl_index_at(const KAst *a, size_t from, const char *ptr) {
    size_t k = from;
    while (k < a->tokens.len && parser_islands_isl_tok(a, k).ptr < ptr) k++;
    return k;
}

static KToken parser_islands_isl_enter(const KAst *a, size_t i, KLexer *lexer, TKPpKind *pp) {
    KToken t = parser_islands_isl_tok(a, i);
    lexer_init(lexer, (keel_slice_char){ (size_t)(a->source.ptr + a->source.len - t.ptr), t.ptr }, NULL);
    return lexer_next(lexer, pp);
}






static KLexeme parser_islands_lexeme(const KAst *a, size_t i) { return *keel_buffer_KLexeme_ptr(&a->tokens, i); }


static size_t parser_islands_isl_close_paren(const KAst *a, size_t open, size_t end) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_PAREN);
    for (size_t j = open; j < end; j++) {
        KLexeme l = parser_islands_lexeme(a, j);
        group_depth_feed(&gd, l.token, l.pp_kind);
        if (gd.depth == 0 && parser_islands_isl_punct(a, j, ")")) return j;
    }
    return SIZE_MAX;
}

static size_t parser_islands_isl_close_bracket(const KAst *a, size_t open, size_t end) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_ANY);
    for (size_t j = open; j < end; j++) {
        KLexeme l = parser_islands_lexeme(a, j);
        group_depth_feed(&gd, l.token, l.pp_kind);
        if (gd.depth == 0 && (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}")))
            return parser_islands_isl_punct(a, j, "]") ? j : SIZE_MAX;
    }
    return SIZE_MAX;
}



static void parser_islands_isl_put(Text *t, const char *p, size_t n) {
    if (n > sizeof t->s - t->n) { t->ok = false; return; }
    memcpy(t->s + t->n, p, n);
    t->n += n;
}

static void parser_islands_isl_put_str(Text *t, const char *s) { parser_islands_isl_put(t, s, strlen(s)); }

static void parser_islands_isl_put_uint(Text *t, size_t v) {
    char d[24]; size_t k = 0;
    do { d[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k) parser_islands_isl_put(t, &d[--k], 1);
}


static void parser_islands_isl_put_tokens(Text *t, const KAst *a, size_t first, size_t end) {
    for (size_t j = first; j < end; j++) {
        KToken k = parser_islands_isl_tok(a, j);
        if (j > first) {
            KToken p = parser_islands_isl_tok(a, j - 1);
            bool dot = token_is_punct(k, ".") || token_is_punct(p, ".");
            bool bracket = token_is_punct(k, "(") || token_is_punct(k, ")") ||
                           token_is_punct(k, ",") || token_is_punct(p, "(");
            if (!dot && !bracket) parser_islands_isl_put(t, " ", 1);
        }
        parser_islands_isl_put(t, k.ptr, k.len);
    }
}

static void parser_islands_isl_put_glued(Text *t, const KAst *a, size_t first, size_t end) {
    for (size_t j = first; j < end; j++) parser_islands_isl_put(t, parser_islands_isl_tok(a, j).ptr, parser_islands_isl_tok(a, j).len);
}


static void parser_islands_isl_put_source(Text *t, const char *p, const char *end) {
    bool space = false, any = false;
    for (; p < end; p++) {
        if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') { space = any; continue; }
        if (space) parser_islands_isl_put(t, " ", 1);
        parser_islands_isl_put(t, p, 1);
        space = false;
        any = true;
    }
}






static keel_slice_char parser_islands_isl_keep(Ctx *c, const Text *t) {
    KAst *a = c->ast;
    if (c->draft_checks_only) return (keel_slice_char){0};
    if (!t->ok || t->n > a->island_text.cap - a->island_text.len) return diag_text("its verbs");
    char *at = a->island_text.ptr + a->island_text.len;
    memcpy(at, t->s, t->n);
    a->island_text.len += t->n;
    return (keel_slice_char){ t->n, at };
}


static KIsland *parser_islands_put_island(Ctx *c, KIslandKind kind, size_t anchor, const Text *t, size_t extra_text, bool traversal) {
    KAst *a = c->ast;
    if (!t->ok || a->islands.len == a->islands.cap || t->n + extra_text > a->island_text.cap - a->island_text.len ||
        (traversal && a->traversals.len == a->traversals.cap)) {
        if (!c->failed) {
            KToken at = parser_islands_isl_tok(a, anchor);
            diag_emit(c->diag, K_DIAG_CAPACITY, at, (KDiagArgs){{ diag_text("this module has more islands than the cgen holds (one per token, with 32 bytes of detail per token): split the module") }});
            c->failed = true;
        }
        return NULL;
    }
    size_t pos = a->islands.len;
    while (!c->keep_islands && pos > 0 && keel_buffer_KIsland_ptr(&a->islands, pos - 1)->anchor > anchor) pos--;
    memmove(a->islands.ptr + pos + 1, a->islands.ptr + pos, (a->islands.len - pos) * sizeof *a->islands.ptr);
    a->islands.len++;
    KIsland *is = keel_buffer_KIsland_ptr(&a->islands, pos);
    *is = (KIsland){ .kind = kind, .anchor = anchor, .text = a->island_text.len, .text_len = t->n };
    memcpy(a->island_text.ptr + a->island_text.len, t->s, t->n);
    a->island_text.len += t->n;
    return is;
}

static bool parser_islands_isl_emit(Ctx *c, KIslandKind kind, size_t anchor, const Text *t) {
    if (c->quiet || c->draft_checks_only) return true;
    return parser_islands_put_island(c, kind, anchor, t, 0, false) != NULL;
}


static size_t parser_islands_keep_text(KAst *a, keel_slice_char s) {
    size_t at = a->island_text.len;
    if (s.len) memcpy(a->island_text.ptr + at, s.ptr, s.len);
    a->island_text.len += s.len;
    return at;
}

static bool parser_islands_isl_emit_traversal(Ctx *c, KIslandKind kind, size_t anchor, const Text *t, KTraversal tr, keel_slice_char sym, keel_slice_char verbs) {
    if (c->quiet || c->draft_checks_only) return true;
    KAst *a = c->ast;
    KIsland *is = parser_islands_put_island(c, kind, anchor, t, sym.len + verbs.len, true);
    if (!is) return false;
    tr.sym = parser_islands_keep_text(a, sym); tr.sym_len = sym.len;
    tr.verbs = parser_islands_keep_text(a, verbs); tr.verbs_len = verbs.len;
    is->trav = (uint32_t)a->traversals.len;
    *keel_buffer_storage_KTraversal_push(&a->traversals) = tr;
    return true;
}



static const Local *parser_islands_isl_find_local(const Ctx *c, keel_slice_char name) {
    for (size_t i = c->local_count; i-- > 0;)
        if (k_symtab_same_name(c->locals[i].name, name)) return &c->locals[i];
    return NULL;
}



static bool parser_islands_isl_digits(keel_slice_char s, long *out) {
    while (s.len && (s.ptr[0] == ' ' || s.ptr[0] == '\t' || s.ptr[0] == '\n')) { s.ptr++; s.len--; }
    while (s.len && (s.ptr[s.len - 1] == ' ' || s.ptr[s.len - 1] == '\t' || s.ptr[s.len - 1] == '\n')) s.len--;
    if (!s.len || s.len > (sizeof(long) >= 8 ? 18 : 9)) return false;
    long v = 0;
    for (size_t i = 0; i < s.len; i++) {
        if (s.ptr[i] < '0' || s.ptr[i] > '9') return false;
        v = v * 10 + (s.ptr[i] - '0');
    }
    *out = v;
    return true;
}

static bool parser_islands_isl_decimal_of_token(const Ctx *c, KToken t, long *out) {
    if (token_is_number(t)) return parser_islands_isl_digits(t, out);
    if (!token_is_ident(t)) return false;
    const Local *l = parser_islands_isl_find_local(c, t);
    if (l) return l->is_constexpr && parser_islands_isl_digits(l->value, out);
    const KSymbol *sym = names_resolve(c->ast->symbols, t);
    return sym && sym->kind == K_SYM_CONSTANT && parser_islands_isl_digits(sym->value, out);
}

static bool parser_islands_isl_decimal_of(const Ctx *c, Range r, long *out) {
    return r.end == r.first + 1 && parser_islands_isl_decimal_of_token(c, parser_islands_isl_tok(c->ast, r.first), out);
}



static size_t parser_islands_isl_dims_of(const Ctx *c, keel_slice_char text, long out[8]) {
    KLexer lexer;
    lexer_init(&lexer, text, NULL);
    TKPpKind pp;
    size_t n = 0, depth = 0, tokens = 0;
    KToken only = {0};
    for (KToken t = lexer_next(&lexer, &pp); t.len; t = lexer_next(&lexer, &pp)) {
        bool open = token_is_punct(t, "["), close = token_is_punct(t, "]");
        if (open && depth++ == 0) { tokens = 0; continue; }
        if (close && --depth == 0) {
            long v;
            if (n < 8) out[n++] = tokens == 1 && parser_islands_isl_decimal_of_token(c, only, &v) ? v : -1;
            continue;
        }
        if (depth == 1 && token_is_punct(t, ",")) {
            long v;
            if (n < 8) out[n++] = tokens == 1 && parser_islands_isl_decimal_of_token(c, only, &v) ? v : -1;
            tokens = 0;
            continue;
        }
        if (depth >= 1) { tokens++; only = t; }
    }
    return n;
}

static void parser_islands_isl_add_local(Ctx *c, Local local) {
    if (c->local_count == K_LOCALS_MAX) {
        if (!c->failed) {
            diag_emit(c->diag, K_DIAG_CAPACITY, local.name, (KDiagArgs){{ diag_text("more than 128 variables visible at once (locals and the file's own): the cgen holds 128; split the function or the module") }});
            c->failed = true;
        }
        return;
    }
    local.depth = c->depth;

    for (size_t k = 0; k < c->pending_count; k++)
        if (k_symtab_same_name(c->pending[k].name, local.name) && local.decl_at < c->pending[k].until &&
            c->pending[k].parent >= 0 && (size_t)c->pending[k].parent < c->local_count) {
            local.deps[0] = c->pending[k].parent;
            local.ndeps = 1;
            local.local_origin = c->locals[c->pending[k].parent].local_origin;
        }
    c->locals[c->local_count++] = local;
}



static int parser_islands_isl_rank_of(const char *p, const char *end) {
    int rank = 0, depth = 0;
    for (; p < end; p++) {
        if (*p == '[' || *p == '(' || *p == '{') { if (depth++ == 0 && *p == '[') rank++; }
        else if (*p == ']' || *p == ')' || *p == '}') depth--;
        else if (*p == ',' && depth == 1) rank++;
    }
    return rank;
}



static const KAstNode *parser_islands_isl_node_at(const KAst *a, size_t i) { return keel_buffer_KAstNode_ptr(&a->nodes, i); }

static const KAstNode *parser_islands_isl_module_node(const KAst *a) { return parser_islands_isl_node_at(a, a->module); }

static bool parser_islands_isl_generic(const KAst *a) {
    const KAstNode *m = parser_islands_isl_module_node(a);
    return m->dim_first != m->dim_end || m->tags_first != m->tags_end || m->type_first != m->type_end;
}


static void parser_islands_isl_put_module_prefix(Text *t, const KAst *a) {
    const KAstNode *m = parser_islands_isl_module_node(a);
    for (size_t j = m->name_first; j < m->name_end; j++) {
        if (parser_islands_isl_punct(a, j, ".")) parser_islands_isl_put(t, "_", 1);
        else parser_islands_isl_put(t, parser_islands_isl_tok(a, j).ptr, parser_islands_isl_tok(a, j).len);
    }
}

static bool parser_islands_isl_module_named(const KAst *a, const char *name) {
    const KAstNode *m = parser_islands_isl_module_node(a);
    char buf[64]; size_t n = 0;
    for (size_t j = m->name_first; j < m->name_end; j++) {
        KToken k = parser_islands_isl_tok(a, j);
        if (k.len > sizeof buf - n) return false;
        memcpy(buf + n, k.ptr, k.len); n += k.len;
    }
    return n == strlen(name) && memcmp(buf, name, n) == 0;
}




static bool parser_islands_isl_module_in_base(const KAst *a) {
    const KAstNode *m = parser_islands_isl_module_node(a);
    return m->kind == K_AST_MODULE && m->name_first < m->name_end &&
           token_spelled(parser_islands_isl_tok(a, m->name_first), "keel");
}

static bool parser_islands_isl_binder(const KAst *a, keel_slice_char name) {
    const KAstNode *m = parser_islands_isl_module_node(a);
    for (size_t j = m->type_first; j < m->type_end; j++)
        if (parser_islands_isl_ident(a, j) && k_symtab_same_name(parser_islands_isl_tok(a, j), name)) return true;
    return false;
}

static keel_slice_char parser_islands_isl_modifier_of(const KAst *a) {
    for (size_t i = 0; i < a->nodes.len; i++)
        if (parser_islands_isl_node_at(a, i)->kind == K_AST_MODIFIER)
            return parser_islands_isl_tok(a, parser_islands_isl_node_at(a, i)->name_first);
    return (keel_slice_char){0};
}


static bool parser_islands_isl_is_modifier(const KAst *a, KToken t) {
    for (size_t i = 0; i < a->nodes.len; i++)
        if (parser_islands_isl_node_at(a, i)->kind == K_AST_MODIFIER && k_symtab_same_name(parser_islands_isl_tok(a, parser_islands_isl_node_at(a, i)->name_first), t))
            return true;
    return false;
}






static size_t parser_islands_isl_params_of(const KAst *a, const KAstNode *fn, Param *out, size_t cap, bool *variadic) {
    size_t open = fn->name_end, n = 0, depth = 0, start = open + 1;
    if (variadic) *variadic = false;
    if (!parser_islands_isl_punct(a, open, "(")) return 0;
    for (size_t j = open + 1; j < a->tokens.len; j++) {
        bool closing = false;
        if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[")) depth++;
        else if (parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, ")")) {
            if (depth) depth--;
            else if (parser_islands_isl_punct(a, j, ")")) closing = true;
        }
        if (!closing && !(depth == 0 && parser_islands_isl_punct(a, j, ","))) continue;
        bool is_ellipsis = j == start + 1 && parser_islands_isl_punct(a, start, "...");
        if (is_ellipsis && variadic) *variadic = true;
        if (j > start && !is_ellipsis && !(j == start + 1 && parser_islands_isl_word(a, start, "void"))) {
            if (n == cap) return SIZE_MAX;

            KRole role = parser_decls_token_role(parser_islands_isl_tok(a, start)), inv = K_ROLE_NONE;
            size_t lead = role != K_ROLE_NONE ? start + 1 : start;
            bool bad = false;
            KRole second = role != K_ROLE_NONE ? parser_decls_token_role(parser_islands_isl_tok(a, lead)) : K_ROLE_NONE;
            if (second != K_ROLE_NONE) {

                bool first_inv = role == K_ROLE_INVALIDATES || role == K_ROLE_CONSUMES;
                bool second_inv = second == K_ROLE_INVALIDATES || second == K_ROLE_CONSUMES;
                if (first_inv == second_inv) bad = true;
                else if (first_inv) { inv = role; role = second; }
                else inv = second;
                lead++;
            }
            Param p = { .is_type = parser_islands_isl_word(a, lead, "type"), .is_array = parser_islands_isl_word(a, lead, "array"),
                        .role = role, .inv = inv, .bad_roles = bad, .lead = lead, .first = start, .end = j };
            for (size_t k = lead; k < j; k++) {
                if (parser_islands_isl_punct(a, k, "*") || (parser_islands_isl_punct(a, k, "[") && !p.is_array)) p.pointer = true;
                if (parser_islands_isl_punct(a, k, "(") && k + 1 < j && parser_islands_isl_punct(a, k + 1, "*")) p.is_fnptr = true;
                if (!p.base.len && parser_islands_isl_ident(a, k) && !((p.is_type || p.is_array) && k == lead)) p.base = parser_islands_isl_tok(a, k);
            }
            if (p.base.len && a->symbols) {
                const KSymbol *s = k_symtab_lookup(a->symbols, p.base);
                p.is_protocol = s && s->kind == K_SYM_PROTOCOL;
            }
            out[n++] = p;
        }
        start = j + 1;
        if (closing) break;
    }
    return n;
}



static Sig parser_islands_isl_find_verb(const KAst *a, keel_slice_char verb, size_t arity) {
    Sig sig = {0};
    uint64_t seen = 0;
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *fn = parser_islands_isl_node_at(a, i);
        if (fn->kind != K_AST_FUNCTION || !k_symtab_same_name(parser_islands_isl_tok(a, fn->name_first), verb)) continue;
        Param p[K_PARAMS_MAX];
        bool fn_variadic = false;
        size_t n = parser_islands_isl_params_of(a, fn, p, K_PARAMS_MAX, &fn_variadic);
        if (n == SIZE_MAX) continue;
        if (!fn->is_draft) seen |= (uint64_t)1 << n;
        if (!sig.found && (arity == SIZE_MAX || n == arity || (fn_variadic && arity >= n))) {
            memcpy(sig.p, p, n * sizeof *p);
            sig.n = n;
            sig.found = true;
            sig.variadic = fn_variadic;
            sig.fn = fn;
            for (size_t j = fn->first; j < fn->name_first; j++)
                if (parser_islands_isl_ident(a, j) && parser_islands_isl_is_modifier(a, parser_islands_isl_tok(a, j))) sig.producer = true;
        }
    }
    sig.overloaded = (seen & (seen - 1)) != 0;
    sig.rank_binder = -1;

    if (sig.found && sig.n == 2) {
        const Param *p = &sig.p[1];
        const KAstNode *m = parser_islands_isl_module_node(a);
        for (size_t k = p->first; k + 3 < p->end; k++) {
            if (!parser_islands_isl_punct(a, k, "[") || !parser_islands_isl_word(a, k + 1, "static") || !parser_islands_isl_punct(a, k + 3, "]")) continue;
            int at = 0;
            for (size_t j = m->dim_first; j < m->dim_end; j++) {
                if (!parser_islands_isl_ident(a, j) || parser_islands_isl_word(a, j, "dim")) continue;
                if (k_symtab_same_name(parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, k + 2))) { sig.rank_binder = at; break; }
                at++;
            }
        }
    }
    return sig;
}

static bool parser_islands_isl_put_verb_suffix(const Ctx *c, const KType *k, const Sig *sig, size_t arity, Text *t) {
    if (sig->rank_binder < 0) {
        if (sig->overloaded && arity > 1) parser_islands_isl_put_uint(t, arity - 1);
        return true;
    }


    if (k->kind != KT_MODIFIER || !*k->symbol || !k->module) return false;
    const KAst *home = parser_islands_isl_ast_of(c, k->module);
    if (!home) return false;
    const KAstNode *m = parser_islands_isl_module_node(home);
    int dims = 0;
    for (size_t j = m->dim_first; j < m->dim_end; j++)
        if (parser_islands_isl_ident(home, j) && !parser_islands_isl_word(home, j, "dim")) dims++;
    const char *s = k->symbol;
    size_t hi = strlen(s);
    for (int g = k->argc; g-- > 0; ) {
        const char *as_ = parser_islands_isl_kt_symbol(c, k->arg[g]);
        size_t al = strlen(as_);
        if (!al || hi < al + 1 || memcmp(s + hi - al, as_, al) != 0 || s[hi - al - 1] != '_') return false;
        hi -= al + 1;
    }

    size_t end[8], start[8];
    int n = 0;
    while (n < dims && n < 8) {
        size_t e = hi, b = hi;
        while (b > 0 && s[b - 1] >= '0' && s[b - 1] <= '9') b--;
        if (b == e || b == 0 || s[b - 1] != '_') return false;
        start[n] = b; end[n] = e; n++;
        hi = b - 1;
    }
    if (n != dims || sig->rank_binder >= dims) return false;
    int g = dims - 1 - sig->rank_binder;
    parser_islands_isl_put_str(t, "_");
    parser_islands_isl_put(t, s + start[g], end[g] - start[g]);
    return true;
}


static const KModule *parser_islands_module_alias(const KSymbolTable *symbols, keel_slice_char name, bool *indirect) {
    if (indirect) *indirect = false;
    if (!symbols) return NULL;
    const KModule *direct = names_module_qualifier(symbols, name, false);
    if (direct) return direct;








    const KModule *seen[K_IMPORT_CLOSURE_MAX];
    size_t ns = 0;
    for (size_t i = 0; i < symbols->len && ns < K_IMPORT_CLOSURE_MAX; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(symbols, i);
        if (s->kind != K_SYM_MODULE || !s->origin) continue;
        bool dup = false;
        for (size_t k = 0; k < ns; k++) if (seen[k] == s->origin) dup = true;
        if (!dup) seen[ns++] = s->origin;
    }
    for (size_t q = 0; q < ns; q++) {
        const KAst *ma = seen[q]->ast;
        if (!ma || !ma->symbols) continue;
        for (size_t i = 0; i < ma->symbols->len; i++) {
            const KSymbol *s = keel_buffer_KSymbol_ptr(ma->symbols, i);
            if (s->kind != K_SYM_MODULE || !s->origin) continue;
            if (k_symtab_same_name(s->name, name)) { if (indirect) *indirect = true; return s->origin; }
            if (ns < K_IMPORT_CLOSURE_MAX) {
                bool dup = false;
                for (size_t k = 0; k < ns; k++) if (seen[k] == s->origin) dup = true;
                if (!dup) seen[ns++] = s->origin;
            }
        }
    }
    return NULL;
}

static const KModule *parser_islands_isl_module_before_member(const KAst *a, size_t member) {
    if (!a->symbols || member < 2 || !parser_islands_isl_punct(a, member - 1, ".") ||
        !parser_islands_isl_ident(a, member - 2)) return NULL;
    size_t first = member - 2;
    while (first >= 2 && parser_islands_isl_punct(a, first - 1, ".") && parser_islands_isl_ident(a, first - 2))
        first -= 2;
    KToken start = parser_islands_isl_tok(a, first), end = parser_islands_isl_tok(a, member - 2);
    return parser_islands_module_alias(a->symbols,
                              (keel_slice_char){(size_t)(end.ptr + end.len - start.ptr), start.ptr},
                              NULL);
}








static const KModule *parser_islands_isl_module_alias_at_ex(const KSymbolTable *symbols, const KAst *a, size_t i, size_t *qlen,
                                       bool *indirect) {
    if (!parser_islands_isl_ident(a, i)) return NULL;
    size_t end = i + 1;
    while (parser_islands_isl_punct(a, end, ".") && parser_islands_isl_ident(a, end + 1)) end += 2;


    if (end == i + 1) return NULL;
    for (size_t e = end - 2; e > i; e -= 2) {
        KToken first = parser_islands_isl_tok(a, i), last = parser_islands_isl_tok(a, e - 1);
        keel_slice_char span = { (size_t)((last.ptr + last.len) - first.ptr), first.ptr };
        bool ind = false;
        const KModule *m = parser_islands_module_alias(symbols, span, &ind);
        if (m) {
            if (qlen) *qlen = e - i;
            if (indirect) *indirect = ind;
            return m;
        }
    }
    return NULL;
}

static const KModule *parser_islands_isl_module_alias_at(const KSymbolTable *symbols, const KAst *a, size_t i, size_t *qlen) {
    return parser_islands_isl_module_alias_at_ex(symbols, a, i, qlen, NULL);
}


static const KModule *parser_islands_isl_module_by_name(const KSymbolTable *symbols, const char *name) {
    for (size_t i = 0; i < symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin && s->origin->name.len == strlen(name) &&
            !memcmp(s->origin->name.ptr, name, s->origin->name.len))
            return s->origin;
    }
    return NULL;
}






static bool parser_islands_isl_protocol_decl(const Ctx *c, const KAst *home, keel_slice_char name, KProtocolDecl *out, int depth) {
    if (depth > 4) return false;
    const KAst *where = home;
    const KSymbol *s = home->symbols ? k_symtab_lookup(home->symbols, name) : NULL;
    if (s && s->origin && s->origin->ast) where = s->origin->ast;
    for (size_t i = 0; i < where->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(where, i);
        if (n->kind != K_AST_PROTOCOL || !k_symtab_same_name(parser_islands_isl_tok(where, n->name_first), name)) continue;
        size_t kw = n->first;
        while (kw < n->name_first && !parser_islands_isl_word(where, kw, "protocol")) kw++;
        KToken t = parser_islands_isl_tok(where, kw);
        KLexer lexer;
        TKPpKind pp;
        lexer_init(&lexer, (keel_slice_char){ (size_t)(where->source.ptr + where->source.len - t.ptr), (char *)t.ptr }, NULL);
        KToken first = lexer_next(&lexer, &pp), next;
        KSymbol scratch[2];
        KSymbolTable none;
        k_symtab_init(&none, scratch, 2);
        if (!parser_decls_decl_protocol(&lexer, first, &none, out, &next, &pp)) return false;
        for (size_t k = 0; k < out->component_count; k++) {
            KProtocolDecl part;
            if (!parser_islands_isl_protocol_decl(c, where, out->components[k], &part, depth + 1)) return false;
            for (size_t j = 0; j < part.verb_count && out->verb_count < K_PROTOCOL_MAX_ITEMS; j++)
                out->verbs[out->verb_count++] = part.verbs[j];
            for (size_t j = 0; j < part.assoc_count && out->assoc_count < K_PROTOCOL_MAX_ITEMS; j++)
                out->assoc[out->assoc_count++] = part.assoc[j];
        }
        return true;
    }
    return false;
}





static keel_slice_char parser_islands_return_name(const KAst *home, const KAstNode *fn) {
    size_t e = fn->name_first;
    while (e > fn->first && parser_islands_isl_punct(home, e - 1, "*")) e--;
    return e > fn->first && (parser_islands_isl_ident(home, e - 1) || token_is_c_word(parser_islands_isl_tok(home, e - 1))) ? parser_islands_isl_tok(home, e - 1)
                                                                                       : (keel_slice_char){0};
}

static bool parser_islands_isl_satisfies(Ctx *c, const KAst *own, keel_slice_char receiver, const KProtocolDecl *pd, Text *missing, KToken at) {
    bool ok = true;
    for (size_t i = 0; i < pd->verb_count; i++) {
        const KProtocolVerb *v = &pd->verbs[i];
        Sig sig = parser_islands_isl_find_verb(own, v->name, v->arity);

        if (sig.found && receiver.len && v->receiver < sig.n && !sig.p[v->receiver].is_array &&
            !k_symtab_same_name(sig.p[v->receiver].base, receiver))
            sig.found = false;
        if (!sig.found) {
            if (missing->n) parser_islands_isl_put_str(missing, ", ");
            parser_islands_isl_put(missing, v->name.ptr, v->name.len);
            ok = false;
            continue;
        }
        bool written = false, differ = false;
        for (size_t k = 0; k < sig.n && k < K_PROTOCOL_MAX_PARAMS; k++) {
            if (sig.p[k].role != K_ROLE_NONE) written = true;
            if (sig.p[k].role != v->roles[k] || sig.p[k].inv != v->roles_inv[k]) differ = true;
        }
        if (written && differ)
            parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_ROLE_MISMATCH, at, v->name, pd->name, (keel_slice_char){0});
    }


    for (size_t t = 0; ok && t < pd->assoc_count; t++) {
        bool again = false;
        for (size_t u = 0; u < t; u++) if (k_symtab_same_name(pd->assoc[u], pd->assoc[t])) again = true;
        if (again) continue;
        keel_slice_char bound = {0};
        for (size_t i = 0; i < pd->verb_count; i++) {
            const KProtocolVerb *v = &pd->verbs[i];
            if (!k_symtab_same_name(v->returns, pd->assoc[t])) continue;
            Sig sig = parser_islands_isl_find_verb(own, v->name, v->arity);
            if (!sig.found) continue;
            keel_slice_char r = parser_islands_return_name(own, sig.fn);
            if (!r.len) continue;
            if (!bound.len) bound = r;
            else if (!k_symtab_same_name(bound, r)) {
                parser_islands_isl_diag3(c, K_DIAG_ASSOCIATED_TYPE_CONFLICT, at, pd->assoc[t], bound, r);
                break;
            }
        }
    }
    return ok;
}



static keel_slice_char parser_islands_returned_associated(const KAst *home, const KAstNode *fn) {
    for (size_t j = fn->first; j + 2 < fn->name_first; j++)
        if (parser_islands_isl_ident(home, j) && parser_islands_isl_punct(home, j + 1, ".") && parser_islands_isl_ident(home, j + 2)) return parser_islands_isl_tok(home, j + 2);
    return (keel_slice_char){0};
}

static bool parser_islands_isl_returns_associated(const KAst *home, const KAstNode *fn) {
    return parser_islands_returned_associated(home, fn).len != 0;
}




static const KProtocolVerb *parser_islands_isl_verb_for_return(const KAst *home, const KAstNode *fn, const KProtocolDecl *pd) {
    keel_slice_char assoc = parser_islands_returned_associated(home, fn);
    for (size_t i = 0; assoc.len && i < pd->verb_count; i++)
        if (k_symtab_same_name(pd->verbs[i].returns, assoc)) return &pd->verbs[i];
    for (size_t i = 0; i < pd->verb_count; i++)
        if (pd->verbs[i].receiver == 0) return &pd->verbs[i];
    return NULL;
}



static keel_slice_char parser_islands_isl_range_text(const KAst *a, Range r) {
    if (r.first >= r.end) return (keel_slice_char){0};
    KToken f = parser_islands_isl_tok(a, r.first), l = parser_islands_isl_tok(a, r.end - 1);
    return (keel_slice_char){ (size_t)(l.ptr + l.len - f.ptr), f.ptr };
}

static void parser_islands_isl_diag3(Ctx *c, KDiagId id, keel_slice_char at, keel_slice_char x, keel_slice_char y,
                  keel_slice_char z) {
    if (c->quiet || (c->draft_checks_only && id != K_DIAG_USE_OF_DRAFT_FUNCTION)) return;
    diag_emit(c->diag, id, at, (KDiagArgs){{ x, y, z }});
}


static keel_slice_char parser_islands_isl_alias_of(const KSymbolTable *symbols, const KModule *m) {
    keel_slice_char best = m->name;
    for (size_t i = 0; i < symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin == m && s->name.len < best.len) best = s->name;
    }
    return best;
}


static KToken parser_islands_isl_enter_text(keel_slice_char text, KLexer *lexer, TKPpKind *pp) {
    lexer_init(lexer, text, NULL);
    return lexer_next(lexer, pp);
}





static Shape parser_islands_isl_container_shape(const KAst *a, Range r) {
    if (r.end == r.first + 1 && parser_islands_isl_ident(a, r.first)) return SHAPE_NAME;
    size_t depth = 0;
    for (size_t j = r.first; j < r.end; j++) {
        if (parser_islands_isl_punct(a, j, "(")) {
            if (depth == 0) {
                size_t k = parser_islands_isl_close_paren(a, j, r.end);
                if (k != SIZE_MAX && k + 1 < r.end &&
                    (parser_islands_isl_ident(a, k + 1) || token_is_number(parser_islands_isl_tok(a, k + 1)))) return SHAPE_C;
                bool verb = j >= r.first + 3 && parser_islands_isl_ident(a, j - 1) && parser_islands_isl_punct(a, j - 2, ".") && parser_islands_isl_ident(a, j - 3);
                if (j > r.first && parser_islands_isl_ident(a, j - 1) && !verb) return SHAPE_C;
            }
            depth++;
        } else if (parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{")) depth++;
        else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}")) { if (depth) depth--; }
        else if (depth == 0) {
            KToken t = parser_islands_isl_tok(a, j);
            if (token_is_number(t) || token_is_string(t) || token_is_char(t)) return SHAPE_C;
            bool prefix = j == r.first && (parser_islands_isl_punct(a, j, "*") || parser_islands_isl_punct(a, j, "&"));
            if (!(parser_islands_isl_ident(a, j) || parser_islands_isl_punct(a, j, ".") || parser_islands_isl_punct(a, j, "->") || prefix)) return SHAPE_C;
        }
    }
    return SHAPE_CONTAINER;
}

static const Local *parser_islands_isl_arg_local(const Ctx *c, Range r) {
    return r.end == r.first + 1 && parser_islands_isl_ident(c->ast, r.first) ? parser_islands_isl_find_local(c, parser_islands_isl_tok(c->ast, r.first)) : NULL;
}









static int parser_islands_seed_copy(Ctx *c, int t) {
    if (t < 0 || c->seed.node_count == sizeof c->seed.nodes / sizeof *c->seed.nodes) return -1;
    int at = (int)c->seed.node_count++;
    c->seed.nodes[at] = c->types[t];
    if (c->types[t].kind == KT_MODIFIER)
        for (int i = 0; i < c->types[t].argc; i++) c->seed.nodes[at].arg[i] = parser_islands_seed_copy(c, c->types[t].arg[i]);
    if (c->types[t].kind == KT_ARRAY) c->seed.nodes[at].elem = parser_islands_seed_copy(c, c->types[t].elem);
    return at;
}

static void parser_islands_isl_record_seed(Ctx *c, int t, const char *symbol, KClosureKind kind, const KModule *module_) {
    if (c->quiet || !*symbol) return;
    for (size_t k = 0; k < c->seed.count; k++) if (!strcmp(c->seed.items[k].symbol, symbol)) return;
    if (c->seed.count == K_SEED_MAX) return;
    int root = kind == K_CLOSURE_INSTANCE ? parser_islands_seed_copy(c, t) : -1;
    if (kind == K_CLOSURE_INSTANCE && root < 0) return;
    c->seed.items[c->seed.count].root = root;
    c->seed.items[c->seed.count].kind = kind;
    c->seed.items[c->seed.count].module = module_;
    c->seed.items[c->seed.count].concrete_module = NULL;
    c->seed.items[c->seed.count].concrete_at = c->seed.items[c->seed.count].concrete_len = 0;
    c->seed.items[c->seed.count].fn_name = (keel_slice_char){0};
    strncpy(c->seed.items[c->seed.count].symbol, symbol, K_SYMBOL_MAX - 1);
    c->seed.items[c->seed.count].symbol[K_SYMBOL_MAX - 1] = 0;
    c->seed.count++;
}






static void parser_islands_isl_record_protocol_seed_plain(Ctx *c, const char *symbol, const KModule *proto_module,
                                     const KModule *concrete_module, const char *concrete_symbol,
                                     size_t concrete_symbol_len, keel_slice_char fn_name) {
    if (c->quiet || !*symbol) return;
    for (size_t k = 0; k < c->seed.count; k++) if (!strcmp(c->seed.items[k].symbol, symbol)) return;
    if (c->seed.count == K_SEED_MAX) return;
    size_t at;
    if (!parser_islands_pool(c, concrete_symbol, concrete_symbol_len, &at)) return;
    c->seed.items[c->seed.count].root = -1;
    c->seed.items[c->seed.count].kind = K_CLOSURE_PROTOCOL_FUNCTION;
    c->seed.items[c->seed.count].module = proto_module;
    c->seed.items[c->seed.count].concrete_module = concrete_module;
    c->seed.items[c->seed.count].concrete_at = at;
    c->seed.items[c->seed.count].concrete_len = concrete_symbol_len;
    c->seed.items[c->seed.count].fn_name = fn_name;
    strncpy(c->seed.items[c->seed.count].symbol, symbol, K_SYMBOL_MAX - 1);
    c->seed.items[c->seed.count].symbol[K_SYMBOL_MAX - 1] = 0;
    c->seed.count++;
}


static bool parser_islands_pool(Ctx *c, const char *p, size_t n, size_t *at) {
    KAst *a = c->ast;
    if (n > a->closure_text.cap - a->closure_text.len) {
        if (!c->failed) {
            KToken t = parser_islands_isl_tok(a, a->module);
            diag_emit(c->diag, K_DIAG_CAPACITY, t, (KDiagArgs){{ diag_text("the closure of instances of this module needs more text than the cgen holds (65536 bytes): split the module") }});
            c->failed = true;
        }
        return false;
    }
    *at = a->closure_text.len;
    memcpy(a->closure_text.ptr + a->closure_text.len, p, n);
    a->closure_text.len += n;
    return true;
}



static size_t parser_islands_modifier_instances(Ctx *c, const KAst *home, const KAstNode *m, int inst, int *found, size_t cap) {
    size_t n = 0, open = m->name_end;
    while (open < m->end && !parser_islands_isl_punct(home, open, "{")) open++;
    for (size_t i = open + 1; i < m->end; i++) {
        if (!(parser_islands_isl_punct(home, i - 1, "{") || parser_islands_isl_punct(home, i - 1, ";"))) continue;
        size_t at = parser_islands_isl_word(home, i, "array") ? i + 1 : i, e = at, depth = 0;
        for (; e < m->end; e++) {
            if (parser_islands_isl_punct(home, e, "(")) depth++;
            else if (parser_islands_isl_punct(home, e, ")") && depth) depth--;
            else if (!depth && (parser_islands_isl_punct(home, e, ";") || parser_islands_isl_punct(home, e, ",") || parser_islands_isl_punct(home, e, "[") || parser_islands_isl_punct(home, e, "}"))) break;
        }
        if (e >= m->end || e < at + 2 || !parser_islands_isl_ident(home, e - 1)) continue;
        for (e--; e > at && parser_islands_isl_punct(home, e - 1, "*"); e--) {}
        if (e > at) n = parser_islands_isl_instances_in(c, parser_islands_isl_kt_from_home(c, home, parser_islands_isl_range_text(home, (Range){ at, e }), inst), found, n, cap, 0);
    }
    for (size_t i = open + 1; i < m->end; i++) {
        if (!parser_islands_opens_parameters(home, i, SIZE_MAX)) continue;
        size_t close = parser_islands_isl_close_paren(home, i, m->end), depth = 0, from = i + 1;
        if (close == SIZE_MAX) break;
        for (size_t j = i + 1; j <= close; j++) {
            if (parser_islands_isl_punct(home, j, "(") || parser_islands_isl_punct(home, j, "[")) { depth++; continue; }
            if (depth && (parser_islands_isl_punct(home, j, ")") || parser_islands_isl_punct(home, j, "]"))) { depth--; continue; }
            if (depth || (j < close && !parser_islands_isl_punct(home, j, ","))) continue;
            size_t at = parser_islands_parameter_type(home, from), e = j;
            from = j + 1;
            int t = -1;
            if (e > at + 1 && parser_islands_isl_ident(home, e - 1) && !parser_islands_isl_punct(home, e - 2, ".")) {
                size_t w = e - 1;
                while (w > at && parser_islands_isl_punct(home, w - 1, "*")) w--;
                if (w > at) t = parser_islands_isl_kt_from_home(c, home, parser_islands_isl_range_text(home, (Range){ at, w }), inst);
            }
            if (t < 0 || parser_islands_isl_kt(c, t)->kind == KT_NONE) {
                while (e > at && parser_islands_isl_punct(home, e - 1, "*")) e--;
                t = e > at ? parser_islands_isl_kt_from_home(c, home, parser_islands_isl_range_text(home, (Range){ at, e }), inst) : -1;
            }
            n = parser_islands_isl_instances_in(c, t, found, n, cap, 0);
        }
    }
    return n;
}




static bool parser_islands_named_ahead(const KAst *a, const KAstNode *n, int depth) {
    size_t k = n->first;
    if (n->kind != K_AST_TYPE || n->name_first >= n->name_end || depth == 0) return false;
    if (parser_islands_isl_word(a, k, "pub") || parser_islands_isl_word(a, k, "priv")) k++;
    if (!parser_islands_isl_word(a, k, "typedef")) return true;
    k++;
    if (!parser_islands_isl_punct(a, n->name_first + 1, ";") && !parser_islands_isl_punct(a, n->name_first + 1, ",")) return false;
    if (parser_islands_isl_word(a, k, "struct") || parser_islands_isl_word(a, k, "union"))
        return parser_islands_isl_punct(a, n->name_first - 1, "}") || parser_islands_isl_punct(a, n->name_first - 1, ",") || n->name_first == k + 2;
    if (!parser_islands_isl_punct(a, n->name_first + 1, ";")) return false;
    static const char *const PLAIN[] = { "const", "volatile", "signed", "unsigned", "short", "int", "long", "float", "double" };
    for (size_t j = k; j < n->name_first; j++) {
        KToken t = parser_islands_isl_tok(a, j);
        bool plain = parser_islands_isl_punct(a, j, "*") || names_primitive((keel_slice_char){ t.len, (char *)t.ptr });
        for (size_t q = 0; q < sizeof PLAIN / sizeof *PLAIN && !plain; q++) plain = parser_islands_isl_word(a, j, PLAIN[q]);
        if (plain) continue;
        for (size_t q = 0; n->name_first == k + 1 && q < a->nodes.len; q++) {
            const KAstNode *d = parser_islands_isl_node_at(a, q);
            if (d != n && d->kind == K_AST_TYPE && d->name_first < d->name_end && k_symtab_same_name(parser_islands_isl_tok(a, d->name_first), t))
                return parser_islands_named_ahead(a, d, depth - 1);
        }
        return false;
    }
    return true;
}


static const KAstNode *parser_islands_own_type(const KAst *a, const char *sym, size_t len) {
    static const char *const QUAL[] = { "const_", "volatile_", "atomic_" };
    for (size_t q = 0; q < sizeof QUAL / sizeof *QUAL; ) {
        size_t w = strlen(QUAL[q]);
        if (len > w && memcmp(sym, QUAL[q], w) == 0) { sym += w; len -= w; q = 0; }
        else q++;
    }
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if ((n->kind != K_AST_TYPE && n->kind != K_AST_TAGS) || n->name_first >= n->name_end) continue;
        const KSymbol *s = names_resolve(a->symbols, parser_islands_isl_tok(a, n->name_first));
        char buf[K_SYMBOL_MAX];
        size_t w = s ? names_mangle(s, (keel_slice_char){ sizeof buf, buf }) : 0;
        if (w == len && w <= sizeof buf && memcmp(buf, sym, w) == 0) return n;
    }
    return NULL;
}



static int parser_islands_argument_held(const KAst *home, keel_slice_char mod, size_t k) {
    const KAstNode *m = parser_islands_isl_module_node(home);
    KToken name = {0};
    size_t q = 0;
    for (size_t j = m->tags_first; j < m->tags_end && !name.len; j++)
        if (parser_islands_isl_ident(home, j) && !parser_islands_isl_word(home, j, "tags") && q++ == k) name = parser_islands_isl_tok(home, j);
    for (size_t j = m->type_first; j < m->type_end && !name.len; j++)
        if (parser_islands_isl_ident(home, j) && !parser_islands_isl_word(home, j, "type") && q++ == k) name = parser_islands_isl_tok(home, j);
    int held = 0;
    for (size_t i = 0; name.len && i < home->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(home, i);
        if (n->kind != K_AST_MODIFIER || n->name_first >= n->name_end || !k_symtab_same_name(parser_islands_isl_tok(home, n->name_first), mod)) continue;
        for (size_t j = n->name_first + 1; j < n->end; j++)
            if (parser_islands_isl_ident(home, j) && k_symtab_same_name(parser_islands_isl_tok(home, j), name)) {
                if (!parser_islands_isl_punct(home, j + 1, "*")) return 2;
                held = 1;
            }
    }
    return held;
}


static const KAstNode *parser_islands_needs_own_type(const KAst *a, size_t at, int depth) {
    const KClosure *e = keel_buffer_KClosure_ptr(&a->closure, at);
    if (e->kind != K_CLOSURE_INSTANCE || !e->module || !e->module->ast || depth == 0) return NULL;
    for (size_t k = 0; k < e->argc; k++) {
        int held = parser_islands_argument_held(e->module->ast, e->modifier, k);
        if (e->arg_instance[k] >= 0) {
            const KAstNode *n = held == 2 ? parser_islands_needs_own_type(a, (size_t)e->arg_instance[k], depth - 1) : NULL;
            if (n) return n;
            continue;
        }
        const KAstNode *n = held ? parser_islands_own_type(a, a->closure_text.ptr + e->arg_text[k], e->arg_len[k]) : NULL;
        if (n && (held == 2 || !parser_islands_named_ahead(a, n, 8))) return n;
    }
    return NULL;
}



static void parser_islands_check_own_type_instances(Ctx *c) {
    static const char ARROW[] = " \xE2\x86\x92 ";
    KAst *a = c->ast;
    for (size_t i = 0; i < a->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&a->islands, i);
        if (is->kind != K_ISLAND_TYPE) continue;
        const KAstNode *holder = NULL;
        for (size_t k = 0; k < a->nodes.len && !holder; k++) {
            const KAstNode *n = parser_islands_isl_node_at(a, k);
            if (n->kind == K_AST_TYPE && !n->is_draft && is->anchor >= n->first && is->anchor < n->end) holder = n;
        }
        if (!holder) continue;
        const char *text = a->island_text.ptr + is->text;
        size_t left = 0;
        while (left + 5 <= is->text_len && memcmp(text + left, ARROW, 5) != 0) left++;
        if (left + 5 > is->text_len) continue;
        const char *sym = text + left + 5;
        size_t len = is->text_len - left - 5, end = is->anchor, blanks = 0;
        for (size_t k = 0; k < left; k++) blanks += text[k] == ' ';
        for (size_t seen = 0; seen < left - blanks && end < a->tokens.len; end++) seen += parser_islands_isl_tok(a, end).len;
        if (parser_islands_isl_punct(a, end, "*")) continue;
        size_t parens = 0;
        for (size_t k = holder->first; k < is->anchor; k++) parens += parser_islands_isl_punct(a, k, "(") ? 1 : parser_islands_isl_punct(a, k, ")") ? (size_t)-1 : 0;
        if (parens) continue;
        for (size_t k = 0; k < a->closure.len; k++) {
            const KClosure *e = keel_buffer_KClosure_ptr(&a->closure, k);
            if (e->symbol_len != len || memcmp(e->symbol, sym, len) != 0) continue;
            const KAstNode *n = parser_islands_needs_own_type(a, k, 8);
            if (n && n->first != holder->first)
                parser_islands_isl_diag3(c, K_DIAG_INSTANCE_OF_OWN_TYPE, parser_islands_isl_tok(a, is->anchor), parser_islands_isl_range_text(a, (Range){ is->anchor, end }),
                          parser_islands_isl_tok(a, n->name_first), parser_islands_isl_tok(a, n->name_first));
            break;
        }
    }
}



static const char *parser_islands_bare_tag(const Ctx *c, const KType *k) {
    static const char *const words[] = { "struct", "union", "enum" };
    const char *tag = NULL;
    if (k->kind != KT_NAMED || !k->name.len) return NULL;
    const KAst *home = parser_islands_isl_ast_of(c, k->module);
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(home, i);
        if (n->kind != K_AST_TYPE || n->name_first >= n->name_end || !k_symtab_same_name(parser_islands_isl_tok(home, n->name_first), k->name)) continue;
        size_t at = n->first;
        while (parser_islands_isl_word(home, at, "pub") || parser_islands_isl_word(home, at, "priv")) at++;
        if (parser_islands_isl_word(home, at, "typedef")) return NULL;
        for (size_t w = 0; w < sizeof words / sizeof *words; w++) if (parser_islands_isl_word(home, at, words[w])) tag = words[w];
    }
    return tag;
}






static void parser_islands_close_instances(Ctx *c) {
    KAst *a = c->ast;
    c->type_count = 0;
    c->nest = 1;
    int inst[K_CLOSURE_MAX];
    int from[K_CLOSURE_MAX];
    KClosureOrigin origin[K_CLOSURE_MAX];
    keel_slice_char verb[K_CLOSURE_MAX];
    size_t arity[K_CLOSURE_MAX];
    size_t count = 0;
    for (size_t i = 0; i < a->instances.len && count < K_CLOSURE_MAX; i++) {
        const KInstanceUse *u = keel_buffer_KInstanceUse_ptr(&a->instances, i);
        int t = parser_islands_isl_kt_from_text(c, a->symbols, parser_islands_isl_range_text(a, (Range){ u->first, u->end }));
        if (t < 0 || parser_islands_isl_kt(c, t)->kind != KT_MODIFIER || !*parser_islands_isl_kt(c, t)->symbol) continue;
        inst[count] = t;
        origin[count] = K_CLOSURE_WRITTEN;
        from[count++] = -1;
    }
    for (size_t k = 0; k < c->seed.count && count < K_CLOSURE_MAX; k++) {
        if (c->seed.items[k].kind != K_CLOSURE_INSTANCE) continue;
        bool known = false;
        for (size_t e = 0; e < count; e++) if (!strcmp(parser_islands_isl_kt(c, inst[e])->symbol, c->seed.items[k].symbol)) known = true;
        if (known) continue;
        int t = parser_islands_isl_kt_deep(c, c->seed.nodes, c->seed.items[k].root);
        if (t < 0) break;
        parser_islands_isl_kt_set_symbol(parser_islands_isl_kt(c, t), c->seed.items[k].symbol, strlen(c->seed.items[k].symbol));
        inst[count] = t;
        origin[count] = K_CLOSURE_CALL;
        from[count++] = -1;
    }
    for (size_t q = 0; q < count && !c->failed; q++) {
        const KType *k = parser_islands_isl_kt(c, inst[q]);
        const KAst *home = k->module ? parser_islands_isl_ast_of(c, k->module) : NULL;
        if (!home || home == a) continue;
        for (size_t i = 0; i < home->nodes.len; i++) {
            const KAstNode *fn = parser_islands_isl_node_at(home, i);
            bool fields = fn->kind == K_AST_MODIFIER && fn->name_first < fn->name_end && k_symtab_same_name(parser_islands_isl_tok(home, fn->name_first), k->name);
            if (fn->kind != K_AST_FUNCTION && !fields) continue;
            Param p[K_PARAMS_MAX];
            size_t np = fields ? 0 : parser_islands_isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
            if (np == SIZE_MAX || (np && p[0].is_protocol)) continue;
            const char *cause = NULL;
            if (!fields && !parser_islands_isl_verb_available(c, home, fn, inst[q], &cause)) continue;
            int pinned = c->type_count;
            int found[16];
            size_t nf = fields ? parser_islands_modifier_instances(c, home, fn, inst[q], found, 16)
                               : parser_islands_isl_instances_in(c, parser_islands_isl_ret_type(c, home, fn, inst[q]), found, 0, 16, 0);
            for (size_t m = 0; m < np; m++) {
                if (p[m].is_type || p[m].is_array) continue;
                Range r = parser_islands_isl_param_type(home, &p[m]);
                if (r.end > r.first) nf = parser_islands_isl_instances_in(c, parser_islands_isl_kt_from_home(c, home, parser_islands_isl_range_text(home, r), inst[q]), found, nf, 16, 0);
            }
            KType scratch[64];
            int roots[16];
            size_t ns = 0, nr = 0;
            for (size_t f = 0; f < nf; f++) {
                bool known = false;
                for (size_t e = 0; e < count; e++) if (!strcmp(parser_islands_isl_kt(c, inst[e])->symbol, parser_islands_isl_kt(c, found[f])->symbol)) known = true;
                for (size_t e = 0; e < nr; e++) if (!strcmp(scratch[roots[e]].symbol, parser_islands_isl_kt(c, found[f])->symbol)) known = true;
                if (known || count + nr >= K_CLOSURE_MAX) continue;

                int stack[64], map[64];
                size_t sn = 0, base = ns;
                stack[sn++] = found[f];
                size_t visited = 0;
                int order[64];
                while (sn && ns < 64) {
                    int x = stack[--sn];
                    order[visited] = x;
                    map[visited++] = (int)ns;
                    scratch[ns++] = c->types[x];
                    if (c->types[x].kind == KT_MODIFIER)
                        for (int g = c->types[x].argc; g-- > 0; ) if (c->types[x].arg[g] >= 0 && sn < 64) stack[sn++] = c->types[x].arg[g];
                }
                for (size_t v = base; v < ns; v++)
                    if (scratch[v].kind == KT_MODIFIER)
                        for (int g = 0; g < scratch[v].argc; g++)
                            for (size_t o = 0; o < visited; o++)
                                if (order[o] == scratch[v].arg[g]) { scratch[v].arg[g] = map[o]; break; }
                roots[nr++] = (int)base;
            }
            c->type_count = pinned;
            for (size_t e = 0; e < nr; e++) {
                int t = parser_islands_isl_kt_deep(c, scratch, roots[e]);
                if (t < 0) break;
                origin[count] = K_CLOSURE_VERB;
                from[count] = (int)q;
                verb[count] = parser_islands_isl_tok(home, fn->name_first);
                arity[count] = fields ? SIZE_MAX : np;
                inst[count++] = t;
            }
        }
    }

    size_t order[K_CLOSURE_MAX], n = 0, written = 0;
    for (size_t q = 0; q < count; q++) if (origin[q] == K_CLOSURE_WRITTEN) order[n++] = q;
    written = n;
    for (size_t q = 0; q < count; q++) if (origin[q] != K_CLOSURE_WRITTEN) order[n++] = q;
    for (size_t x = written + 1; x < n; x++)
        for (size_t y = x; y > written && strcmp(parser_islands_isl_kt(c, inst[order[y - 1]])->symbol, parser_islands_isl_kt(c, inst[order[y]])->symbol) > 0; y--) {
            size_t tmp = order[y]; order[y] = order[y - 1]; order[y - 1] = tmp;
        }
    int slot[K_CLOSURE_MAX];
    for (size_t x = 0; x < n; x++) slot[order[x]] = (int)x;
    a->closure.len = 0;
    a->unavailable.len = 0;
    for (size_t x = 0; x < n && !c->failed; x++) {
        size_t q = order[x];
        const KType *k = parser_islands_isl_kt(c, inst[q]);
        if (a->closure.len == a->closure.cap) {
            KToken t = parser_islands_isl_tok(a, a->module);
            diag_emit(c->diag, K_DIAG_CAPACITY, t, (KDiagArgs){{ diag_text("the closure of this module has more than 128 instances (CGEN_CLOSURE_MAX): split the module") }});
            c->failed = true;
            break;
        }
        KClosure e = { .kind = K_CLOSURE_INSTANCE, .module = k->module, .modifier = k->name, .origin = origin[q],
                       .from = from[q] >= 0 ? slot[from[q]] : -1, .verb = origin[q] == K_CLOSURE_VERB ? verb[q] : (keel_slice_char){0},
                       .arity = origin[q] == K_CLOSURE_VERB ? arity[q] : 0 };
        e.symbol_len = strlen(k->symbol);
        memcpy(e.symbol, k->symbol, e.symbol_len);
        for (int g = 0; g < k->argc && g < K_CLOSURE_ARGS; g++) {
            const char *sym = parser_islands_isl_kt_symbol(c, k->arg[g]);
            e.arg_instance[e.argc] = -1;
            for (size_t o = 0; o < count; o++) if (!strcmp(parser_islands_isl_kt(c, inst[o])->symbol, sym) && *sym) e.arg_instance[e.argc] = slot[o];
            if (!parser_islands_pool(c, sym, strlen(sym), &e.arg_text[e.argc])) break;

            const KType *ka = parser_islands_isl_kt(c, k->arg[g]);
            keel_slice_char sp = ka->kind == KT_PRIM && ka->spell.len ? isl_kt_spell(ka) : (keel_slice_char){ strlen(sym), (char *)sym };


            char qspell[K_SYMBOL_MAX];
            const char *tag = ka->tag ? ka->tag : parser_islands_bare_tag(c, ka);
            if (ka->kind != KT_PRIM || !ka->spell.len) {
                size_t qn = 0, skip = 0;
                for (;;) {
                    const char *w = sym + skip;
                    if (!strncmp(w, "const_", 6)) { if (qn + 6 >= sizeof qspell) break; memcpy(qspell + qn, "const ", 6); qn += 6; skip += 6; }
                    else if (!strncmp(w, "volatile_", 9)) { if (qn + 9 >= sizeof qspell) break; memcpy(qspell + qn, "volatile ", 9); qn += 9; skip += 9; }
                    else if (!strncmp(w, "atomic_", 7)) { if (qn + 8 >= sizeof qspell) break; memcpy(qspell + qn, "_Atomic ", 8); qn += 8; skip += 7; }
                    else break;
                }
                size_t rest = strlen(sym + skip);
                size_t kw = tag ? strlen(tag) + 1 : 0;
                if ((skip || kw) && sym[skip] && qn + kw + rest < sizeof qspell) {
                    if (kw) { memcpy(qspell + qn, tag, kw - 1); qspell[qn + kw - 1] = ' '; }
                    memcpy(qspell + qn + kw, sym + skip, rest);
                    sp = (keel_slice_char){ qn + kw + rest, qspell };
                }
            }
            if (!parser_islands_pool(c, sp.ptr, sp.len, &e.arg_spell[e.argc])) break;
            e.arg_spell_len[e.argc] = sp.len;
            e.arg_len[e.argc++] = strlen(sym);
        }

        e.unavailable_first = a->unavailable.len;
        const KAst *home = k->module ? parser_islands_isl_ast_of(c, k->module) : NULL;
        for (size_t i = 0; home && home != a && i < home->nodes.len; i++) {
            const KAstNode *fn = parser_islands_isl_node_at(home, i);
            if (fn->kind != K_AST_FUNCTION) continue;
            Param p[K_PARAMS_MAX];
            size_t np = parser_islands_isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
            if (np == SIZE_MAX || (np && p[0].is_protocol)) continue;
            const char *cause = NULL;
            if (parser_islands_isl_verb_available(c, home, fn, inst[q], &cause)) continue;
            if (a->unavailable.len == a->unavailable.cap) break;
            KUnavailable u = { .verb = parser_islands_isl_tok(home, fn->name_first), .arity = np };
            if (!parser_islands_pool(c, cause ? cause : "", cause ? strlen(cause) : 0, &u.cause_text)) break;
            u.cause_len = cause ? strlen(cause) : 0;
            keel_buffer_storage_KUnavailable_push1(&a->unavailable, u);
        }
        e.unavailable_count = a->unavailable.len - e.unavailable_first;
        keel_buffer_storage_KClosure_push1(&a->closure, e);
    }


    size_t fns[K_SEED_MAX], nfn = 0;
    for (size_t k = 0; k < c->seed.count; k++) if (c->seed.items[k].kind == K_CLOSURE_PROTOCOL_FUNCTION) fns[nfn++] = k;
    for (size_t x = 1; x < nfn; x++)
        for (size_t y = x; y > 0 && strcmp(c->seed.items[fns[y - 1]].symbol, c->seed.items[fns[y]].symbol) > 0; y--) {
            size_t tmp = fns[y]; fns[y] = fns[y - 1]; fns[y - 1] = tmp;
        }
    for (size_t f = 0; f < nfn && !c->failed; f++) {
        size_t k = fns[f];
        if (a->closure.len == a->closure.cap) continue;
        KClosure e = { .kind = K_CLOSURE_PROTOCOL_FUNCTION, .module = c->seed.items[k].module, .origin = K_CLOSURE_CALL, .from = -1,
                       .proto_concrete_module = c->seed.items[k].concrete_module, .modifier = c->seed.items[k].fn_name };
        if (c->seed.items[k].concrete_module) { e.argc = 1; e.arg_text[0] = c->seed.items[k].concrete_at; e.arg_len[0] = c->seed.items[k].concrete_len; }
        e.symbol_len = strlen(c->seed.items[k].symbol);
        memcpy(e.symbol, c->seed.items[k].symbol, e.symbol_len);
        keel_buffer_storage_KClosure_push1(&a->closure, e);
    }
    c->nest = 0;
}






static void parser_islands_check_extern_c(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t kw = n->first;
    while (kw < n->end && !parser_islands_isl_word(a, kw, "extern_c")) kw++;
    if (!n->is_public)
        for (size_t j = kw; j < n->end && j < n->body_first; j++)
            if (parser_islands_isl_word(a, j, "type_h")) { parser_islands_isl_diag3(c, K_DIAG_TYPE_LAYER_ON_PRIV_EXTERN_C, parser_islands_isl_tok(a, kw), none, none, none); break; }
    if (n->body_first == SIZE_MAX) return;
    size_t depth = 0, top = parser_islands_isl_punct(a, n->body_first, "{") ? 1 : 0;
    for (size_t j = n->body_first; j < n->body_end; j++) {
        if (parser_islands_isl_punct(a, j, "{") || parser_islands_isl_punct(a, j, "(")) depth++;
        else if (parser_islands_isl_punct(a, j, "}") || parser_islands_isl_punct(a, j, ")")) depth--;
        else if (depth == top && parser_islands_isl_word(a, j, "main") && parser_islands_isl_punct(a, j + 1, "(")) {
            size_t cp = parser_islands_isl_close_paren(a, j + 1, n->body_end);
            if (cp != SIZE_MAX && parser_islands_isl_punct(a, cp + 1, "{")) parser_islands_isl_diag3(c, K_DIAG_MAIN_IN_EXTERN_C, parser_islands_isl_tok(a, j), none, none, none);
        }
    }
}



static void parser_islands_check_main(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    KToken name = parser_islands_isl_tok(a, fn->name_first);
    if (!token_spelled(name, "main")) return;
    if (!fn->is_public) parser_islands_isl_diag3(c, K_DIAG_PRIVATE_MAIN, name, none, none, none);
    size_t s = fn->first;
    while (s < fn->name_first && (parser_islands_isl_word(a, s, "pub") || parser_islands_isl_word(a, s, "priv"))) s++;
    bool ok = s + 1 == fn->name_first && parser_islands_isl_word(a, s, "int") && parser_islands_isl_punct(a, fn->name_first + 1, "(");
    size_t open = fn->name_first + 1, close = ok ? parser_islands_isl_close_paren(a, open, fn->end) : SIZE_MAX;
    if (close == SIZE_MAX) ok = false;
    else if (close == open + 1 || (close == open + 2 && parser_islands_isl_word(a, open + 1, "void"))) {  }
    else {

        size_t j = open + 1;
        ok = parser_islands_isl_word(a, j, "int") && parser_islands_isl_ident(a, j + 1) && parser_islands_isl_punct(a, j + 2, ",") && parser_islands_isl_word(a, j + 3, "char") && parser_islands_isl_punct(a, j + 4, "*");
        if (ok && parser_islands_isl_punct(a, j + 5, "*")) ok = parser_islands_isl_ident(a, j + 6) && j + 7 == close;
        else if (ok) ok = parser_islands_isl_ident(a, j + 5) && parser_islands_isl_punct(a, j + 6, "[") && parser_islands_isl_punct(a, j + 7, "]") && j + 8 == close;
    }
    if (!ok) parser_islands_isl_diag3(c, K_DIAG_INVALID_MAIN_SIGNATURE, name, none, none, none);
}





static void parser_islands_check_signature(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    for (size_t j = fn->first; j < fn->name_first; j++) {
        if (parser_islands_isl_word(a, j, "keel_code")) parser_islands_isl_diag3(c, K_DIAG_NOT_IN_V0, parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, j), none, none);
        KRole r = parser_decls_token_role(parser_islands_isl_tok(a, j));
        if (r != K_ROLE_NONE && r != K_ROLE_CHILD) parser_islands_isl_diag3(c, K_DIAG_ROLE_POSITION, parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, j), none, none);
    }
    Param p[K_PARAMS_MAX];
    size_t n = parser_islands_isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    for (size_t k = 0; n != SIZE_MAX && k < n; k++) {
        size_t lead = p[k].lead;
        if (p[k].bad_roles)
            parser_islands_isl_diag3(c, K_DIAG_ROLE_POSITION, parser_islands_isl_tok(a, p[k].first + 1), parser_islands_isl_tok(a, p[k].first + 1), none, none);
        if (parser_islands_isl_word(a, lead, "keel_code") || (parser_islands_isl_word(a, lead, "dim") && lead + 2 == p[k].end && parser_islands_isl_ident(a, lead + 1)))
            parser_islands_isl_diag3(c, K_DIAG_NOT_IN_V0, parser_islands_isl_tok(a, lead), parser_islands_isl_tok(a, lead), none, none);
        if (p[k].role != K_ROLE_NONE && p[k].is_type)
            parser_islands_isl_diag3(c, K_DIAG_ROLE_POSITION, parser_islands_isl_tok(a, p[k].first), parser_islands_isl_tok(a, p[k].first), none, none);
    }
}




static void parser_islands_constexpr_names(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    for (size_t i = n->name_first + 2; i + 1 < n->end; i++) {
        if (!parser_islands_isl_ident(a, i) || parser_islands_isl_punct(a, i - 1, ".") || parser_islands_isl_punct(a, i - 1, "->")) continue;
        if (parser_islands_isl_punct(a, i + 1, "(")) continue;
        parser_islands_isl_name_island(c, i);
    }
}



static void parser_islands_mark_drafts(KAst *a, KDiagnosticSink *diag) {
    a->imports_or_declares_drafts = false;
    for (size_t i = 0; i < a->symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(a->symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin && s->origin->ast &&
            s->origin->ast->imports_or_declares_drafts) {
            a->imports_or_declares_drafts = true;
            break;
        }
    }
    for (size_t i = 0; i < a->nodes.len; i++) {
        KAstNode *n = keel_buffer_KAstNode_ptr(&a->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->body_first != SIZE_MAX) continue;
        size_t first = n->first;
        while (parser_islands_isl_word(a, first, "pub") || parser_islands_isl_word(a, first, "priv") || parser_islands_isl_word(a, first, "inline"))
            first++;


        if (parser_islands_isl_word(a, first, "defer")) continue;
        KToken name = parser_islands_isl_tok(a, n->name_first);
        Param params[K_PARAMS_MAX];
        size_t arity = parser_islands_isl_params_of(a, n, params, K_PARAMS_MAX, NULL);
        n->is_draft = true;
        for (size_t j = 0; arity != SIZE_MAX && j < a->nodes.len; j++) {
            const KAstNode *other = parser_islands_isl_node_at(a, j);
            if (other->kind != K_AST_FUNCTION || other->body_first == SIZE_MAX ||
                !k_symtab_same_name(name, parser_islands_isl_tok(a, other->name_first))) continue;
            if (parser_islands_isl_params_of(a, other, params, K_PARAMS_MAX, NULL) == arity) {
                n->is_draft = false;
                break;
            }
        }
        if (n->is_draft) {
            a->imports_or_declares_drafts = true;
            diag_emit(diag, K_DIAG_FUNCTION_BODY_PENDING, name, (KDiagArgs){{ name }});
        }
    }
}







bool parser_islands_collect(KAst *a, KDiagnosticSink *diag, bool for_generation) {
    a->islands.len = 0;
    a->island_text.len = 0;
    a->traversals.len = 0;
    a->closure_text.len = 0;
    a->closure.len = 0;
    a->unavailable.len = 0;
    if (!a->symbols) return true;
    static Surface surface[K_SURFACE_MAX];
    parser_islands_mark_drafts(a, diag);
    Ctx ctx = { .ast = a, .diag = diag, .surface = surface,
                .check_draft_uses = for_generation && a->imports_or_declares_drafts };
    parser_islands_isl_check_modifiers(&ctx);
    parser_islands_isl_check_declarations(&ctx);
    parser_islands_isl_check_protocols(&ctx);
    if (parser_islands_isl_generic(a)) {
        parser_islands_isl_check_generic(&ctx);
        if (ctx.check_draft_uses) {


            ctx.draft_checks_only = true;
            for (size_t i = 0; i < a->nodes.len; i++) {
                const KAstNode *fn = parser_islands_isl_node_at(a, i);
                if (fn->kind == K_AST_FUNCTION && fn->body_first != SIZE_MAX && !parser_islands_isl_names_instance(a, fn))
                    parser_islands_isl_walk(&ctx, fn);
            }
        }
        return true;
    }
    parser_islands_isl_check_collisions(&ctx);
    parser_islands_isl_check_alias_types(&ctx);
    parser_islands_isl_check_layout(&ctx);
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind == K_AST_INSTANCE) parser_islands_isl_instance_decl(&ctx, n);
        if (n->kind == K_AST_EXTERN_C) parser_islands_check_extern_c(&ctx, n);
        if (n->kind == K_AST_FUNCTION && n->name_first != n->name_end) parser_islands_check_main(&ctx, n);
        if (n->kind == K_AST_FUNCTION) parser_islands_isl_check_jumps(&ctx, n);
        {
            size_t f = n->first;
            while (f < n->end && (parser_islands_isl_word(a, f, "pub") || parser_islands_isl_word(a, f, "priv") || parser_islands_isl_word(a, f, "inline"))) f++;
            if (n->kind != K_AST_MODULE && parser_islands_isl_word(a, f, "defer"))
                parser_islands_isl_diag3(&ctx, K_DIAG_DEFER_AT_FILE_SCOPE, parser_islands_isl_tok(a, f), (keel_slice_char){0}, (keel_slice_char){0},
                      (keel_slice_char){0});
        }
        if (n->kind == K_AST_CONSTEXPR) {
            size_t kw = n->first;
            while (kw < n->end && !parser_islands_isl_word(a, kw, "constexpr")) kw++;
            parser_islands_isl_check_constexpr(&ctx, kw, n->end);
        }
    }


    ctx.quiet = true;
    size_t seen = 0;
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_VARIABLE || n->first < seen) continue;
        seen = n->end;
        parser_islands_isl_walk(&ctx, n);
        for (size_t k = ctx.global_count; k < ctx.local_count && ctx.global_count < K_LOCALS_MAX; k++)
            if (ctx.locals[k].depth == 0) {
                ctx.globals[ctx.global_count] = ctx.locals[k];
                ctx.globals[ctx.global_count++].global = true;
            }
    }
    ctx.quiet = false;
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        bool shared = i > 0 && parser_islands_isl_node_at(a, i - 1)->first == n->first;
        if ((n->kind == K_AST_TYPE || n->kind == K_AST_MODIFIER) && !shared) parser_islands_unknown_arguments_of_type(&ctx, n);
    }
    for (size_t i = 0; i < a->nodes.len; i++)
        if (parser_islands_isl_node_at(a, i)->kind == K_AST_FUNCTION) { parser_islands_check_signature(&ctx, parser_islands_isl_node_at(a, i)); parser_islands_isl_check_protocol_roles(&ctx, parser_islands_isl_node_at(a, i)); }
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++)
        if (parser_islands_isl_node_at(a, i)->kind == K_AST_TYPE) {
            ctx.local_count = ctx.global_count;
            memcpy(ctx.locals, ctx.globals, ctx.global_count * sizeof *ctx.globals);
            parser_islands_isl_extent_island(&ctx, parser_islands_isl_node_at(a, i));
            parser_islands_isl_struct_fields(&ctx, parser_islands_isl_node_at(a, i));
            parser_islands_isl_typedef_specifier(&ctx, parser_islands_isl_node_at(a, i));
        }
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_CONSTEXPR) continue;
        ctx.local_count = ctx.global_count;
        memcpy(ctx.locals, ctx.globals, ctx.global_count * sizeof *ctx.globals);
        parser_islands_constexpr_names(&ctx, n);
    }
    size_t covered = 0;
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if ((n->kind != K_AST_FUNCTION && n->kind != K_AST_VARIABLE) ||
            (for_generation && n->is_draft)) continue;
        if (n->first < covered) continue;
        covered = n->end;
        parser_islands_isl_walk(&ctx, n);
    }
    if (!ctx.failed) parser_islands_close_instances(&ctx);
    if (!ctx.failed) parser_islands_check_own_type_instances(&ctx);
    return !ctx.failed;
}



static bool parser_islands_isl_names_instance(const KAst *a, const KAstNode *fn) {
    for (size_t i = fn->first; i < fn->end; i++) {
        if (!parser_islands_isl_ident(a, i)) continue;
        KToken t = parser_islands_isl_tok(a, i);
        if (parser_islands_isl_is_modifier(a, t)) return true;
        const KAstNode *m = parser_islands_isl_module_node(a);
        size_t first[3] = { m->dim_first, m->tags_first, m->type_first }, end[3] = { m->dim_end, m->tags_end, m->type_end };
        for (int r = 0; r < 3; r++)
            for (size_t j = first[r]; j < end[r]; j++)
                if (parser_islands_isl_ident(a, j) && k_symtab_same_name(parser_islands_isl_tok(a, j), t)) return true;
    }
    return false;
}










bool parser_islands_collect_instance(KAst *a, const KIslandInstance *inst, KDiagnosticSink *diag,
                                bool for_generation) {




    bool keep = a->symbols && inst->proto_fn.len && !parser_islands_isl_generic(a);
    if (!keep) {
        a->islands.len = 0;
        a->island_text.len = 0;
        a->traversals.len = 0;
    }
    if (!a->symbols || (!parser_islands_isl_generic(a) && !keep) || inst->argc > K_SPEC_MAX_ARGS) return false;
    static Surface surface[K_SURFACE_MAX];
    static Ctx ctx;
    bool has_drafts = a->imports_or_declares_drafts ||
        (inst->self && inst->self->ast && inst->self->ast->imports_or_declares_drafts);
    ctx = (Ctx){ .ast = a, .diag = diag, .surface = surface, .inst_mode = true,
                 .keep_islands = keep, .check_draft_uses = for_generation && has_drafts };

    KType *k = &ctx.inst_types[0];
    *k = (KType){ .kind = KT_MODIFIER, .module = inst->self, .name = inst->modifier, .elem = -1 };
    parser_islands_isl_kt_set_symbol(k, inst->symbol.ptr, inst->symbol.len);
    for (size_t i = 0; i < inst->argc; i++) {
        KType *x = &ctx.inst_types[i + 1];
        *x = (KType){ .kind = names_primitive(inst->arg[i]) ? KT_PRIM : KT_NAMED, .name = inst->arg[i], .elem = -1 };
        parser_islands_isl_kt_set_symbol(x, inst->arg[i].ptr, inst->arg[i].len);
        k->arg[k->argc++] = (int)i + 1;
    }
    ctx.inst_n = (int)inst->argc + 1;
    if (inst->proto_fn.len) {

        const KAst *own = inst->self ? inst->self->ast : NULL;
        if (!own) return false;
        ctx.proto_mode = true;
        ctx.proto_own = own;
        ctx.proto_array = parser_islands_isl_module_named(own, "keel.array");
        for (size_t i = 0; i < own->nodes.len; i++) {
            const KAstNode *m = parser_islands_isl_node_at(own, i);
            if (m->kind != K_AST_MODIFIER) continue;
            for (size_t j = m->name_first; j < m->end; j++) if (parser_islands_isl_word(own, j, "byref")) ctx.proto_byref = true;
        }
    }
    memcpy(ctx.types, ctx.inst_types, (size_t)ctx.inst_n * sizeof *ctx.types);
    ctx.type_count = ctx.inst_n;


    for (size_t i = 0; i < a->nodes.len && !ctx.failed && !inst->proto_fn.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_MODIFIER && !(n->kind == K_AST_TYPE && parser_islands_isl_names_instance(a, n))) continue;
        parser_islands_isl_struct_fields(&ctx, n);
        if (n->kind == K_AST_TYPE) parser_islands_isl_typedef_specifier(&ctx, n);
    }
    size_t covered = 0;
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_FUNCTION || n->first < covered || (for_generation && n->is_draft)) continue;
        if (inst->proto_fn.len) {
            Param p[K_PARAMS_MAX];
            size_t np = parser_islands_isl_params_of(a, n, p, K_PARAMS_MAX, NULL);
            if (np == SIZE_MAX || !np || !p[0].is_protocol || !k_symtab_same_name(parser_islands_isl_tok(a, n->name_first), inst->proto_fn)) continue;
        } else if (!parser_islands_isl_names_instance(a, n)) continue;
        covered = n->end;
        parser_islands_isl_walk(&ctx, n);
    }

    if (!keep) {
        a->closure.len = 0;
        a->closure_text.len = 0;
    }
    ctx.inst_mode = false;
    if (!ctx.failed) parser_islands_close_instances(&ctx);
    return !ctx.failed;
}



static KType *parser_islands_isl_kt(Ctx *c, int t) { return &c->types[t]; }


static const char *parser_islands_isl_kt_symbol(const Ctx *c, int t) { return t >= 0 ? c->types[t].symbol : ""; }

static int parser_islands_isl_kt_new(Ctx *c) {
    if (c->type_count == K_TYPES_MAX) return -1;
    c->types[c->type_count] = (KType){ .elem = -1 };
    return c->type_count++;
}

static int parser_islands_kt_copy(Ctx *c, int t) {
    if (t < 0) return -1;
    int n = parser_islands_isl_kt_new(c);
    if (n >= 0) c->types[n] = c->types[t];
    return n;
}

static void parser_islands_isl_kt_set_symbol(KType *k, const char *s, size_t n) {
    if (n < K_SYMBOL_MAX) { memcpy(k->symbol, s, n); k->symbol[n] = 0; }
}



static void parser_islands_kt_own_spell(KType *type_) {
    if (!type_->spell.len || type_->spell.len > sizeof type_->qspell) return;
    memcpy(type_->qspell, type_->spell.ptr, type_->spell.len);
    type_->spell.ptr = NULL;
}


static const KAst *parser_islands_isl_ast_of(const Ctx *c, const KModule *m) { return m && m->ast ? m->ast : c->ast; }


static const KModule *parser_islands_ast_module(const Ctx *c, const KAst *home) {
    for (size_t i = 0; i < c->ast->symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(c->ast->symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin && s->origin->ast == home) return s->origin;
    }
    return NULL;
}


static void parser_islands_kt_compose(Ctx *c, int t, const KSymbol *modifier_) {
    KType *k = parser_islands_isl_kt(c, t);
    char buf[K_SYMBOL_MAX];
    size_t n = names_mangle(modifier_, (keel_slice_char){ sizeof buf, buf });
    if (n > sizeof buf) return;
    for (int i = 0; i < k->argc; i++) {
        const char *s = parser_islands_isl_kt_symbol(c, k->arg[i]);
        size_t len = strlen(s);
        if (!len || n + 1 + len >= sizeof buf) return;
        buf[n++] = '_';
        memcpy(buf + n, s, len);
        n += len;
    }
    parser_islands_isl_kt_set_symbol(k, buf, n);
}





static bool parser_islands_target_is_instance(const KAst *a, const KSpecifier *spec) {
    if (spec->kind == K_SPEC_MODIFIER) return true;
    if (spec->kind != K_SPEC_NAMED_TYPE) return false;
    const KSymbol *s = names_resolve(a->symbols, spec->type_name);
    return s && s->kind == K_SYM_TYPE && s->alias.len;
}

static int parser_islands_isl_kt_from_text_depth(Ctx *c, const KSymbolTable *symbols, keel_slice_char text, int depth) {
    int t = parser_islands_isl_kt_new(c);
    if (t < 0) return -1;
    char sym[K_SYMBOL_MAX];
    size_t n = instances_spec_symbol(text, symbols, sym, sizeof sym);
    if (n != SIZE_MAX) parser_islands_isl_kt_set_symbol(parser_islands_isl_kt(c, t), sym, n);
    parser_islands_isl_kt(c, t)->spell = text;
    KLexer lexer;
    TKPpKind pp;
    KToken first = parser_islands_isl_enter_text(text, &lexer, &pp);
    while (first.len && (token_spelled(first, "const") || token_spelled(first, "volatile") ||
                         token_spelled(first, "_Atomic")))
        first = lexer_next(&lexer, &pp);
    KSpecifier spec;
    KToken next = {0};

    if (n != SIZE_MAX && first.len) {
        KLexer peek = lexer;
        TKPpKind peek_pp = pp;
        KToken after = lexer_next(&peek, &peek_pp);
        if (names_c_arith_word(first) || (token_is_c_word_named(first, "char") && names_c_arith_word(after)))
            parser_islands_isl_kt(c, t)->spell = (keel_slice_char){0};

        const char *kw = token_is_c_word_named(first, "struct") ? "struct" : token_is_c_word_named(first, "union") ? "union"
                       : token_is_c_word_named(first, "enum") ? "enum" : NULL;
        if (kw) { parser_islands_isl_kt(c, t)->spell = (keel_slice_char){0}; parser_islands_isl_kt(c, t)->tag = kw; }
    }
    if (!first.len || !token_is_ident(first) ||
        !parser_declarator_known_type(&lexer, first, symbols, &spec, &next, &pp) || spec.kind == K_SPEC_NONE) {
        parser_islands_isl_kt(c, t)->kind = n != SIZE_MAX ? KT_PRIM : KT_NONE;
        if (n != SIZE_MAX) parser_islands_kt_own_spell(parser_islands_isl_kt(c, t));
        return t;
    }
    if (spec.kind == K_SPEC_NAMED_TYPE) {
        const KSymbol *s = names_resolve(symbols, spec.type_name);




        if (s && s->kind == K_SYM_TYPE && s->alias.len && depth < K_SPEC_MAX_DEPTH) {
            const KSymbolTable *home = s->origin && s->origin->ast ? s->origin->ast->symbols : symbols;
            int al = parser_islands_isl_kt_from_text_depth(c, home, s->alias, depth + 1);
            if (al >= 0 && parser_islands_isl_kt(c, al)->kind != KT_NONE) {
                parser_islands_isl_kt(c, al)->via = s;
                if (n != SIZE_MAX) parser_islands_isl_kt_set_symbol(parser_islands_isl_kt(c, al), sym, n);
                return al;
            }
        }
        parser_islands_isl_kt(c, t)->kind = names_primitive(spec.type_name) ? KT_PRIM : KT_NAMED;
        if (parser_islands_isl_kt(c, t)->kind == KT_PRIM) parser_islands_kt_own_spell(parser_islands_isl_kt(c, t));
        if (s) { parser_islands_isl_kt(c, t)->module = s->origin; parser_islands_isl_kt(c, t)->name = s->name; }
        return t;
    }
    const KSymbol *m = names_resolve(symbols, spec.modifier_name);
    parser_islands_isl_kt(c, t)->kind = KT_MODIFIER;
    if (m) { parser_islands_isl_kt(c, t)->module = m->origin; parser_islands_isl_kt(c, t)->name = m->name; }
    for (size_t i = 0; i < spec.arg_count; i++) {
        int arg = parser_islands_isl_kt_from_text_depth(c, symbols, spec.args[i], 0);
        if (parser_islands_isl_kt(c, t)->argc < K_SPEC_MAX_ARGS) parser_islands_isl_kt(c, t)->arg[parser_islands_isl_kt(c, t)->argc++] = arg;
    }
    return t;
}

static int parser_islands_isl_kt_from_text(Ctx *c, const KSymbolTable *symbols, keel_slice_char text) {
    return parser_islands_isl_kt_from_text_depth(c, symbols, text, 0);
}


static int parser_islands_isl_kt_written(Ctx *c, keel_slice_char text) {
    return c->inst_mode ? parser_islands_isl_kt_from_home(c, c->ast, text, 0) : parser_islands_isl_kt_from_text(c, c->ast->symbols, text);
}


static bool parser_islands_declared_const(const KAst *a, size_t at) {
    size_t first = at, depth = 0;
    while (first > 0) {
        if (parser_islands_isl_punct(a, first - 1, ")") || parser_islands_isl_punct(a, first - 1, "]")) depth++;
        else if (parser_islands_isl_punct(a, first - 1, "(") || parser_islands_isl_punct(a, first - 1, "[")) { if (!depth) break; depth--; }
        else if (!depth && (parser_islands_isl_punct(a, first - 1, ";") || parser_islands_isl_punct(a, first - 1, "{") || parser_islands_isl_punct(a, first - 1, "}") ||
                            parser_islands_isl_punct(a, first - 1, ",") || parser_islands_isl_punct(a, first - 1, ":"))) break;
        first--;
    }
    while (first < at && (parser_islands_isl_word(a, first, "volatile") || parser_islands_isl_word(a, first, "static") || parser_islands_isl_word(a, first, "register") ||
                          parser_islands_isl_word(a, first, "priv") || parser_islands_isl_word(a, first, "pub") || parser_islands_isl_word(a, first, "parent") || parser_islands_isl_word(a, first, "child"))) first++;
    return first < at && parser_islands_isl_word(a, first, "const");
}

static int parser_islands_kt_of_local(Ctx *c, const Local *l) {
    int t;
    if (l->rank > 0) {
        t = parser_islands_isl_kt_new(c);
        if (t < 0) return -1;


        int element = c->proto_mode && c->proto_array ? parser_islands_kt_copy(c, 1)
                    : c->inst_mode ? parser_islands_isl_kt_from_home(c, c->ast, l->element, 0)
                                   : parser_islands_isl_kt_from_text(c, c->ast->symbols, l->element);
        parser_islands_isl_kt(c, t)->kind = KT_ARRAY;
        parser_islands_isl_kt(c, t)->rank = l->rank;
        parser_islands_isl_kt(c, t)->dims = l->dims;
        parser_islands_isl_kt(c, t)->elem = element;
    } else if (l->proto_param) {
        t = c->proto_mode ? parser_islands_kt_copy(c, 0) : parser_islands_isl_kt_new(c);
    } else if (l->spec.kind == K_SPEC_NONE) {
        t = parser_islands_isl_kt_new(c);
    } else if (c->proto_mode && !names_resolve(c->ast->symbols, l->spec.text)) {
        t = parser_islands_kt_copy(c, 0);
    } else if (c->inst_mode) {
        t = parser_islands_isl_kt_from_home(c, c->ast, l->spec.text, 0);
    } else {
        t = parser_islands_isl_kt_from_text(c, c->ast->symbols, l->spec.text);
    }
    if (t >= 0) {
        parser_islands_isl_kt(c, t)->pointers = l->rank > 0 ? 0 : l->pointers;
        parser_islands_isl_kt(c, t)->c_rank = l->rank > 0 ? 0 : l->c_rank;
        parser_islands_isl_kt(c, t)->lvalue = true;
        parser_islands_isl_kt(c, t)->is_const = parser_islands_declared_const(c->ast, l->decl_at);
    }
    return t;
}


static size_t parser_islands_isl_binders_of(const KAst *home, keel_slice_char out[8]) {
    const KAstNode *m = parser_islands_isl_module_node(home);
    size_t n = 0;
    for (size_t j = m->tags_first; j < m->tags_end; j++) if (parser_islands_isl_ident(home, j) && n < 8) out[n++] = parser_islands_isl_tok(home, j);
    for (size_t j = m->type_first; j < m->type_end; j++) if (parser_islands_isl_ident(home, j) && n < 8) out[n++] = parser_islands_isl_tok(home, j);
    return n;
}







static bool parser_islands_kt_apply_dims(Ctx *c, const KAst *home, int inst, int t, const KSymbol *modifier_, const KSpecifier *spec) {
    keel_slice_char val[K_SPEC_MAX_DIMS];
    size_t nd = 0;
    const KAstNode *mod = parser_islands_isl_module_node(home);
    for (size_t j = mod->dim_first; j < mod->dim_end; j++) if (parser_islands_isl_ident(home, j)) nd++;
    if (nd > K_SPEC_MAX_DIMS) return false;
    if (inst >= 0 && nd) {
        const KType *it = parser_islands_isl_kt(c, inst);
        size_t end = strlen(it->symbol);
        for (int g = it->argc; g-- > 0; ) {
            size_t al = strlen(parser_islands_isl_kt_symbol(c, it->arg[g]));
            if (end < al + 1) return false;
            end -= al + 1;
        }
        for (size_t d = nd; d-- > 0; ) {
            size_t q = end;
            while (q > 0 && it->symbol[q - 1] >= '0' && it->symbol[q - 1] <= '9') q--;
            if (q == end || q == 0 || it->symbol[q - 1] != '_') return false;
            val[d] = (keel_slice_char){ end - q, (char *)it->symbol + q };
            end = q - 1;
        }
    }
    char buf[K_SYMBOL_MAX];
    size_t n = names_mangle(modifier_, (keel_slice_char){ sizeof buf, buf });
    if (n >= sizeof buf) return false;
    for (size_t i = 0; i < spec->dim_count; i++) {
        keel_slice_char d = spec->dims[i];
        while (d.len && d.ptr[0] == ' ') { d.ptr++; d.len--; }
        while (d.len && d.ptr[d.len - 1] == ' ') d.len--;
        if (!d.len) return false;
        size_t p = 0;
        for (size_t j = mod->dim_first; j < mod->dim_end; j++) {
            if (!parser_islands_isl_ident(home, j)) continue;
            KToken b = parser_islands_isl_tok(home, j);
            if (b.len == d.len && !memcmp(b.ptr, d.ptr, d.len)) { d = val[p]; break; }
            p++;
        }
        for (size_t k = 0; k < d.len; k++) if (d.ptr[k] < '0' || d.ptr[k] > '9') return false;
        while (d.len > 1 && d.ptr[0] == '0') { d.ptr++; d.len--; }
        if (n + 1 + d.len >= sizeof buf) return false;
        buf[n++] = '_';
        memcpy(buf + n, d.ptr, d.len);
        n += d.len;
    }
    KType *k = parser_islands_isl_kt(c, t);
    for (int i = 0; i < k->argc; i++) {
        const char *s = parser_islands_isl_kt_symbol(c, k->arg[i]);
        size_t len = strlen(s);
        if (!len || n + 1 + len >= sizeof buf) return false;
        buf[n++] = '_';
        memcpy(buf + n, s, len);
        n += len;
    }
    parser_islands_isl_kt_set_symbol(k, buf, n);
    return true;
}











static int parser_islands_kt_invert_dims(Ctx *c, const KAst *home, const KModule *module_, const KSymbol *modifier_,
                           const KType *arg, size_t open, size_t close) {
    const KAstNode *mod = parser_islands_isl_module_node(home);
    keel_slice_char val[K_SPEC_MAX_DIMS];
    size_t nd = 0;
    for (size_t j = mod->dim_first; j < mod->dim_end; j++) if (parser_islands_isl_ident(home, j)) nd++;
    if (!nd || nd > K_SPEC_MAX_DIMS || arg->argc > K_SPEC_MAX_ARGS || !*arg->symbol) return -1;
    size_t end = strlen(arg->symbol);
    for (int g = arg->argc; g-- > 0; ) {
        size_t al = strlen(parser_islands_isl_kt_symbol(c, arg->arg[g]));
        if (end < al + 1) return -1;
        end -= al + 1;
    }
    keel_slice_char aval[K_SPEC_MAX_DIMS];
    for (size_t d = nd; d-- > 0; ) {
        size_t q = end;
        while (q > 0 && arg->symbol[q - 1] >= '0' && arg->symbol[q - 1] <= '9') q--;
        if (q == end || q == 0 || arg->symbol[q - 1] != '_') return -1;
        aval[d] = (keel_slice_char){ end - q, (char *)arg->symbol + q };
        end = q - 1;
    }
    size_t pos = 0;
    for (size_t j = open + 1; j < close; j++) {
        if (parser_islands_isl_punct(home, j, ",")) continue;
        if (pos >= nd || !parser_islands_isl_ident(home, j)) return -1;
        size_t p = 0, found = SIZE_MAX;
        for (size_t k = mod->dim_first; k < mod->dim_end; k++) {
            if (!parser_islands_isl_ident(home, k)) continue;
            if (k_symtab_same_name(parser_islands_isl_tok(home, k), parser_islands_isl_tok(home, j))) { found = p; break; }
            p++;
        }
        if (found == SIZE_MAX) return -1;
        val[found] = aval[pos++];
    }
    if (pos != nd) return -1;
    int t = parser_islands_isl_kt_new(c);
    if (t < 0) return -1;
    KType *k = parser_islands_isl_kt(c, t);
    k->kind = KT_MODIFIER;
    k->module = module_;
    k->name = modifier_->name;
    for (int i = 0; i < arg->argc; i++) k->arg[k->argc++] = parser_islands_kt_copy(c, arg->arg[i]);
    char buf[K_SYMBOL_MAX];
    size_t n = names_mangle(modifier_, (keel_slice_char){ sizeof buf, buf });
    if (n >= sizeof buf) return -1;
    for (size_t d = 0; d < nd; d++) {
        if (n + 1 + val[d].len >= sizeof buf) return -1;
        buf[n++] = '_';
        memcpy(buf + n, val[d].ptr, val[d].len);
        n += val[d].len;
    }
    for (int i = 0; i < k->argc; i++) {
        const char *s = parser_islands_isl_kt_symbol(c, k->arg[i]);
        size_t len = strlen(s);
        if (!len || n + 1 + len >= sizeof buf) return -1;
        buf[n++] = '_';
        memcpy(buf + n, s, len);
        n += len;
    }
    parser_islands_isl_kt_set_symbol(k, buf, n);
    return t;
}




static bool parser_islands_kt_param_dims_paren(const KAst *home, const Param *p, size_t *open) {
    for (size_t j = p->first; j < p->end; j++) {
        if (!parser_islands_isl_ident(home, j) || !k_symtab_same_name(parser_islands_isl_tok(home, j), p->base)) continue;
        if (j + 1 < p->end && parser_islands_isl_punct(home, j + 1, "(")) { *open = j + 1; return true; }
        return false;
    }
    return false;
}





static int parser_islands_kt_sibling(Ctx *c, const KAst *home, int inst, KToken name) {
    int t = parser_islands_kt_copy(c, inst);
    if (t < 0) return -1;
    KType *k = parser_islands_isl_kt(c, t);
    if (inst < 0 || !k->name.len || k_symtab_same_name(k->name, name)) return t;
    const KSymbol *from = names_resolve(home->symbols, k->name), *to = names_resolve(home->symbols, name);
    if (!from || !to || from->kind != K_SYM_MODIFIER || to->kind != K_SYM_MODIFIER) return t;
    char old[K_SYMBOL_MAX], now[K_SYMBOL_MAX];
    size_t on = names_mangle(from, (keel_slice_char){ sizeof old, old });
    size_t nn = names_mangle(to, (keel_slice_char){ sizeof now, now });
    size_t len = strlen(k->symbol);
    if (on >= sizeof old || nn >= sizeof now || on > len || memcmp(k->symbol, old, on) != 0 || nn + (len - on) >= sizeof k->symbol)
        return t;
    char buf[K_SYMBOL_MAX];
    memcpy(buf, now, nn);
    memcpy(buf + nn, k->symbol + on, len - on);
    parser_islands_isl_kt_set_symbol(k, buf, nn + (len - on));
    k->name = name;
    return t;
}



static int parser_islands_kt_argument_from_home(Ctx *c, const KAst *home, keel_slice_char text, int inst) {
    int arg = parser_islands_isl_kt_from_home(c, home, text, inst);
    if (arg >= 0 && parser_islands_isl_kt(c, arg)->kind == KT_NAMED) {
        const KSymbol *s = names_resolve(home->symbols, parser_islands_isl_kt(c, arg)->name);
        if (s && s->kind == K_SYM_TYPE && s->alias.len)
            return parser_islands_isl_kt_from_text(c, home->symbols, text);
    }
    return arg;
}




static int parser_islands_isl_kt_from_home_inner(Ctx *c, const KAst *home, keel_slice_char text, int inst) {
    KLexer lexer;
    TKPpKind pp;
    KToken first = parser_islands_isl_enter_text(text, &lexer, &pp);
    while (first.len && (token_spelled(first, "const") || token_spelled(first, "volatile") ||
                         token_spelled(first, "_Atomic")))
        first = lexer_next(&lexer, &pp);
    if (!first.len) return -1;
    keel_slice_char body = { (size_t)(text.ptr + text.len - first.ptr), first.ptr };
    KToken after = lexer_next(&lexer, &pp);
    keel_slice_char binders[8];
    size_t nb = parser_islands_isl_binders_of(home, binders);



    if (token_is_punct(after, ".")) {
        KLexer look;
        KToken rest;
        TKPpKind lpp;
        KToken head = parser_islands_isl_enter_text(body, &look, &lpp);
        keel_slice_char qualified = parser_scan_qualified_name(&look, head, &rest, &lpp);
        const KSymbol *s = rest.len ? NULL : names_resolve(home->symbols, qualified);
        if (s && s->kind == K_SYM_MODIFIER && s->origin) {
            int t = parser_islands_isl_kt_new(c);
            if (t < 0) return -1;
            parser_islands_isl_kt(c, t)->kind = KT_MODIFIER;
            parser_islands_isl_kt(c, t)->module = s->origin;
            parser_islands_isl_kt(c, t)->name = s->name;
            for (int i = 0; i < s->arity - s->dim_arity && i < K_SPEC_MAX_ARGS; i++) {
                int arg = inst >= 0 && i < parser_islands_isl_kt(c, inst)->argc ? parser_islands_kt_copy(c, parser_islands_isl_kt(c, inst)->arg[i]) : -1;
                if (arg < 0) return -1;
                parser_islands_isl_kt(c, t)->arg[parser_islands_isl_kt(c, t)->argc++] = arg;
            }
            parser_islands_kt_compose(c, t, s);
            return t;
        }
    }

    if (!after.len) {
        for (size_t p = 0; p < nb; p++)
            if (k_symtab_same_name(binders[p], first)) {
                if (inst < 0 || p >= (size_t)parser_islands_isl_kt(c, inst)->argc) return -1;
                return parser_islands_kt_copy(c, parser_islands_isl_kt(c, inst)->arg[p]);
            }
        if (parser_islands_isl_is_modifier(home, first)) return parser_islands_kt_sibling(c, home, inst, first);


        for (size_t i = 0; i < home->nodes.len; i++) {
            const KAstNode *d = parser_islands_isl_node_at(home, i);
            if (d->kind != K_AST_TYPE || !k_symtab_same_name(parser_islands_isl_tok(home, d->name_first), first)) continue;
            int t = parser_islands_isl_kt_new(c);
            if (t < 0) return -1;
            parser_islands_isl_kt(c, t)->kind = KT_NAMED;
            parser_islands_isl_kt(c, t)->name = first;
            for (size_t k = 0; home->symbols && k < home->symbols->len; k++) {
                const KSymbol *q = keel_buffer_KSymbol_ptr(home->symbols, k);
                if (q->kind == K_SYM_TYPE && k_symtab_same_name(q->name, first) && q->origin &&
                    q->origin->ast == home) {
                    char buf[K_SYMBOL_MAX];
                    size_t n = names_mangle(q, (keel_slice_char){ sizeof buf, buf });
                    if (n < sizeof buf) parser_islands_isl_kt_set_symbol(parser_islands_isl_kt(c, t), buf, n);
                    parser_islands_isl_kt(c, t)->module = q->origin;
                }
            }
            return t;
        }
        const KSymbol *s = names_resolve(home->symbols, first);
        if (s && s->kind == K_SYM_MODIFIER && s->origin) {
            int t = parser_islands_isl_kt_new(c);
            if (t < 0) return -1;
            parser_islands_isl_kt(c, t)->kind = KT_MODIFIER;
            parser_islands_isl_kt(c, t)->module = s->origin;
            parser_islands_isl_kt(c, t)->name = s->name;
            for (int i = 0; i < s->arity - s->dim_arity && i < K_SPEC_MAX_ARGS; i++) {
                int arg = inst >= 0 && i < parser_islands_isl_kt(c, inst)->argc ? parser_islands_kt_copy(c, parser_islands_isl_kt(c, inst)->arg[i]) : -1;
                if (arg < 0) return -1;
                parser_islands_isl_kt(c, t)->arg[parser_islands_isl_kt(c, t)->argc++] = arg;
            }
            parser_islands_kt_compose(c, t, s);
            return t;
        }
        return parser_islands_isl_kt_from_text(c, home->symbols, text);
    }

    KLexer again;
    KSpecifier spec;
    KToken next = {0};
    KToken head = parser_islands_isl_enter_text(body, &again, &pp);
    if (!token_is_ident(head) || !parser_declarator_known_type(&again, head, home->symbols, &spec, &next, &pp) ||
        spec.kind != K_SPEC_MODIFIER) {


        const KSymbol *m = token_is_ident(head) ? names_resolve(home->symbols, head) : NULL;
        if (m && m->kind == K_SYM_MODIFIER && m->origin && m->arity - m->dim_arity == 1) {
            keel_slice_char rest = { (size_t)(body.ptr + body.len - after.ptr), after.ptr };
            int arg = parser_islands_kt_argument_from_home(c, home, rest, inst);
            int t = arg >= 0 ? parser_islands_isl_kt_new(c) : -1;
            if (t >= 0 && *parser_islands_isl_kt(c, arg)->symbol) {
                parser_islands_isl_kt(c, t)->kind = KT_MODIFIER;
                parser_islands_isl_kt(c, t)->module = m->origin;
                parser_islands_isl_kt(c, t)->name = m->name;
                parser_islands_isl_kt(c, t)->arg[parser_islands_isl_kt(c, t)->argc++] = arg;
                parser_islands_kt_compose(c, t, m);
                return t;
            }
        }
        return parser_islands_isl_kt_from_text(c, home->symbols, text);
    }
    const KSymbol *m = names_resolve(home->symbols, spec.modifier_name);
    if (!m || !m->origin) return -1;
    int t = parser_islands_isl_kt_new(c);
    if (t < 0) return -1;
    parser_islands_isl_kt(c, t)->kind = KT_MODIFIER;
    parser_islands_isl_kt(c, t)->module = m->origin;
    parser_islands_isl_kt(c, t)->name = m->name;
    for (size_t i = 0; i < spec.arg_count; i++) {
        int arg = parser_islands_kt_argument_from_home(c, home, spec.args[i], inst);
        if (arg < 0 || parser_islands_isl_kt(c, t)->argc == K_SPEC_MAX_ARGS) return -1;
        parser_islands_isl_kt(c, t)->arg[parser_islands_isl_kt(c, t)->argc++] = arg;
    }
    parser_islands_kt_compose(c, t, m);
    if (spec.dim_count && !parser_islands_kt_apply_dims(c, home, inst, t, m, &spec)) parser_islands_isl_kt(c, t)->symbol[0] = 0;
    return t;
}











static int parser_islands_isl_kt_from_home(Ctx *c, const KAst *home, keel_slice_char text, int inst) {
    int quals = 0;
    KLexer lexer;
    TKPpKind pp;
    KToken first = parser_islands_isl_enter_text(text, &lexer, &pp);
    for (;;) {
        if (token_spelled(first, "const")) quals |= 1;
        else if (token_spelled(first, "volatile")) quals |= 2;
        else if (token_spelled(first, "_Atomic")) quals |= 4;
        else break;
        first = lexer_next(&lexer, &pp);
    }














    if (quals) {
        KToken after = lexer_next(&lexer, &pp);
        if (after.len) quals = 0;
        else {
            keel_slice_char binders[8];
            size_t nb = parser_islands_isl_binders_of(home, binders);
            bool is_binder = false;
            for (size_t p = 0; p < nb; p++) if (k_symtab_same_name(binders[p], first)) { is_binder = true; break; }
            if (!is_binder) quals = 0;
        }
    }
    int t = parser_islands_isl_kt_from_home_inner(c, home, text, inst);
    if (t < 0 || !quals) return t;
    KType *k = parser_islands_isl_kt(c, t);
    char buf[K_SYMBOL_MAX];
    size_t n = 0;
    if (quals & 1) { memcpy(buf + n, "const_", 6); n += 6; }
    if (quals & 2) { memcpy(buf + n, "volatile_", 9); n += 9; }
    if (quals & 4) { memcpy(buf + n, "atomic_", 7); n += 7; }
    size_t slen = strlen(k->symbol);








    if (slen < n || memcmp(k->symbol, buf, n) != 0) {
        if (slen && n + slen < sizeof buf) {
            memcpy(buf + n, k->symbol, slen);
            parser_islands_isl_kt_set_symbol(k, buf, n + slen);
        }
    }




    if (k->kind == KT_PRIM) {
        keel_slice_char base = k->spell.len ? isl_kt_spell(k) : (keel_slice_char){ strlen(k->symbol), k->symbol };
        char qb[K_SYMBOL_MAX];
        size_t qn = 0;
        if (quals & 1) { memcpy(qb + qn, "const ", 6); qn += 6; }
        if (quals & 2) { memcpy(qb + qn, "volatile ", 9); qn += 9; }
        if (quals & 4) { memcpy(qb + qn, "_Atomic ", 8); qn += 8; }
        if (base.len >= qn && memcmp(base.ptr, qb, qn) == 0) return t;
        if (base.len && qn + base.len < sizeof qb) {
            memcpy(qb + qn, base.ptr, base.len);
            qn += base.len;
            memcpy(k->qspell, qb, qn);
            k->spell = (keel_slice_char){ qn, NULL };
        }
    }
    return t;
}


static int parser_islands_isl_ret_type(Ctx *c, const KAst *home, const KAstNode *fn, int inst) {
    size_t s = fn->first;
    while (s < fn->name_first && (parser_islands_isl_word(home, s, "pub") || parser_islands_isl_word(home, s, "priv") || parser_islands_isl_word(home, s, "inline") ||
                                  parser_islands_isl_word(home, s, "static") || parser_islands_isl_word(home, s, "extern") ||
                                  parser_decls_token_role(parser_islands_isl_tok(home, s)) == K_ROLE_CHILD))
        s++;
    size_t e = fn->name_first;
    int pointers = 0;
    while (e > s && parser_islands_isl_punct(home, e - 1, "*")) { pointers++; e--; }
    if (e <= s) return -1;
    int t = parser_islands_isl_kt_from_home(c, home, parser_islands_isl_range_text(home, (Range){ s, e }), inst);
    if (t >= 0) {
        parser_islands_isl_kt(c, t)->pointers = pointers;
        parser_islands_isl_kt(c, t)->lvalue = false;
        parser_islands_isl_kt(c, t)->is_const = parser_islands_isl_word(home, s, "const");
    }
    return t;
}



static int parser_islands_kt_find(Ctx *c, int t, const KModule *m, int depth) {
    if (t < 0 || depth > 8) return -1;
    KType *k = parser_islands_isl_kt(c, t);
    if (k->kind == KT_MODIFIER && k->module == m) return t;
    if (k->kind == KT_MODIFIER)
        for (int i = 0; i < k->argc; i++) {
            int found = parser_islands_kt_find(c, k->arg[i], m, depth + 1);
            if (found >= 0) return found;
        }
    if (k->kind == KT_ARRAY) return parser_islands_kt_find(c, k->elem, m, depth + 1);
    return -1;
}








static int parser_islands_isl_copied_modifier_arg(Ctx *c, const KAst *home, const Sig *sig, bool is_get, int inst) {
    int v = -1;
    if (is_get) {
        v = parser_islands_isl_ret_type(c, home, sig->fn, inst);
        if (v >= 0 && parser_islands_isl_kt(c, v)->pointers) return -1;
    } else if (sig->n) {
        v = parser_islands_isl_kt_from_home(c, home, parser_islands_isl_range_text(home, parser_islands_isl_param_type(home, &sig->p[sig->n - 1])), inst);
        if (v >= 0 && (sig->p[sig->n - 1].pointer || parser_islands_isl_kt(c, v)->pointers)) return -1;
    }
    if (v < 0 || parser_islands_isl_kt(c, v)->kind != KT_MODIFIER) return -1;
    const KType *ik = parser_islands_isl_kt(c, inst);
    for (int i = 0; i < ik->argc; i++) {
        int arg = ik->arg[i];
        if (arg >= 0 && parser_islands_isl_kt(c, arg)->kind == KT_MODIFIER && strcmp(parser_islands_isl_kt_symbol(c, arg), parser_islands_isl_kt_symbol(c, v)) == 0)
            return arg;
    }
    return -1;
}




static int parser_islands_scan_fields(Ctx *c, const KAst *ast, size_t first, size_t last, keel_slice_char field, int inst) {
    for (size_t j = first; j < last; ) {
        size_t e = j, depth = 0;
        while (e < last && !(depth == 0 && parser_islands_isl_punct(ast, e, ";"))) {
            if (parser_islands_isl_punct(ast, e, "(") || parser_islands_isl_punct(ast, e, "[") || parser_islands_isl_punct(ast, e, "{")) depth++;
            else if (parser_islands_isl_punct(ast, e, ")") || parser_islands_isl_punct(ast, e, "]") || parser_islands_isl_punct(ast, e, "}")) depth--;
            e++;
        }
        size_t k = j;
        if (parser_islands_isl_word(ast, k, "alignas") && parser_islands_isl_punct(ast, k + 1, "(")) {
            size_t cp = parser_islands_isl_close_paren(ast, k + 1, e);
            if (cp != SIZE_MAX) k = cp + 1;
        }
        bool is_const = false;
        for (; k < e && (parser_islands_isl_word(ast, k, "const") || parser_islands_isl_word(ast, k, "volatile")); k++) if (parser_islands_isl_word(ast, k, "const")) is_const = true;
        KLexer lexer;
        TKPpKind pp;
        if (k < e && parser_islands_isl_word(ast, k, "array")) {
            KToken next = {0}, head = parser_islands_isl_enter(ast, k + 1, &lexer, &pp);
            keel_slice_char element;
            if (parser_declarator_argument(&lexer, head, ast->symbols, &element, &next, &pp))
                for (KToken d = next; d.len; ) {
                    KDeclarator decl;
                    KToken after;
                    if (!(token_is_punct(d, "*") || token_is_ident(d))) break;
                    if (!parser_declarator_scan(&lexer, d, &decl, &after, &pp) || !decl.name.len || !decl.has_array_suffix) break;
                    if (k_symtab_same_name(decl.name, field)) {
                        const char *dims = decl.name.ptr + decl.name.len, *end = after.len ? after.ptr : dims;
                        int t = parser_islands_isl_kt_new(c);
                        if (t < 0) return -1;
                        parser_islands_isl_kt(c, t)->kind = KT_ARRAY;
                        parser_islands_isl_kt(c, t)->rank = parser_islands_isl_rank_of(dims, end);
                        parser_islands_isl_kt(c, t)->dims = (keel_slice_char){ (size_t)(end - dims), (char *)dims };
                        int elem = inst >= 0 ? parser_islands_isl_kt_from_home(c, ast, element, inst) : parser_islands_isl_kt_from_text(c, ast->symbols, element);
                        parser_islands_isl_kt(c, t)->elem = elem;
                        parser_islands_isl_kt(c, t)->lvalue = true;
                        parser_islands_isl_kt(c, t)->is_const = is_const;
                        return t;
                    }
                    if (!token_is_punct(after, ",")) break;
                    d = lexer_next(&lexer, &pp);
                }
        } else if (k < e && parser_islands_isl_ident(ast, k)) {
            KSpecifier spec;
            KToken next = {0}, head = parser_islands_isl_enter(ast, k, &lexer, &pp);
            if (parser_declarator_known_type(&lexer, head, ast->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE)
                for (KToken d = next; d.len; ) {
                    KDeclarator decl;
                    KToken after;
                    if (!(token_is_punct(d, "*") || token_is_ident(d))) break;
                    if (!parser_declarator_scan(&lexer, d, &decl, &after, &pp) || !decl.name.len) break;
                    if (k_symtab_same_name(decl.name, field)) {
                        int t = inst >= 0 ? parser_islands_isl_kt_from_home(c, ast, spec.text, inst) : parser_islands_isl_kt_from_text(c, ast->symbols, spec.text);
                        if (t >= 0) {
                            parser_islands_isl_kt(c, t)->pointers = decl.pointer_depth;
                            parser_islands_isl_kt(c, t)->lvalue = true;
                            parser_islands_isl_kt(c, t)->is_const = is_const;


                            if (decl.has_array_suffix) {
                                const char *dims = decl.name.ptr + decl.name.len;
                                parser_islands_isl_kt(c, t)->pointers++;
                                parser_islands_isl_kt(c, t)->lvalue = false;
                                if (!decl.parenthesized) parser_islands_isl_kt(c, t)->c_rank = parser_islands_isl_rank_of(dims, after.len ? after.ptr : dims);
                            }
                        }
                        return t;
                    }
                    if (!token_is_punct(after, ",")) break;
                    d = lexer_next(&lexer, &pp);
                }
        }
        j = e + 1;
    }
    return -1;
}

static int parser_islands_field_type(Ctx *c, int t, keel_slice_char field) {
    if (t < 0) return -1;
    KType *k = parser_islands_isl_kt(c, t);
    if ((k->kind != KT_NAMED && k->kind != KT_MODIFIER) || !k->name.len) return -1;
    const KAst *ast = parser_islands_isl_ast_of(c, k->module);
    if (!ast || !ast->symbols) return -1;

    bool modifier_ = k->kind == KT_MODIFIER;
    if (modifier_ && ast != c->ast) return -1;
    keel_slice_char owner = k->name;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(ast, i);
        if (n->kind != (modifier_ ? K_AST_MODIFIER : K_AST_TYPE) || !k_symtab_same_name(parser_islands_isl_tok(ast, n->name_first), owner)) continue;
        size_t open = n->first;
        while (open < n->end && !parser_islands_isl_punct(ast, open, "{")) open++;
        if (open == n->end) return -1;
        size_t depth = 0, close = open;
        for (; close < n->end; close++) {
            if (parser_islands_isl_punct(ast, close, "{")) depth++;
            else if (parser_islands_isl_punct(ast, close, "}") && --depth == 0) break;
        }
        return parser_islands_scan_fields(c, ast, open + 1, close, field, modifier_ ? t : -1);
    }
    return -1;
}


static int parser_islands_c_element(Ctx *c, int t) {
    KType *k = parser_islands_isl_kt(c, t);
    if (--k->c_rank == 0) { k->pointers--; k->lvalue = true; }
    return t;
}


static int parser_islands_index_type(Ctx *c, int t, size_t count) {
    if (t < 0) return -1;
    if (parser_islands_isl_kt(c, t)->c_rank > 0) return count == 1 ? parser_islands_c_element(c, t) : -1;
    KType *k = parser_islands_isl_kt(c, t);
    if (k->kind == KT_ARRAY) {
        if (count > (size_t)k->rank) return -1;
        if (count == (size_t)k->rank) {
            bool is_const = k->is_const;
            int e = parser_islands_kt_copy(c, k->elem);
            if (e >= 0) { parser_islands_isl_kt(c, e)->lvalue = true; parser_islands_isl_kt(c, e)->is_const = is_const; }
            return e;
        }
        int rest = parser_islands_kt_copy(c, t);
        if (rest >= 0) parser_islands_isl_kt(c, rest)->rank -= (int)count;
        return rest;
    }
    if (k->kind == KT_MODIFIER && k->module) {
        const KAst *home = parser_islands_isl_ast_of(c, k->module);
        Sig sig = parser_islands_isl_find_verb(home, diag_text("ptr"), count + 1);
        if (!sig.found) return -1;
        int p = parser_islands_isl_ret_type(c, home, sig.fn, t);
        if (p < 0 || parser_islands_isl_kt(c, p)->pointers < 1) return -1;
        parser_islands_isl_kt(c, p)->pointers--;
        parser_islands_isl_kt(c, p)->lvalue = true;
        return p;
    }
    return -1;
}


static int parser_islands_view_type(Ctx *c, int t) {
    if (t < 0 || parser_islands_isl_kt(c, t)->c_rank > 0) return -1;
    KTypeKind kind = parser_islands_isl_kt(c, t)->kind;
    const KModule *m = parser_islands_isl_kt(c, t)->module;
    if (kind == KT_ARRAY) {
        int elem = parser_islands_isl_kt(c, t)->elem;
        m = parser_islands_isl_module_by_name(c->ast->symbols, "keel.array");
        if (parser_islands_isl_kt(c, t)->rank != 1 || elem < 0 || !m) return -1;
        t = parser_islands_isl_kt_new(c);
        if (t < 0) return -1;
        parser_islands_isl_kt(c, t)->kind = KT_MODIFIER;
        parser_islands_isl_kt(c, t)->module = m;
        parser_islands_isl_kt(c, t)->argc = 1;
        parser_islands_isl_kt(c, t)->arg[0] = elem;
    } else if (kind != KT_MODIFIER || !m) return -1;
    const KAst *home = parser_islands_isl_ast_of(c, m);
    Sig sig = parser_islands_isl_find_verb(home, diag_text("as_slice"), 3);
    return sig.found ? parser_islands_isl_ret_type(c, home, sig.fn, t) : -1;
}

static bool parser_islands_first_arg(const KAst *a, size_t open, Range *out) {
    size_t depth = 0, j = open + 1;
    for (; j < a->tokens.len; j++) {
        if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{")) depth++;
        else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}")) { if (depth == 0) break; depth--; }
        else if (depth == 0 && parser_islands_isl_punct(a, j, ",")) break;
    }
    if (j == open + 1) return false;
    *out = (Range){ open + 1, j };
    return true;
}

static bool parser_islands_callee_at(Ctx *c, size_t i, parser_islands_Callee *out) {
    const KAst *a = c->ast;
    KToken name = parser_islands_isl_tok(a, i);
    if (!parser_islands_isl_ident(a, i)) return false;




    if (parser_islands_isl_punct(a, i + 1, ".") && parser_islands_isl_ident(a, i + 2)) {
        size_t qlen = 0;
        bool indirect = false;
        const KModule *m = parser_islands_isl_module_alias_at_ex(a->symbols, a, i, &qlen, &indirect);
        if (m && parser_islands_isl_punct(a, i + qlen, ".") && parser_islands_isl_ident(a, i + qlen + 1) && parser_islands_isl_punct(a, i + qlen + 2, "(")) {
            if (indirect) {
                KToken last = parser_islands_isl_tok(a, i + qlen - 1);
                keel_slice_char full = { (size_t)((last.ptr + last.len) - name.ptr), name.ptr };
                parser_islands_isl_diag3(c, K_DIAG_INDIRECT_IMPORT, name, full, (keel_slice_char){0}, (keel_slice_char){0});
            }
            *out = (parser_islands_Callee){ i + qlen + 1, i + qlen + 2, m };
            return true;
        }
        if (parser_islands_isl_punct(a, i + 3, "(")) return false;
    }
    if (parser_islands_isl_find_local(c, name)) return false;
    if (!parser_islands_isl_punct(a, i + 1, "(")) return false;
    Range first;
    if (parser_islands_first_arg(a, i + 1, &first)) {
        int t = parser_islands_isl_type_of(c, first);
        if (t >= 0 && parser_islands_isl_kt(c, t)->kind == KT_MODIFIER && parser_islands_isl_kt(c, t)->module) {
            const KAst *home = parser_islands_isl_ast_of(c, parser_islands_isl_kt(c, t)->module);
            if (parser_islands_isl_find_verb(home, name, SIZE_MAX).found) {
                *out = (parser_islands_Callee){ i, i + 1, parser_islands_isl_kt(c, t)->module };
                return true;
            }
        }
    }
    for (size_t k = 0; k < a->nodes.len; k++)
        if (parser_islands_isl_node_at(a, k)->kind == K_AST_FUNCTION && k_symtab_same_name(parser_islands_isl_tok(a, parser_islands_isl_node_at(a, k)->name_first), name)) {

            *out = (parser_islands_Callee){ i, i + 1, c->inst_mode ? c->inst_types[0].module : NULL };
            return true;
        }
    return false;
}


static int parser_islands_call_result(Ctx *c, size_t callee, size_t verb, size_t open, const KModule *module_) {
    bool quiet = c->quiet;
    CallProbe *probe = c->probe;
    c->quiet = true;
    c->probe = NULL;
    int t = parser_islands_call_core(c, callee, verb, open, module_);
    c->quiet = quiet;
    c->probe = probe;
    return t;
}




static bool parser_islands_isl_call_probe(Ctx *c, Range r, CallProbe *out) {
    const KAst *a = c->ast;
    while (r.end > r.first + 1 && parser_islands_isl_punct(a, r.first, "(") && parser_islands_isl_close_paren(a, r.first, r.end) == r.end - 1) {
        r.first++;
        r.end--;
    }
    parser_islands_Callee ce;
    if (r.first >= r.end || !parser_islands_isl_ident(a, r.first) || !parser_islands_callee_at(c, r.first, &ce)) return false;
    size_t close = parser_islands_isl_close_paren(a, ce.open, r.end);
    if (close == SIZE_MAX || close + 1 != r.end) return false;
    CallProbe *saved = c->probe;
    bool quiet = c->quiet;
    *out = (CallProbe){0};
    c->probe = out;
    c->quiet = true;
    parser_islands_call_core(c, r.first, ce.verb, ce.open, ce.module);
    c->probe = saved;
    c->quiet = quiet;
    return out->seen;
}




static int parser_islands_isl_type_of(Ctx *c, Range r) {
    const KAst *a = c->ast;
    while (r.end > r.first + 1 && parser_islands_isl_punct(a, r.first, "(") && parser_islands_isl_close_paren(a, r.first, r.end) == r.end - 1) {
        r.first++;
        r.end--;
    }
    if (r.first >= r.end) return -1;
    if (parser_islands_isl_punct(a, r.first, "*") || parser_islands_isl_punct(a, r.first, "&")) {
        bool star = parser_islands_isl_punct(a, r.first, "*");
        int t = parser_islands_isl_type_of(c, (Range){ r.first + 1, r.end });
        if (t < 0) return -1;
        if (star) {
            if (parser_islands_isl_kt(c, t)->pointers < 1) return -1;
            if (parser_islands_isl_kt(c, t)->c_rank > 0) return parser_islands_c_element(c, t);
            parser_islands_isl_kt(c, t)->pointers--;
            parser_islands_isl_kt(c, t)->lvalue = true;
        } else {
            parser_islands_isl_kt(c, t)->pointers++;
            parser_islands_isl_kt(c, t)->lvalue = false;
        }
        return t;
    }
    if (!parser_islands_isl_ident(a, r.first)) return -1;
    size_t j = r.first;
    int t = -1;
    parser_islands_Callee ce;
    if (parser_islands_callee_at(c, j, &ce)) {
        size_t close = parser_islands_isl_close_paren(a, ce.open, r.end);
        if (close == SIZE_MAX) return -1;
        t = parser_islands_call_result(c, j, ce.verb, ce.open, ce.module);
        j = close + 1;
    } else {
        const Local *l = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, j));
        if (!l) return -1;
        t = parser_islands_kt_of_local(c, l);
        j++;
    }
    while (t >= 0 && j < r.end) {
        if (parser_islands_isl_punct(a, j, "[")) {
            size_t close = parser_islands_isl_close_bracket(a, j, r.end);
            if (close == SIZE_MAX) return -1;
            size_t count = 1;
            bool view = false;
            for (size_t k = j + 1, d = 0; k < close; k++) {
                if (parser_islands_isl_punct(a, k, "(") || parser_islands_isl_punct(a, k, "[") || parser_islands_isl_punct(a, k, "{")) d++;
                else if (parser_islands_isl_punct(a, k, ")") || parser_islands_isl_punct(a, k, "]") || parser_islands_isl_punct(a, k, "}")) d--;
                else if (d == 0 && parser_islands_isl_punct(a, k, ",")) count++;
                else if (d == 0 && parser_islands_isl_punct(a, k, "..")) view = true;
            }
            t = view ? parser_islands_view_type(c, t) : parser_islands_index_type(c, t, count);
            j = close + 1;
        } else if ((parser_islands_isl_punct(a, j, ".") || parser_islands_isl_punct(a, j, "->")) && parser_islands_isl_ident(a, j + 1)) {
            bool base_const = parser_islands_isl_kt(c, t)->is_const;
            t = parser_islands_field_type(c, t, parser_islands_isl_tok(a, j + 1));
            if (t >= 0 && base_const && !parser_islands_isl_kt(c, t)->pointers) parser_islands_isl_kt(c, t)->is_const = true;
            j += 2;
        } else {
            return -1;
        }
    }
    return j == r.end ? t : -1;
}

static void parser_islands_isl_resolution_begin(Ctx *c) {
    if (c->nest++ != 0) return;
    c->type_count = 0;
    if (c->inst_mode) {
        memcpy(c->types, c->inst_types, (size_t)c->inst_n * sizeof *c->types);
        c->type_count = c->inst_n;
    }
}

static void parser_islands_isl_resolution_end(Ctx *c) { c->nest--; }





static bool parser_islands_module_instance_prefix(Ctx *c, const KAst *home, int inst, Text *t) {
    parser_islands_isl_put_module_prefix(t, home);
    for (int i = 0; inst >= 0 && i < parser_islands_isl_kt(c, inst)->argc; i++) {
        const char *s = parser_islands_isl_kt_symbol(c, parser_islands_isl_kt(c, inst)->arg[i]);
        if (!*s) return false;
        parser_islands_isl_put_str(t, "_");
        parser_islands_isl_put_str(t, s);
    }
    return t->ok;
}

static bool parser_islands_mentions_own(const KAst *home, const Param *p) {
    for (size_t k = p->first; k < p->end; k++)
        if (parser_islands_isl_ident(home, k) && parser_islands_isl_is_modifier(home, parser_islands_isl_tok(home, k))) return true;
    return false;
}





static bool parser_islands_erased_type_arg_foreign(const Ctx *c, Range r) {
    const KAst *a = c->ast;
    for (size_t j = r.first; j < r.end; j++) if (parser_islands_isl_punct(a, j, ".")) return true;
    if (r.end != r.first + 1 || !parser_islands_isl_ident(a, r.first)) return false;
    KToken t = parser_islands_isl_tok(a, r.first);
    if (names_primitive((keel_slice_char){ t.len, (char *)t.ptr })) return false;
    if (parser_islands_isl_binder(a, (keel_slice_char){ t.len, (char *)t.ptr })) return false;
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *n = parser_islands_isl_node_at(a, k);
        if (n->name_first < n->name_end && k_symtab_same_name(parser_islands_isl_tok(a, n->name_first), t)) return false;
    }
    return true;
}

static int parser_islands_prim_type(Ctx *c, const char *name) {
    int t = parser_islands_isl_kt_new(c);
    if (t < 0) return -1;
    parser_islands_isl_kt(c, t)->kind = KT_PRIM;
    parser_islands_isl_kt_set_symbol(parser_islands_isl_kt(c, t), name, strlen(name));
    return t;
}













static void parser_islands_check_array_argument(Ctx *c, const KAst *home, const Param *p, Range arg, const KType *ak) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t open = SIZE_MAX;
    for (size_t j = p->first; j < p->end; j++) if (parser_islands_isl_punct(home, j, "[")) { open = j; break; }
    if (open == SIZE_MAX) return;
    bool binder = parser_islands_isl_word(home, open + 1, "size_t") && parser_islands_isl_ident(home, open + 2);
    if (!ak || ak->kind != KT_ARRAY) {
        if (binder && arg.end > arg.first)
            parser_islands_isl_diag3(c, K_DIAG_BINDER_ARGUMENT_NOT_ARRAY, parser_islands_isl_tok(a, arg.first), parser_islands_isl_range_text(a, arg), none, none);
        return;
    }
    keel_slice_char dims = parser_islands_isl_range_text(home, (Range){ open, p->end });
    int rank = parser_islands_isl_rank_of(dims.ptr, dims.ptr + dims.len);
    long want[8], got[8];
    size_t nw = parser_islands_isl_dims_of(c, dims, want), ng = parser_islands_isl_dims_of(c, ak->dims, got);
    bool wrong = rank != ak->rank;
    for (size_t d = 1; !wrong && d < nw && d < ng && d < 8; d++)
        if (want[d] >= 0 && got[d] >= 0 && want[d] != got[d]) wrong = true;
    if (!wrong && !binder && nw && ng && want[0] >= 0 && got[0] >= 0 && got[0] < want[0]) wrong = true;
    if (wrong) parser_islands_isl_diag3(c, K_DIAG_ARRAY_ARGUMENT_WRONG_DIMENSION, parser_islands_isl_tok(a, arg.first), parser_islands_isl_range_text(a, arg), ak->dims, dims);
}



static bool parser_islands_draft_only_name(const KAst *home, KToken name, bool public_only) {
    bool draft = false;
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *fn = parser_islands_isl_node_at(home, i);
        if (fn->kind != K_AST_FUNCTION || (public_only && !fn->is_public) ||
            !k_symtab_same_name(parser_islands_isl_tok(home, fn->name_first), name)) continue;
        if (!fn->is_draft) return false;
        draft = true;
    }
    return draft;
}

static void parser_islands_draft_use(Ctx *c, KToken at, keel_slice_char name) {
    parser_islands_isl_diag3(c, K_DIAG_USE_OF_DRAFT_FUNCTION, at, name, (keel_slice_char){0}, (keel_slice_char){0});
}

static int parser_islands_call_core(Ctx *c, size_t callee, size_t verb, size_t open, const KModule *module_) {
    KAst *a = c->ast;
    size_t close = parser_islands_isl_close_paren(a, open, a->tokens.len);
    if (close == SIZE_MAX) return -1;

    Range args[K_PARAMS_MAX];
    size_t argc = 0, start = open + 1, depth = 0;
    for (size_t j = open + 1; j <= close; j++) {
        if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{")) depth++;
        else if (j < close && (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}"))) depth--;
        else if (j == close || (depth == 0 && parser_islands_isl_punct(a, j, ","))) {
            if (j > start || argc > 0) {
                if (argc == K_PARAMS_MAX) return -1;
                args[argc++] = (Range){ start, j };
            }
            start = j + 1;
        }
    }

    const KAst *home = module_ ? parser_islands_isl_ast_of(c, module_) : a;
    if (!home) return -1;
    KToken name = parser_islands_isl_tok(a, verb);
    keel_slice_char written = parser_islands_isl_range_text(a, (Range){ callee, verb + 1 });
    int t0 = argc ? parser_islands_isl_type_of(c, args[0]) : -1;
    const KType *k0 = t0 >= 0 ? parser_islands_isl_kt(c, t0) : NULL;
    keel_slice_char none = {0};



    if (module_ && parser_islands_isl_module_named(home, "keel")) {
        bool length = token_spelled(name, "length"), capacity = token_spelled(name, "capacity"),
             dim = token_spelled(name, "dim");
        if (!(length || capacity || dim) || !argc) return -1;
        if (!k0 || k0->kind != KT_ARRAY) {
            if ((k0 && k0->kind != KT_NONE) || parser_islands_isl_container_shape(a, args[0]) == SHAPE_C)
                parser_islands_isl_diag3(c, K_DIAG_NOT_A_CONTAINER_EXPRESSION, parser_islands_isl_tok(a, args[0].first), written, parser_islands_isl_range_text(a, args[0]), none);
            return -1;
        }
        long known;
        if (dim && argc == 2 && !parser_islands_isl_decimal_of(c, args[1], &known))
            parser_islands_isl_diag3(c, K_DIAG_NONCONSTANT_DIM_INDEX, parser_islands_isl_tok(a, args[1].first), parser_islands_isl_range_text(a, args[1]), none, none);
        Text t = { .ok = true };
        parser_islands_isl_put(&t, written.ptr, written.len);
        parser_islands_isl_put_str(&t, "/");
        parser_islands_isl_put_uint(&t, argc);
        parser_islands_isl_put_str(&t, " \xe2\x86\x92 core dim:1");
        parser_islands_isl_emit(c, K_ISLAND_CALL, callee, &t);
        return parser_islands_prim_type(c, "size_t");
    }

    const KAst *original_home = home;
    Sig original = parser_islands_isl_find_verb(home, name, argc);


    if (module_ && callee != verb && original.found && !original.fn->is_public) return -1;
    if (c->check_draft_uses && !c->quiet &&
        (original.found ? original.fn->is_draft : parser_islands_draft_only_name(home, name, module_ && callee != verb))) {
        parser_islands_draft_use(c, parser_islands_isl_tok(a, callee), written);
        return -1;
    }

    keel_slice_char redirected = {0};






    bool proto_of = false;
    size_t redirect_arity = argc;
    const KAst *proto_home = NULL;
    Sig fsig = {0};
    if (argc) {
        Sig f = original;
        if (f.found && f.n && f.p[0].is_protocol) {
            KProtocolDecl pd;
            if (!parser_islands_isl_protocol_decl(c, home, f.p[0].base, &pd, 0)) return -1;
            const KModule *own_module = NULL;
            if (k0 && k0->kind == KT_ARRAY) {
                if (k0->rank > 1) {
                    parser_islands_isl_diag3(c, K_DIAG_FLAT_VIEW_OF_N_DIM_ARRAY, parser_islands_isl_tok(a, callee), written, parser_islands_isl_range_text(a, args[0]), k0->dims);
                    return -1;
                }
                own_module = parser_islands_isl_module_by_name(a->symbols, "keel.array");
            } else if (k0 && (k0->kind == KT_MODIFIER || k0->kind == KT_NAMED)) {
                own_module = k0->module;
            } else {
                return -1;
            }
            const KAst *own = own_module && own_module->ast ? own_module->ast
                            : k0->kind == KT_ARRAY ? NULL : a;
            Text missing = { .ok = true };
            if (!own || !parser_islands_isl_satisfies(c, own, k0->kind == KT_ARRAY ? (keel_slice_char){0} : k0->name, &pd, &missing, parser_islands_isl_tok(a, callee))) {
                parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, parser_islands_isl_tok(a, callee), parser_islands_isl_range_text(a, args[0]), f.p[0].base,
                      own ? parser_islands_isl_keep(c, &missing) : diag_text("its verbs"));
                return -1;
            }
            const KProtocolVerb *v = parser_islands_isl_verb_for_return(home, f.fn, &pd);
            if (!v) return -1;
            proto_of = true;
            proto_home = home;
            fsig = f;
            module_ = own_module;
            home = own;
            redirected = v->name;
            redirect_arity = v->arity;
        }
    }





    const Local *recv_param = !proto_of && !module_ && argc ? parser_islands_isl_arg_local(c, args[0]) : NULL;
    if (recv_param && recv_param->proto_param && k0 && (k0->kind == KT_MODIFIER || k0->kind == KT_NAMED) && k0->module) {
        module_ = k0->module;
        home = parser_islands_isl_ast_of(c, module_);
        if (!home) return -1;
    }

    Sig sig = !redirected.len && home == original_home
        ? original : parser_islands_isl_find_verb(home, redirected.len ? redirected : name, redirected.len ? redirect_arity : argc);
    if (c->check_draft_uses && !c->quiet && sig.found && sig.fn->is_draft) {
        parser_islands_draft_use(c, parser_islands_isl_tok(a, callee), written);
        return -1;
    }
    keel_slice_char declared = redirected.len ? redirected : name;
    bool gen = module_ && parser_islands_isl_generic(home);


    if (gen && sig.found && sig.fn && !parser_islands_isl_names_instance(home, sig.fn)) gen = false;
    keel_slice_char modifier_ = gen ? parser_islands_isl_modifier_of(home) : none;




    size_t recv = SIZE_MAX, nested = SIZE_MAX, arr = SIZE_MAX;
    bool selection = false;
    for (size_t k = 0; sig.found && k < sig.n; k++) {
        if (sig.p[k].is_type) selection = selection || parser_islands_isl_binder(home, sig.p[k].base);
        else if (sig.p[k].is_array) {
            if (arr == SIZE_MAX && parser_islands_isl_binder(home, sig.p[k].base)) arr = k;
        }
        else if (gen && recv == SIZE_MAX && parser_islands_isl_is_modifier(home, sig.p[k].base)) recv = k;
        else if (gen && nested == SIZE_MAX && parser_islands_mentions_own(home, &sig.p[k])) nested = k;
    }
    if (!sig.found && gen && argc) recv = 0;


    if (module_ && parser_islands_isl_module_named(home, "keel.slice") && token_spelled(name, "from") && argc >= 2) {
        const Local *p = parser_islands_isl_arg_local(c, args[1]);
        if (p && p->is_ref)
            parser_islands_isl_diag3(c, K_DIAG_SLICE_FROM_REF, parser_islands_isl_tok(a, args[1].first), parser_islands_isl_range_text(a, args[1]), none, none);
    }

    Text t = { .ok = true };
    parser_islands_isl_put(&t, written.ptr, written.len);
    parser_islands_isl_put_str(&t, "/");
    parser_islands_isl_put_uint(&t, argc);
    parser_islands_isl_put_str(&t, " \xe2\x86\x92 ");


    if (module_ && !redirected.len && parser_islands_isl_module_named(home, "keel.buffer") && token_spelled(name, "of") &&
        argc == 1 && k0 && k0->kind != KT_ARRAY && k0->kind != KT_NONE) {
        parser_islands_isl_diag3(c, K_DIAG_BUFFER_OF_UNKNOWN_SIZE, parser_islands_isl_tok(a, callee), written, parser_islands_isl_range_text(a, args[0]), none);
        return -1;
    }



    if (module_ && parser_islands_isl_module_named(home, "keel.arena") && token_spelled(name, "from_array") && argc == 2) {
        int t1 = parser_islands_isl_type_of(c, args[1]);
        if (t1 < 0 || parser_islands_isl_kt(c, t1)->kind != KT_ARRAY) return -1;
        Text array_form = { .ok = true };
        parser_islands_isl_put(&array_form, written.ptr, written.len);
        parser_islands_isl_put_str(&array_form, "/2 \xe2\x86\x92 ");
        parser_islands_isl_put_module_prefix(&array_form, home);
        parser_islands_isl_put_str(&array_form, "_from_array");
        if (k0 && k0->pointers == 0 && k0->lvalue) parser_islands_isl_put_str(&array_form, " &1");
        parser_islands_isl_put_str(&array_form, " dim:2");
        parser_islands_isl_emit(c, K_ISLAND_CALL, callee, &array_form);
        parser_islands_isl_roles_at_call(c, home, &sig, args, argc, callee, name);
        return parser_islands_prim_type(c, "bool");
    }



    if (gen && !redirected.len && k0 && k0->kind == KT_ARRAY && token_spelled(name, "of") &&
        parser_islands_isl_module_named(home, "keel.buffer")) {
        const char *elem = parser_islands_isl_kt_symbol(c, k0->elem);
        if (!*elem) return -1;
        if (k0->rank > 1) {
            parser_islands_isl_diag3(c, K_DIAG_FLAT_VIEW_OF_N_DIM_ARRAY, parser_islands_isl_tok(a, callee), written, parser_islands_isl_range_text(a, args[0]), k0->dims);
            return -1;
        }
        if (argc == 1 && !strncmp(elem, "const_", 6))
            parser_islands_isl_diag3(c, K_DIAG_BUFFER_OVER_CONST, parser_islands_isl_tok(a, callee), written, (keel_slice_char){ strlen(elem), (char *)elem }, none);
        if (argc != 1) return -1;
        parser_islands_isl_put_module_prefix(&t, home);
        parser_islands_isl_put_str(&t, "_");
        parser_islands_isl_put_str(&t, elem);
        parser_islands_isl_put_str(&t, "_of dim:1");
        parser_islands_isl_emit(c, K_ISLAND_CALL, callee, &t);

        int view = parser_islands_isl_kt_new(c);
        if (view < 0) return -1;
        parser_islands_isl_kt(c, view)->kind = KT_MODIFIER;
        parser_islands_isl_kt(c, view)->module = module_;
        parser_islands_isl_kt(c, view)->argc = 1;
        parser_islands_isl_kt(c, view)->arg[0] = parser_islands_kt_copy(c, k0->elem);
        char symbol[K_SYMBOL_MAX];
        Text sy = { .ok = true };
        parser_islands_isl_put_module_prefix(&sy, home);
        parser_islands_isl_put_str(&sy, "_");
        parser_islands_isl_put_str(&sy, elem);
        if (sy.ok) { memcpy(symbol, sy.s, sy.n); parser_islands_isl_kt_set_symbol(parser_islands_isl_kt(c, view), symbol, sy.n); }
        return view;
    }

    int inst = -1;
    bool direct = false;
    bool named = false;



    if (gen) {
        if (recv != SIZE_MAX || nested != SIZE_MAX || arr != SIZE_MAX) {
            size_t k = recv != SIZE_MAX ? recv : nested != SIZE_MAX ? nested : arr;
            if (k >= argc) return -1;
            Range r = args[k];
            if (parser_islands_isl_punct(a, r.first, "&") && recv != SIZE_MAX) {
                parser_islands_isl_diag3(c, K_DIAG_ADDRESS_IN_OBJECT_POSITION, parser_islands_isl_tok(a, r.first), written, parser_islands_isl_range_text(a, r), none);
                return -1;
            }
            int tk = k == 0 ? t0 : parser_islands_isl_type_of(c, r);
            const KType *ok = tk >= 0 ? parser_islands_isl_kt(c, tk) : NULL;
            bool wanted = ok && (arr != SIZE_MAX && recv == SIZE_MAX && nested == SIZE_MAX ? ok->kind == KT_ARRAY
                                                                                            : ok->kind == KT_MODIFIER);
            if (!wanted) {



                if ((ok && ok->kind != KT_NONE) || parser_islands_isl_container_shape(a, r) == SHAPE_C)
                    parser_islands_isl_diag3(c, K_DIAG_NOT_A_CONTAINER_EXPRESSION, parser_islands_isl_tok(a, r.first), written, parser_islands_isl_range_text(a, r), none);
                return -1;
            }
            if (recv != SIZE_MAX) {
                if (ok->module != module_) {
                    if (ok->module && !sig.producer)
                        parser_islands_isl_diag3(c, K_DIAG_WRONG_QUALIFIER, parser_islands_isl_tok(a, callee), written, parser_islands_isl_alias_of(a->symbols, ok->module),
                              parser_islands_isl_range_text(a, r));
                    return -1;
                }
                inst = tk;
                direct = true;



                size_t dims_open;
                if (parser_islands_kt_param_dims_paren(home, &sig.p[recv], &dims_open)) {
                    size_t dims_close = parser_islands_isl_close_paren(home, dims_open, home->tokens.len);
                    const KSymbol *rm = dims_close == SIZE_MAX ? NULL
                        : names_resolve(home->symbols, parser_islands_isl_tok(home, dims_open - 1));
                    int solved = rm ? parser_islands_kt_invert_dims(c, home, module_, rm, ok, dims_open, dims_close) : -1;
                    if (solved >= 0) inst = solved;
                }

                bool is_get = token_spelled(name, "get");
                if ((is_get || token_spelled(name, "set")) && sig.found && sig.fn) {
                    int copied = parser_islands_isl_copied_modifier_arg(c, home, &sig, is_get, inst);
                    if (copied >= 0) {

                        Text sym = { .ok = true };
                        parser_islands_isl_put_str(&sym, parser_islands_isl_kt_symbol(c, copied));
                        parser_islands_isl_diag3(c, K_DIAG_ELEMENT_COPY_IN_GET_SET, parser_islands_isl_tok(a, callee), written, parser_islands_isl_keep(c, &sym), none);
                    }
                }
            } else if (nested != SIZE_MAX) {
                inst = parser_islands_kt_find(c, tk, module_, 0);
                if (inst < 0) return -1;
            } else {

                inst = parser_islands_isl_kt_new(c);
                if (inst < 0) return -1;
                parser_islands_isl_kt(c, inst)->kind = KT_MODIFIER;
                parser_islands_isl_kt(c, inst)->module = module_;
                parser_islands_isl_kt(c, inst)->argc = 1;
                parser_islands_isl_kt(c, inst)->arg[0] = parser_islands_kt_copy(c, ok->elem);
            }
        } else if (selection) {

            Text spelled = { .ok = true };
            keel_slice_char alias = parser_islands_isl_alias_of(a->symbols, module_);
            parser_islands_isl_put(&spelled, alias.ptr, alias.len);
            parser_islands_isl_put_str(&spelled, ".");
            parser_islands_isl_put(&spelled, modifier_.ptr, modifier_.len);
            for (size_t k = 0; k < sig.n && k < argc; k++) {
                if (!sig.p[k].is_type || !parser_islands_isl_binder(home, sig.p[k].base)) continue;
                parser_islands_isl_put_str(&spelled, " ");
                parser_islands_isl_put_tokens(&spelled, a, args[k].first, args[k].end);
            }
            if (!spelled.ok) return -1;
            keel_slice_char text = { spelled.n, spelled.s };
            inst = parser_islands_isl_kt_written(c, text);
            named = true;
        } else if (sig.found && c->has_target && parser_islands_target_is_instance(a, &c->target)) {

            inst = parser_islands_isl_kt_written(c, c->target.text);
            if (inst < 0 || parser_islands_isl_kt(c, inst)->module != module_) return -1;
            named = true;
        } else {


            KSpecifier spec;
            bool target = false;
            if (callee >= 2 && parser_islands_isl_punct(a, callee - 1, "=") && parser_islands_isl_ident(a, callee - 2)) {
                const Local *l = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, callee - 2));
                if (l && parser_islands_target_is_instance(a, &l->spec)) { spec = l->spec; target = true; }
            } else if (callee >= 1 && parser_islands_isl_word(a, callee - 1, "return") && c->fn) {
                size_t s0 = c->fn->first;
                while (s0 < c->fn->name_first && (parser_islands_isl_word(a, s0, "pub") || parser_islands_isl_word(a, s0, "priv") || parser_islands_isl_word(a, s0, "inline") ||
                                                   parser_islands_isl_word(a, s0, "static") || parser_decls_token_role(parser_islands_isl_tok(a, s0)) != K_ROLE_NONE))
                    s0++;
                KLexer lexer;
                TKPpKind pp;
                KToken next = {0};
                KToken first = parser_islands_isl_enter(a, s0, &lexer, &pp);
                target = s0 < c->fn->name_first && parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) &&
                         parser_islands_target_is_instance(a, &spec);
            }
            if (!target) {
                if (sig.found) {
                    Text spelled = { .ok = true };
                    parser_islands_isl_put(&spelled, parser_islands_isl_tok(a, callee).ptr, (size_t)(parser_islands_isl_tok(a, verb).ptr + parser_islands_isl_tok(a, verb).len - parser_islands_isl_tok(a, callee).ptr));
                    parser_islands_isl_diag3(c, K_DIAG_FROM_WITHOUT_TARGET, parser_islands_isl_tok(a, callee), parser_islands_isl_keep(c, &spelled), (keel_slice_char){0},
                          (keel_slice_char){0});
                }
                return -1;
            }
            inst = parser_islands_isl_kt_written(c, spec.text);
            if (inst < 0 || parser_islands_isl_kt(c, inst)->module != module_) return -1;
            named = true;
        }
        if (inst < 0 || parser_islands_isl_kt(c, inst)->kind != KT_MODIFIER) return -1;
        {

            Text own = { .ok = true };
            if (*parser_islands_isl_kt(c, inst)->symbol) parser_islands_isl_put_str(&own, parser_islands_isl_kt(c, inst)->symbol);
            else parser_islands_module_instance_prefix(c, home, inst, &own);
            if (own.ok && own.n < K_SYMBOL_MAX) {
                own.s[own.n] = 0;
                parser_islands_isl_record_seed(c, inst, own.s, K_CLOSURE_INSTANCE, module_);
                if (proto_of) {
                    Text fn = { .ok = true };
                    parser_islands_isl_put_module_prefix(&fn, proto_home);
                    parser_islands_isl_put_str(&fn, "_");
                    parser_islands_isl_put(&fn, name.ptr, name.len);
                    parser_islands_isl_put_str(&fn, "_");
                    parser_islands_isl_put(&fn, own.s, own.n);
                    if (fn.ok && fn.n < K_SYMBOL_MAX) {
                        fn.s[fn.n] = 0;




                        const KSymbol *fs = names_resolve(a->symbols, name);
                        const KModule *proto_module = fs && fs->origin ? fs->origin : parser_islands_ast_module(c, proto_home);
                        if (module_ && proto_module)
                            parser_islands_isl_record_protocol_seed_plain(c, fn.s, proto_module, module_, own.s, own.n, name);
                    }
                }
            }
        }
        if (proto_of) {


            Text own = { .ok = true };
            if (direct ? (parser_islands_isl_put_str(&own, parser_islands_isl_kt(c, inst)->symbol), !*parser_islands_isl_kt(c, inst)->symbol)
                       : !parser_islands_module_instance_prefix(c, home, inst, &own)) return -1;
            parser_islands_isl_put_module_prefix(&t, proto_home);
            parser_islands_isl_put_str(&t, "_");
            parser_islands_isl_put(&t, name.ptr, name.len);
            if (fsig.overloaded && argc > 1) parser_islands_isl_put_uint(&t, argc - 1);
            parser_islands_isl_put_str(&t, "_");
            parser_islands_isl_put(&t, own.s, own.n);
        } else if (direct) {
            if (!*parser_islands_isl_kt(c, inst)->symbol) return -1;
            parser_islands_isl_put_str(&t, parser_islands_isl_kt(c, inst)->symbol);
        } else if (named && *parser_islands_isl_kt(c, inst)->symbol) {




            parser_islands_isl_put_str(&t, parser_islands_isl_kt(c, inst)->symbol);
        } else if (!parser_islands_module_instance_prefix(c, home, inst, &t)) {
            return -1;
        }

        const char *cause = NULL;
        if (!proto_of && sig.found && !c->quiet && !parser_islands_isl_verb_available(c, home, sig.fn, inst, &cause)) {
            Text spelled = { .ok = true };
            parser_islands_isl_put(&spelled, parser_islands_isl_tok(a, callee).ptr, (size_t)(parser_islands_isl_tok(a, verb).ptr + parser_islands_isl_tok(a, verb).len - parser_islands_isl_tok(a, callee).ptr));
            Text where = { .ok = true }, why = { .ok = true };
            parser_islands_isl_put_str(&where, parser_islands_isl_kt(c, inst)->symbol);
            parser_islands_isl_put_str(&why, cause);
            parser_islands_isl_diag3(c, K_DIAG_VERB_NOT_IN_INSTANCE, parser_islands_isl_tok(a, callee), parser_islands_isl_keep(c, &spelled), parser_islands_isl_keep(c, &where), parser_islands_isl_keep(c, &why));
        }
    } else if (proto_of) {

        if (!k0 || !*k0->symbol) return -1;
        parser_islands_isl_put_module_prefix(&t, proto_home);
        parser_islands_isl_put_str(&t, "_");
        parser_islands_isl_put(&t, name.ptr, name.len);
        if (fsig.overloaded && argc > 1) parser_islands_isl_put_uint(&t, argc - 1);
        parser_islands_isl_put_str(&t, "_");
        parser_islands_isl_put_str(&t, k0->symbol);




        {
            const KModule *concrete_module = module_ ? module_ : parser_islands_ast_module(c, home);




            const KSymbol *fs = names_resolve(a->symbols, name);
            const KModule *proto_module = fs && fs->origin ? fs->origin : parser_islands_ast_module(c, proto_home);
            if (concrete_module && proto_module) {
                Text fn = { .ok = true };
                parser_islands_isl_put_module_prefix(&fn, proto_home);
                parser_islands_isl_put_str(&fn, "_");
                parser_islands_isl_put(&fn, name.ptr, name.len);
                if (fsig.overloaded && argc > 1) parser_islands_isl_put_uint(&fn, argc - 1);
                parser_islands_isl_put_str(&fn, "_");
                parser_islands_isl_put_str(&fn, k0->symbol);
                if (fn.ok && fn.n < K_SYMBOL_MAX) {
                    fn.s[fn.n] = 0;
                    parser_islands_isl_record_protocol_seed_plain(c, fn.s, proto_module, concrete_module,
                                                    k0->symbol, strlen(k0->symbol), name);
                }
            }
        }
    } else {
        parser_islands_isl_put_module_prefix(&t, home);
    }
    if (!proto_of) {
        parser_islands_isl_put_str(&t, "_");
        parser_islands_isl_put(&t, declared.ptr, declared.len);
        if (sig.found) {
            const KType *ki = inst >= 0 ? parser_islands_isl_kt(c, inst) : NULL;
            if (sig.rank_binder >= 0 && (!ki || !parser_islands_isl_put_verb_suffix(c, ki, &sig, argc, &t))) return -1;
            if (sig.rank_binder < 0 && sig.overloaded && argc > 1) parser_islands_isl_put_uint(&t, argc - 1);
        }
    }



    if (proto_of) parser_islands_isl_roles_at_call(c, proto_home, &fsig, args, argc, callee, name);
    else parser_islands_isl_roles_at_call(c, home, &sig, args, argc, callee, name);



    if (inst >= 0 && sig.found && !proto_of && parser_islands_isl_kt(c, inst)->kind == KT_MODIFIER) {
        const KAstNode *mn = parser_islands_isl_module_node(home);
        size_t bi = 0;
        for (size_t j = mn->tags_first; j < mn->tags_end; j++) {
            if (!parser_islands_isl_ident(home, j)) continue;
            for (size_t k = 0; k < argc && k < sig.n; k++) {
                if (!k_symtab_same_name(sig.p[k].base, parser_islands_isl_tok(home, j)) || sig.p[k].pointer) continue;
                if (args[k].end != args[k].first + 1 || !parser_islands_isl_ident(a, args[k].first) || (int)bi >= parser_islands_isl_kt(c, inst)->argc) continue;
                const KType *set = parser_islands_isl_kt(c, parser_islands_isl_kt(c, inst)->arg[bi]);
                const KAst *where = set->module && parser_islands_isl_ast_of(c, set->module) ? parser_islands_isl_ast_of(c, set->module) : a;
                KTagsDecl tags_;
                if (!parser_islands_isl_tags_decl(where, set->name, &tags_)) continue;
                bool in = false;
                for (size_t m = 0; m < tags_.item_count; m++) if (k_symtab_same_name(tags_.items[m], parser_islands_isl_tok(a, args[k].first))) in = true;
                if (!in && parser_islands_isl_tag_of_some_set(a, parser_islands_isl_tok(a, args[k].first)))
                    parser_islands_isl_diag3(c, K_DIAG_TAG_FROM_OTHER_SET, parser_islands_isl_tok(a, args[k].first), parser_islands_isl_tok(a, args[k].first), set->name,
                          (keel_slice_char){0});
            }
            bi++;
        }
    }


    for (size_t k = 0; sig.found && k < argc && k < sig.n; k++) {
        if (sig.p[k].is_type) {
            if (!parser_islands_isl_binder(home, sig.p[k].base)) {
                if (parser_islands_erased_type_arg_foreign(c, args[k])) {
                    parser_islands_isl_diag3(c, K_DIAG_TYPE_ARG_FOREIGN, parser_islands_isl_tok(a, args[k].first), parser_islands_isl_range_text(a, args[k]), none, none);
                    return -1;
                }
                parser_islands_isl_put_str(&t, " type:"); parser_islands_isl_put_uint(&t, k + 1);
            }
            continue;
        }
        int tk = k == 0 ? t0 : parser_islands_isl_type_of(c, args[k]);
        const KType *ak = tk >= 0 ? parser_islands_isl_kt(c, tk) : NULL;
        if (sig.p[k].is_array) {
            if (ak && ak->kind == KT_ARRAY) { parser_islands_isl_put_str(&t, " dim:"); parser_islands_isl_put_uint(&t, k + 1); }
            parser_islands_check_array_argument(c, home, &sig.p[k], args[k], ak);
            continue;
        }


        if (sig.p[k].is_fnptr) continue;




        bool wants_pointer = sig.p[k].pointer;
        if (proto_of && k == 0 && k0 && *k0->symbol && k0->kind != KT_ARRAY) {
            KSpecifier cs = { .kind = K_SPEC_NAMED_TYPE, .type_name = k0->name };
            wants_pointer = parser_islands_isl_spec_byref(a, &cs);
        }
        if (wants_pointer && ak && ak->pointers == 0 && ak->lvalue) { parser_islands_isl_put_str(&t, " &"); parser_islands_isl_put_uint(&t, k + 1); }


        else if (!wants_pointer && ak && ak->pointers > 0 && ak->kind != KT_ARRAY &&
                 args[k].end == args[k].first + 1 && parser_islands_isl_ident(a, args[k].first)) { parser_islands_isl_put_str(&t, " *"); parser_islands_isl_put_uint(&t, k + 1); }
    }
    parser_islands_isl_emit(c, K_ISLAND_CALL, callee, &t);
    if (proto_of && !parser_islands_isl_returns_associated(proto_home, fsig.fn))
        return parser_islands_isl_ret_type(c, proto_home, fsig.fn, -1);
    return sig.found && sig.fn ? parser_islands_isl_ret_type(c, home, sig.fn, inst) : -1;
}


static bool parser_islands_isl_call_at(Ctx *c, size_t i) {
    parser_islands_Callee ce;
    parser_islands_isl_resolution_begin(c);
    bool is = parser_islands_callee_at(c, i, &ce);
    if (is) parser_islands_call_core(c, i, ce.verb, ce.open, ce.module);
    parser_islands_isl_resolution_end(c);

    size_t close = is ? parser_islands_isl_close_paren(c->ast, ce.open, c->ast->tokens.len) : SIZE_MAX;
    if (close != SIZE_MAX) parser_islands_path_groups(c, i, close + 1);
    return is;
}


static bool parser_islands_tag_value(const KAst *a, keel_slice_char name, Text *t) {
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_TAGS) continue;
        size_t j = n->name_end;
        if (!parser_islands_isl_punct(a, j, "[")) continue;
        for (bool item = true; j < n->end && !parser_islands_isl_punct(a, j, "]"); j++) {
            if (parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, ",")) item = true;
            else if (item && parser_islands_isl_ident(a, j)) {
                item = false;
                if (!k_symtab_same_name(parser_islands_isl_tok(a, j), name)) continue;
                parser_islands_isl_put_module_prefix(t, a);
                parser_islands_isl_put_str(t, "_");
                parser_islands_isl_put_glued(t, a, n->name_first, n->name_end);
                parser_islands_isl_put_str(t, "_");
                parser_islands_isl_put(t, name.ptr, name.len);
                return true;
            }
        }
    }
    return false;
}


static bool parser_islands_isl_tag_of_some_set(const KAst *where, keel_slice_char name) {
    Text scratch = { .ok = true };
    return parser_islands_tag_value(where, name, &scratch);
}






static bool parser_islands_isl_tag_qualified(Ctx *c, size_t i) {
    KAst *a = c->ast;
    KToken set = parser_islands_isl_tok(a, i), item = parser_islands_isl_tok(a, i + 2);
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *n = parser_islands_isl_node_at(a, k);
        if (n->kind != K_AST_TAGS || n->name_first + 1 != n->name_end || !k_symtab_same_name(parser_islands_isl_tok(a, n->name_first), set)) continue;
        Text t = { .ok = true };
        parser_islands_isl_put_glued(&t, a, i, i + 3);
        parser_islands_isl_put_str(&t, " \xe2\x86\x92 ");
        if (!parser_islands_tag_value(a, item, &t)) return false;
        parser_islands_isl_emit(c, K_ISLAND_NAME, i, &t);
        return true;
    }
    const KSymbol *s = a->symbols ? names_resolve(a->symbols, set) : NULL;
    if (s && s->kind == K_SYM_TAGS && s->origin && s->origin->ast && parser_islands_tags_has_item(s->origin->ast, set, item)) {
        char sym[K_DETAIL_MAX];
        size_t n = names_mangle(s, (keel_slice_char){ sizeof sym, sym });
        if (n > sizeof sym) return false;
        Text t = { .ok = true };
        parser_islands_isl_put_glued(&t, a, i, i + 3);
        parser_islands_isl_put_str(&t, " \xe2\x86\x92 ");
        parser_islands_isl_put(&t, sym, n);
        parser_islands_isl_put_str(&t, "_");
        parser_islands_isl_put(&t, item.ptr, item.len);
        parser_islands_isl_emit(c, K_ISLAND_NAME, i, &t);
        return true;
    }
    return false;
}

static void parser_islands_isl_name_island(Ctx *c, size_t i) {
    KAst *a = c->ast;
    KToken name = parser_islands_isl_tok(a, i);
    const Local *l = parser_islands_isl_find_local(c, name);
    if (l && !l->global) return;
    Text t = { .ok = true };
    parser_islands_isl_put(&t, name.ptr, name.len);
    parser_islands_isl_put_str(&t, " \xe2\x86\x92 ");
    const KSymbol *s = names_resolve(a->symbols, name);
    if (s && (s->kind == K_SYM_CONSTANT || s->kind == K_SYM_VARIABLE || s->kind == K_SYM_FUNCTION) && s->origin) {
        if (c->check_draft_uses && !c->quiet && s->kind == K_SYM_FUNCTION &&
            parser_islands_draft_only_name(s->origin->ast ? s->origin->ast : a, name, false)) {
            parser_islands_draft_use(c, name, name);
            return;
        }
        char sym[K_DETAIL_MAX];
        size_t n = names_mangle(s, (keel_slice_char){ sizeof sym, sym });
        if (n > sizeof sym) return;
        parser_islands_isl_put(&t, sym, n);
    } else if (!parser_islands_tag_value(a, name, &t)) {
        return;
    }
    parser_islands_isl_emit(c, K_ISLAND_NAME, i, &t);
}


static bool parser_islands_tags_has_item(const KAst *where, keel_slice_char set, keel_slice_char item) {
    for (size_t i = 0; i < where->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(where, i);
        if (n->kind != K_AST_TAGS || n->name_first + 1 != n->name_end || !k_symtab_same_name(parser_islands_isl_tok(where, n->name_first), set)) continue;
        size_t j = n->name_end;
        if (!parser_islands_isl_punct(where, j, "[")) continue;
        for (bool first = true; j < n->end && !parser_islands_isl_punct(where, j, "]"); j++) {
            if (parser_islands_isl_punct(where, j, "[") || parser_islands_isl_punct(where, j, ",")) first = true;
            else if (first && parser_islands_isl_ident(where, j)) {
                first = false;
                if (k_symtab_same_name(parser_islands_isl_tok(where, j), item)) return true;
            }
        }
    }
    return false;
}






static size_t parser_islands_isl_own_qualified_name(Ctx *c, size_t i) {
    KAst *a = c->ast;
    const KAstNode *mod = parser_islands_isl_module_node(a);
    if (!mod || mod->name_first >= mod->name_end || !parser_islands_isl_ident(a, i)) return 0;
    if (i > 0 && (parser_islands_isl_punct(a, i - 1, ".") || parser_islands_isl_punct(a, i - 1, "->"))) return 0;
    size_t q = mod->name_end - mod->name_first;
    for (size_t k = 0; k < q; k++)
        if (!k_symtab_same_name(parser_islands_isl_tok(a, i + k), parser_islands_isl_tok(a, mod->name_first + k))) return 0;
    if (!parser_islands_isl_punct(a, i + q, ".") || !parser_islands_isl_ident(a, i + q + 1)) return 0;
    const Local *l = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, i));
    if (l && !l->global) return 0;
    KToken member = parser_islands_isl_tok(a, i + q + 1);
    bool declared = false;
    for (size_t k = 0; k < a->nodes.len && !declared; k++) {
        const KAstNode *d = parser_islands_isl_node_at(a, k);
        declared = (d->kind == K_AST_FUNCTION || d->kind == K_AST_VARIABLE || d->kind == K_AST_CONSTEXPR) &&
                   d->name_first < d->name_end && k_symtab_same_name(parser_islands_isl_tok(a, d->name_first), member);
    }
    const KSymbol *s = declared ? names_resolve(a->symbols, member) : NULL;
    if (!s || !s->origin || (s->kind != K_SYM_FUNCTION && s->kind != K_SYM_VARIABLE && s->kind != K_SYM_CONSTANT)) return 0;
    char sym[K_DETAIL_MAX];
    size_t n = names_mangle(s, (keel_slice_char){ sizeof sym, sym });
    if (n > sizeof sym) return 0;
    Text t = { .ok = true };
    parser_islands_isl_put_glued(&t, a, i, i + q + 2);
    parser_islands_isl_put_str(&t, " \xe2\x86\x92 ");
    parser_islands_isl_put(&t, sym, n);
    parser_islands_isl_emit(c, K_ISLAND_NAME, i, &t);
    return q + 1;
}








static size_t parser_islands_isl_qualified_name(Ctx *c, size_t i, size_t qlen, const KModule *module_) {
    KAst *a = c->ast;
    size_t dot = i + qlen;
    KToken member = parser_islands_isl_tok(a, dot + 1);
    Text t = { .ok = true };
    size_t end = dot + 2;
    const KSymbol *found = NULL;
    for (size_t k = 0; k < module_->symbol_count && !found; k++)
        if (k_symtab_same_name(module_->symbols[k].name, member)) found = &module_->symbols[k];

    if (found && found->kind == K_SYM_TAGS && module_->ast && parser_islands_isl_punct(a, end, ".") && parser_islands_isl_ident(a, end + 1) &&
        parser_islands_tags_has_item(module_->ast, member, parser_islands_isl_tok(a, end + 1)))
        end += 2;
    parser_islands_isl_put_glued(&t, a, i, end);
    parser_islands_isl_put_str(&t, " \xe2\x86\x92 ");
    if (found) {
        if (c->check_draft_uses && !c->quiet && found->kind == K_SYM_FUNCTION && module_->ast &&
            parser_islands_draft_only_name(module_->ast, member, true)) {
            parser_islands_draft_use(c, parser_islands_isl_tok(a, i), parser_islands_isl_range_text(a, (Range){i, end}));
            return qlen + 1;
        }
        char sym[K_DETAIL_MAX];
        size_t n = names_mangle(found, (keel_slice_char){ sizeof sym, sym });
        if (n > sizeof sym) return qlen + 1;
        parser_islands_isl_put(&t, sym, n);
        if (end == dot + 4) {
            parser_islands_isl_put_str(&t, "_");
            KToken item = parser_islands_isl_tok(a, dot + 3);
            parser_islands_isl_put(&t, item.ptr, item.len);
        }
    } else if (module_->ast) {
        for (size_t k = 0; k < module_->ast->nodes.len; k++) {
            const KAstNode *decl = parser_islands_isl_node_at(module_->ast, k);
            if (!decl->is_public && decl->kind != K_AST_IMPORT && decl->name_first < decl->name_end &&
                k_symtab_same_name(parser_islands_isl_tok(module_->ast, decl->name_first), member))
                return qlen + 1;
        }


        if (parser_islands_isl_tag_of_some_set(module_->ast, member)) {
            Text written = { .ok = true };
            parser_islands_isl_put_glued(&written, a, i, dot + 2);
            parser_islands_isl_diag3(c, K_DIAG_ENUM_CONSTANT_WITHOUT_TYPE, parser_islands_isl_tok(a, i), parser_islands_isl_keep(c, &written), member, (keel_slice_char){0});
            return qlen + 1;
        }
        parser_islands_isl_put_module_prefix(&t, module_->ast);
        parser_islands_isl_put_str(&t, "_");
        parser_islands_isl_put(&t, member.ptr, member.len);
    } else {
        return qlen + 1;
    }
    parser_islands_isl_emit(c, K_ISLAND_NAME, i, &t);
    return end - i - 1;
}



static bool parser_islands_isl_is_arena(const KAst *a, const KSpecifier *spec) {
    if (spec->kind != K_SPEC_NAMED_TYPE) return false;
    const KSymbol *s = names_resolve(a->symbols, spec->type_name);
    return s && s->kind == K_SYM_TYPE && s->origin &&
           k_symtab_same_name(s->origin->name, diag_text("keel.arena")) &&
           k_symtab_same_name(s->name, diag_text("arena"));
}






static void parser_islands_isl_note_shadow(Ctx *c, KToken name) {
    KAst *a = c->ast;
    for (size_t k = 0; k < c->later_count; k++) {
        if (c->depth <= c->later[k].depth || c->later[k].shadow.len) continue;
        for (size_t j = c->later[k].body_first; j < c->later[k].body_end; j++)
            if (parser_islands_isl_ident(a, j) && k_symtab_same_name(parser_islands_isl_tok(a, j), name)) {
                c->later[k].shadow = name;
                c->later[k].shadow_depth = c->depth;
                break;
            }
    }
}


static bool parser_islands_isl_binder_of(const KAst *a, const KAstNode *fn, KToken name) {
    size_t end = fn->body_first != SIZE_MAX ? fn->body_first : fn->end;
    for (size_t j = fn->name_end; j + 3 < end; j++)
        if (parser_islands_isl_punct(a, j, "[") && parser_islands_isl_word(a, j + 1, "size_t") && k_symtab_same_name(parser_islands_isl_tok(a, j + 2), name) && parser_islands_isl_punct(a, j + 3, "]"))
            return true;
    return false;
}



static bool parser_islands_isl_c_declares(const KAst *a, size_t i, size_t from) {
    if (!(parser_islands_isl_punct(a, i + 1, "=") || parser_islands_isl_punct(a, i + 1, ";") || parser_islands_isl_punct(a, i + 1, ",") || parser_islands_isl_punct(a, i + 1, "["))) return false;
    size_t j = i, types = 0;
    while (j > from && j + 6 > i) {
        size_t p = j - 1;
        if (parser_islands_isl_punct(a, p, ";") || parser_islands_isl_punct(a, p, "{") || parser_islands_isl_punct(a, p, "}")) return types > 0;
        if (parser_islands_isl_punct(a, p, "*")) { j = p; continue; }
        if (parser_islands_isl_word(a, p, "return") || parser_islands_isl_word(a, p, "goto") || parser_islands_isl_word(a, p, "case") || parser_islands_isl_word(a, p, "else") ||
            parser_islands_isl_word(a, p, "do") || parser_islands_isl_word(a, p, "sizeof") || parser_islands_isl_word(a, p, "defer"))
            return false;
        if (parser_islands_isl_ident(a, p) || token_is_c_word(parser_islands_isl_tok(a, p))) { types++; j = p; continue; }
        return false;
    }
    return false;
}




static bool parser_islands_isl_c_param_declares(const KAst *a, size_t i, size_t from) {
    if (!parser_islands_isl_ident(a, i)) return false;
    if (!(parser_islands_isl_punct(a, i + 1, ",") || parser_islands_isl_punct(a, i + 1, ")") || parser_islands_isl_punct(a, i + 1, "["))) return false;
    size_t j = i, types = 0;
    while (j > from && j + 6 > i) {
        size_t p = j - 1;
        if (parser_islands_isl_punct(a, p, "(") || parser_islands_isl_punct(a, p, ",")) return types > 0;
        if (parser_islands_isl_punct(a, p, "*")) { j = p; continue; }
        if (parser_islands_isl_ident(a, p) || token_is_c_word(parser_islands_isl_tok(a, p))) { types++; j = p; continue; }
        return false;
    }
    return false;
}

static size_t parser_islands_isl_declaration(Ctx *c, size_t i, const KSpecifier *spec, KLexer *lexer, KToken next,
                          bool signature, bool declarators) {
    KAst *a = c->ast;
    parser_islands_isl_check_arguments(c, spec, parser_islands_isl_tok(a, i));
    size_t end = parser_islands_isl_index_at(a, i, spec->text.ptr + spec->text.len);

    bool primitive = spec->kind == K_SPEC_NAMED_TYPE && names_primitive(spec->type_name);
    if (!primitive) {
        char sym[K_DETAIL_MAX];
        size_t n = SIZE_MAX;
        if (c->inst_mode) {

            parser_islands_isl_resolution_begin(c);
            int t = parser_islands_isl_kt_from_home(c, a, spec->text, 0);
            const char *ks = parser_islands_isl_kt_symbol(c, t);
            size_t kl = strlen(ks);


            bool c_type = t >= 0 && (parser_islands_isl_kt(c, t)->kind == KT_PRIM || (!parser_islands_isl_kt(c, t)->module && parser_islands_isl_kt(c, t)->kind != KT_MODIFIER));
            if (kl && kl < sizeof sym && !c_type) { memcpy(sym, ks, kl); n = kl; }
            parser_islands_isl_resolution_end(c);
        } else if (spec->kind == K_SPEC_MODIFIER) n = instances_spec_symbol(spec->text, a->symbols, sym, sizeof sym);
        else {
            const KSymbol *s = names_resolve(a->symbols, spec->type_name);
            if (s && s->origin) n = names_mangle(s, (keel_slice_char){ sizeof sym, sym });
        }
        if (n <= sizeof sym) {
            Text t = { .ok = true };
            parser_islands_isl_put_tokens(&t, a, i, end);
            parser_islands_isl_put_str(&t, " \xe2\x86\x92 ");
            parser_islands_isl_put(&t, sym, n);
            parser_islands_isl_emit(c, K_ISLAND_TYPE, i, &t);
        }
    }

    if (!declarators) return end - 1;

    bool external = i > 0 && parser_islands_isl_word(a, i - 1, "extern");
    TKPpKind pp;
    for (KToken d = next; d.len; ) {
        KDeclarator decl;
        KToken after;
        if (!(token_is_punct(d, "*") || token_is_punct(d, "(") || token_is_ident(d))) break;
        if (!parser_declarator_scan(lexer, d, &decl, &after, &pp) || !decl.name.len) break;
        if (decl.has_function_suffix && !decl.parenthesized) break;
        size_t at = parser_islands_isl_index_at(a, i, decl.name.ptr);
        if (!signature && c->depth > 0) parser_islands_isl_check_name(c, decl.name, false, false);
        if (!signature) parser_islands_isl_note_shadow(c, decl.name);
        parser_islands_isl_add_local(c, (Local){ .name = decl.name, .spec = *spec, .decl_at = at,
                              .pointers = decl.pointer_depth + (decl.has_array_suffix ? 1 : 0),
                              .c_rank = decl.has_array_suffix && !decl.parenthesized
                                  ? parser_islands_isl_rank_of(decl.name.ptr + decl.name.len, after.len ? after.ptr : decl.name.ptr + decl.name.len) : 0 });

        bool initialized = token_is_punct(after, "=");
        if (!signature && !external && !initialized && decl.pointer_depth == 0 &&
            !decl.parenthesized && parser_islands_isl_is_arena(a, spec) &&
            (token_is_punct(after, ",") || token_is_punct(after, ";"))) {
            Text t = { .ok = true };
            parser_islands_isl_put(&t, decl.name.ptr, decl.name.len);
            parser_islands_isl_emit(c, K_ISLAND_IMPLICIT_INIT, at, &t);
        }
        if (initialized) {
            static const char *const stops[] = { ",", ";" };
            size_t which;
            if (!c->has_target) { c->has_target = true; c->target = *spec; }
            KToken value = lexer_next(lexer, &pp);
            parser_scan_opaque_until(lexer, value, stops, 2, &which, &after, &pp);
        }

        size_t before = i;
        while (before > 0 && (parser_islands_isl_word(a, before - 1, "const") || parser_islands_isl_word(a, before - 1, "volatile"))) before--;
        bool binder = before > 0 && (parser_islands_isl_punct(a, before - 1, "(") || parser_islands_isl_punct(a, before - 1, ","));
        if (signature || binder || !token_is_punct(after, ",")) break;
        d = lexer_next(lexer, &pp);
    }
    return end - 1;
}







static bool parser_islands_isl_proto_param(Ctx *c, size_t i, size_t *next) {
    KAst *a = c->ast;
    const KAstNode *fn = c->fn;
    if (!fn || fn->kind != K_AST_FUNCTION) return false;
    Param p[K_PARAMS_MAX];
    size_t np = parser_islands_isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX || !np || !p[0].is_protocol) return false;
    size_t base = p[0].lead;


    bool alias = base + 3 == p[0].end && parser_islands_isl_ident(a, base + 1) && parser_islands_isl_ident(a, base + 2);
    bool bare = base + 2 == p[0].end && parser_islands_isl_ident(a, base + 1);
    if (!alias && !bare) return false;
    size_t name_at = alias ? base + 2 : base + 1;
    KToken binder = alias ? parser_islands_isl_tok(a, base + 1) : (KToken){0};
    if (i == base) {
        Local l = { .name = parser_islands_isl_tok(a, name_at), .decl_at = name_at, .depth = c->depth };
        if (c->proto_array) {

            l.rank = 1;
            l.pointers = 1;
            l.element = (keel_slice_char){ strlen(c->inst_types[1].symbol), c->inst_types[1].symbol };
            l.dims = diag_text("[size_t N]");
            Text d = { .ok = true };
            parser_islands_isl_put(&d, l.name.ptr, l.name.len);
            parser_islands_isl_put_str(&d, " [size_t N]");
            parser_islands_isl_emit(c, K_ISLAND_ARRAY, name_at, &d);
        } else {
            if (alias) l.spec = (KSpecifier){ .kind = K_SPEC_MODIFIER, .modifier_name = binder, .text = binder };
            l.proto_param = true;
            l.pointers = c->proto_byref ? 1 : 0;
        }
        parser_islands_isl_add_local(c, l);
        *next = name_at + 1;
        return true;
    }
    if (alias && i < fn->name_first && k_symtab_same_name(parser_islands_isl_tok(a, i), binder) && parser_islands_isl_punct(a, i + 1, ".") && parser_islands_isl_ident(a, i + 2)) {
        KProtocolDecl pd;
        if (!parser_islands_isl_protocol_decl(c, a, p[0].base, &pd, 0)) return false;
        const KProtocolVerb *v = parser_islands_isl_verb_for_return(a, fn, &pd);
        if (!v) return false;
        Sig vs = parser_islands_isl_find_verb(c->proto_own, v->name, v->arity);
        if (!vs.found) return false;
        parser_islands_isl_resolution_begin(c);
        int t = parser_islands_isl_ret_type(c, c->proto_own, vs.fn, 0);
        const char *sym = parser_islands_isl_kt_symbol(c, t);
        Text d = { .ok = true };
        parser_islands_isl_put_glued(&d, a, i, i + 3);
        parser_islands_isl_put_str(&d, " \xe2\x86\x92 ");
        parser_islands_isl_put_str(&d, sym);
        if (*sym) parser_islands_isl_emit(c, K_ISLAND_TYPE, i, &d);
        parser_islands_isl_resolution_end(c);
        *next = i + 3;
        return true;
    }
    return false;
}

static KLexeme parser_islands_isl_lexeme_at(const KAst *a, size_t i) { return *keel_buffer_KLexeme_ptr(&a->tokens, i); }



static void parser_islands_isl_put_range(Text *t, const KAst *a, size_t first, size_t end) {
    for (size_t j = first; j < end; j++) {
        if (j > first) {
            bool tight = parser_islands_isl_punct(a, j, ".") || parser_islands_isl_punct(a, j - 1, ".") || parser_islands_isl_punct(a, j, "..") || parser_islands_isl_punct(a, j - 1, "..") ||
                         parser_islands_isl_punct(a, j, "->") || parser_islands_isl_punct(a, j - 1, "->") || parser_islands_isl_punct(a, j, ",") || parser_islands_isl_punct(a, j - 1, "(") ||
                         parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j - 1, "[") || parser_islands_isl_punct(a, j, "]") ||
                         parser_islands_isl_punct(a, j - 1, "*") || parser_islands_isl_punct(a, j - 1, "&");
            if (!tight) parser_islands_isl_put_str(t, " ");
            else if (parser_islands_isl_punct(a, j - 1, ",")) parser_islands_isl_put_str(t, " ");
        }
        parser_islands_isl_put(t, parser_islands_isl_tok(a, j).ptr, parser_islands_isl_tok(a, j).len);
    }
}











static size_t parser_islands_isl_enclosing_brace(const KAst *a, size_t from, size_t i) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_BRACE);
    size_t stack[K_BRACE_STACK_MAX];
    int top = 0;
    for (size_t j = from; j < i; j++) {
        KLexeme l = parser_islands_isl_lexeme_at(a, j);
        int before = gd.depth;
        group_depth_feed(&gd, l.token, l.pp_kind);




        while (gd.depth > before && top < K_BRACE_STACK_MAX) { stack[top++] = j; before++; }
        while (gd.depth < before && top > 0) { top--; before--; }
    }
    return top > 0 ? stack[top - 1] : SIZE_MAX;
}



static const char *parser_islands_isl_control_before(const KAst *a, size_t from, size_t j) {
    if (j <= from) return NULL;
    if (parser_islands_isl_word(a, j - 1, "else")) return "else";
    if (parser_islands_isl_word(a, j - 1, "do")) return "do";
    if (!parser_islands_isl_punct(a, j - 1, ")")) return NULL;
    size_t depth = 0;
    for (size_t k = j - 1; k-- > from; ) {
        if (parser_islands_isl_punct(a, k, ")")) depth++;
        else if (parser_islands_isl_punct(a, k, "(")) {
            if (depth) { depth--; continue; }
            static const char *const words[] = { "if", "while", "for", "switch" };
            for (size_t w = 0; w < 4; w++) if (k > from && parser_islands_isl_word(a, k - 1, words[w])) return words[w];
            return NULL;
        }
    }
    return NULL;
}






static int parser_islands_c_pointers(const KAst *a, size_t i) {
    int n = parser_islands_isl_punct(a, i + 1, "[") ? 1 : 0;
    for (size_t p = i; p > 0 && parser_islands_isl_punct(a, p - 1, "*"); p--) n++;
    return n;
}

static void parser_islands_defer_island(Ctx *c, const KAstNode *n, size_t at) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    const char *ctl = parser_islands_isl_control_before(a, n->first, at);
    if (ctl) parser_islands_isl_diag3(c, K_DIAG_DEFER_WITHOUT_BRACES, parser_islands_isl_tok(a, at), diag_text(ctl), none, none);
    size_t brace = parser_islands_isl_enclosing_brace(a, n->first, at);
    const char *block = brace != SIZE_MAX ? parser_islands_isl_control_before(a, n->first, brace) : NULL;
    if (block && (!strcmp(block, "if") || !strcmp(block, "else") || !strcmp(block, "switch")))
        parser_islands_isl_diag3(c, K_DIAG_DEFER_IN_CONTROL_BLOCK, parser_islands_isl_tok(a, at), diag_text(block), none, none);
    Text d = { .ok = true };
    if (parser_islands_isl_punct(a, at + 1, "[")) {
        size_t close = parser_islands_isl_close_bracket(a, at + 1, n->end);
        if (close == SIZE_MAX) return;
        if (parser_islands_isl_word(a, at + 2, "later") && close > at + 3)
            parser_islands_isl_diag3(c, K_DIAG_LATER_WITH_CAPTURE, parser_islands_isl_tok(a, at + 3), parser_islands_isl_range_text(a, (Range){ at + 3, close }), none, none);


        if (parser_islands_isl_word(a, at + 2, "now"))
            for (size_t j = at + 3, st = at + 3, depth = 0; j <= close; j++) {
                if (j < close && (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "["))) depth++;
                else if (j < close && (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]"))) depth--;
                else if (j == close || (!depth && parser_islands_isl_punct(a, j, ","))) {
                    if (j > st && !parser_islands_isl_ident(a, j - 1)) {
                        size_t nm = j - 1;
                        while (nm > st && !parser_islands_isl_ident(a, nm)) nm--;
                        parser_islands_isl_diag3(c, K_DIAG_HIDDEN_DECLARATOR, parser_islands_isl_tok(a, nm), parser_islands_isl_tok(a, nm), none, none);
                    }
                    st = j + 1;
                }
            }
        parser_islands_isl_put_range(&d, a, at + 2, close);
    } else {
        parser_islands_isl_put_str(&d, "later");
    }
    parser_islands_isl_emit(c, K_ISLAND_DEFER, at, &d);
    bool later_ = !parser_islands_isl_punct(a, at + 1, "[") || parser_islands_isl_word(a, at + 2, "later");
    if (later_ && c->later_count < sizeof c->later / sizeof *c->later) {
        size_t first = parser_islands_isl_punct(a, at + 1, "[") ? parser_islands_isl_close_bracket(a, at + 1, n->end) + 1 : at + 1;
        size_t end = first;
        for (size_t depth = 0; end < n->end; end++) {
            if (parser_islands_isl_punct(a, end, "{") || parser_islands_isl_punct(a, end, "(")) depth++;
            else if (parser_islands_isl_punct(a, end, "}") || parser_islands_isl_punct(a, end, ")")) { if (--depth == 0 && parser_islands_isl_punct(a, end, "}")) break; }
            else if (!depth && parser_islands_isl_punct(a, end, ";")) break;
        }
        c->later[c->later_count++] = (__typeof__(c->later[0])){ .at = at, .body_first = first, .body_end = end,
                                                                .depth = c->depth };
    }
}


static const KAst *parser_islands_protocols_ast(const Ctx *c) {
    const KModule *m = parser_islands_isl_module_by_name(c->ast->symbols, "keel");
    return m && m->ast ? m->ast : NULL;
}




static bool parser_islands_meets(Ctx *c, Range r, const char *proto, Text *missing) {
    int t = parser_islands_isl_type_of(c, r);
    if (t < 0) return true;
    const KType *k = parser_islands_isl_kt(c, t);
    if (k->kind != KT_MODIFIER && k->kind != KT_NAMED && k->kind != KT_ARRAY) return true;
    const KAst *pa = parser_islands_protocols_ast(c);
    KProtocolDecl pd;
    if (!pa || !parser_islands_isl_protocol_decl(c, pa, diag_text(proto), &pd, 0)) return true;
    const KAst *own;
    if (k->kind == KT_ARRAY) {

        const KModule *am = parser_islands_isl_module_by_name(c->ast->symbols, "keel.array");
        own = am && am->ast ? am->ast : NULL;
        if (!own) { parser_islands_isl_put_str(missing, "its verbs"); return false; }
        return parser_islands_isl_satisfies(c, own, (keel_slice_char){0}, &pd, missing, parser_islands_isl_tok(c->ast, r.first));
    }
    own = k->module && k->module->ast ? k->module->ast : c->ast;
    return parser_islands_isl_satisfies(c, own, k->name, &pd, missing, parser_islands_isl_tok(c->ast, r.first));
}




static size_t parser_islands_declared_verbs(const KAst *own, keel_slice_char receiver, const KProtocolDecl *pd) {
    size_t n = 0;
    for (size_t i = 0; i < pd->verb_count; i++) {
        const KProtocolVerb *v = &pd->verbs[i];
        Sig sig = parser_islands_isl_find_verb(own, v->name, v->arity);
        if (sig.found && receiver.len && v->receiver < sig.n && !sig.p[v->receiver].is_array &&
            !k_symtab_same_name(sig.p[v->receiver].base, receiver))
            sig.found = false;
        if (sig.found) n++;
    }
    return n;
}







static int parser_islands_isl_chain_search(Ctx *c, const KSymbol *s, int it, const char *const *protos, size_t nprotos, Range box, IslChain *out) {
    KAst *a = c->ast;
    if (!s || s->kind != K_SYM_TYPE || !s->alias.len) return 0;
    if (it < 0 || parser_islands_isl_kt(c, it)->kind != KT_MODIFIER || !*parser_islands_isl_kt_symbol(c, it)) return 0;
    const KAst *pa = parser_islands_protocols_ast(c);
    KProtocolDecl pds[4];
    size_t np = 0;
    for (size_t k = 0; pa && k < nprotos && np < 4; k++)
        if (parser_islands_isl_protocol_decl(c, pa, diag_text(protos[k]), &pds[np], 0)) np++;
    if (!np) return 0;
    KToken at = parser_islands_isl_tok(a, box.first);
    for (int depth = 0; s && depth < 8; depth++) {
        const KAst *ma = s->origin ? parser_islands_isl_ast_of(c, s->origin) : NULL;
        if (!ma) ma = a;
        size_t best = 0, partial = 0;
        for (size_t k = 0; k < np; k++) {
            size_t d = parser_islands_declared_verbs(ma, s->name, &pds[k]);
            if (d == pds[k].verb_count) {
                Text miss = { .ok = true };
                parser_islands_isl_satisfies(c, ma, s->name, &pds[k], &miss, at);
                Text pre = { .ok = true };
                parser_islands_isl_put_module_prefix(&pre, ma);
                if (!pre.ok || pre.n >= sizeof out->verbs || strlen(parser_islands_isl_kt_symbol(c, it)) >= sizeof out->inst) return 0;
                memcpy(out->verbs, pre.s, pre.n); out->verbs[pre.n] = 0;
                strcpy(out->inst, parser_islands_isl_kt_symbol(c, it));
                out->home = ma;
                parser_islands_isl_record_seed(c, it, out->inst, K_CLOSURE_INSTANCE, parser_islands_isl_kt(c, it)->module);
                return 1;
            }
            if (d > best) { best = d; partial = k; }
        }
        if (best) {
            Text miss = { .ok = true };
            parser_islands_isl_satisfies(c, ma, s->name, &pds[partial], &miss, at);
            parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, at, parser_islands_isl_range_text(a, box), diag_text(protos[partial]), parser_islands_isl_keep(c, &miss));
            return -1;
        }
        const KSymbolTable *home = ma->symbols;
        KLexer lexer;
        TKPpKind pp;
        KToken first = parser_islands_isl_enter_text(s->alias, &lexer, &pp);
        while (first.len && (token_spelled(first, "const") || token_spelled(first, "volatile")))
            first = lexer_next(&lexer, &pp);
        KSpecifier sp;
        KToken nxt;
        if (!first.len || !token_is_ident(first) || !parser_declarator_known_type(&lexer, first, home, &sp, &nxt, &pp)) break;
        const KSymbol *s2 = sp.kind == K_SPEC_NAMED_TYPE ? names_resolve(home, sp.type_name) : NULL;
        if (!s2 || s2->kind != K_SYM_TYPE || !s2->alias.len) break;
        s = s2;
    }

    const KType *k = parser_islands_isl_kt(c, it);
    const KAst *own = k->module ? parser_islands_isl_ast_of(c, k->module) : NULL;
    Text miss = { .ok = true };
    for (size_t p = 0; own && p < np; p++) {
        Text m1 = { .ok = true };
        if (parser_islands_isl_satisfies(c, own, k->name, &pds[p], &m1, at)) {
            if (strlen(parser_islands_isl_kt_symbol(c, it)) >= sizeof out->inst) return 0;
            strcpy(out->verbs, parser_islands_isl_kt_symbol(c, it)); strcpy(out->inst, out->verbs);
            out->home = own;
            parser_islands_isl_record_seed(c, it, out->inst, K_CLOSURE_INSTANCE, k->module);
            return 1;
        }
        if (!p) miss = m1;
    }
    parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, at, parser_islands_isl_range_text(a, box), diag_text(protos[0]), parser_islands_isl_keep(c, &miss));
    return -1;
}


static int parser_islands_chain_of_local(Ctx *c, const Local *l, const char *const *protos, size_t nprotos, Range box, IslChain *out) {
    if (l->spec.kind != K_SPEC_NAMED_TYPE) return 0;
    const KSymbol *s = names_resolve(c->ast->symbols, l->spec.type_name);
    return parser_islands_isl_chain_search(c, s, parser_islands_isl_kt_written(c, l->spec.text), protos, nprotos, box, out);
}


static size_t parser_islands_statement_end(const KAst *a, size_t at, size_t end) {
    size_t depth = 0;
    for (size_t j = at; j < end; j++) {
        if (parser_islands_isl_punct(a, j, "{") || parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[")) depth++;
        else if (parser_islands_isl_punct(a, j, "}") || parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]")) {
            if (depth && --depth == 0 && parser_islands_isl_punct(a, j, "}") && parser_islands_isl_punct(a, at, "{")) return j;
        }
        else if (!depth && parser_islands_isl_punct(a, j, ";")) return j;
    }
    return end;
}



static void parser_islands_mutations(Ctx *c, size_t first, size_t end, Range box, const char *what) {
    KAst *a = c->ast;
    keel_slice_char text = parser_islands_isl_range_text(a, box);
    static const char *const verbs[] = { "push", "pop", "clear" };
    for (size_t j = first; j < end; j++) {
        if (!parser_islands_isl_punct(a, j + 1, "(")) continue;
        bool verb = false;
        for (size_t v = 0; v < 3; v++) if (parser_islands_isl_word(a, j, verbs[v])) verb = true;
        if (!verb) continue;
        size_t arg = j + 2, stop = arg;
        for (size_t depth = 0; stop < end; stop++) {
            if (parser_islands_isl_punct(a, stop, "(") || parser_islands_isl_punct(a, stop, "[")) depth++;
            else if ((parser_islands_isl_punct(a, stop, ")") || parser_islands_isl_punct(a, stop, "]")) && depth-- == 0) break;
            else if (!depth && parser_islands_isl_punct(a, stop, ",")) break;
        }
        while (arg < stop && parser_islands_isl_punct(a, arg, "&")) arg++;
        keel_slice_char got = parser_islands_isl_range_text(a, (Range){ arg, stop });
        if (stop > arg && got.len == text.len && !memcmp(got.ptr, text.ptr, text.len))
            parser_islands_isl_diag3(c, K_DIAG_MUTATION_DURING_TRAVERSAL, parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, j), text, diag_text(what));
    }
}


static bool parser_islands_names_aggregate(const KAst *home, keel_slice_char name) {
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *d = parser_islands_isl_node_at(home, i);
        if (d->kind != K_AST_TYPE || d->name_first >= d->name_end || !k_symtab_same_name(parser_islands_isl_tok(home, d->name_first), name)) continue;
        for (size_t j = d->first; j < d->name_first; j++) if (parser_islands_isl_word(home, j, "struct") || parser_islands_isl_word(home, j, "union")) return true;
    }
    return false;
}




static void parser_islands_traversal(Ctx *c, const KAstNode *n, size_t at, bool cursor) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t open = at + 1, close = parser_islands_isl_close_paren(a, open, n->end);
    if (close == SIZE_MAX) return;
    size_t colon = SIZE_MAX, depth = 0;
    size_t comma[2]; size_t commas = 0;
    for (size_t j = open + 1; j < close; j++) {
        if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[")) depth++;
        else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]")) depth--;
        else if (!depth && parser_islands_isl_punct(a, j, ":")) { colon = j; break; }
        else if (!depth && parser_islands_isl_punct(a, j, ",") && commas < 2) comma[commas++] = j;
    }
    if (colon == SIZE_MAX) return;
    size_t binders = commas + 1;
    Range b1 = { open + 1, commas ? comma[0] : colon }, b2 = { commas ? comma[0] + 1 : colon, colon };
    Range box = { colon + 1, close };
    bool literal = false, pointer = false;
    depth = 0;
    for (size_t j = box.first; j < box.end; j++) {
        if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[")) depth++;
        else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]")) depth--;
        else if (!depth && parser_islands_isl_punct(a, j, "..")) literal = true;
    }
    for (size_t j = b1.first; j < b1.end; j++) if (parser_islands_isl_punct(a, j, "*")) pointer = true;

    Text d = { .ok = true };
    if (b1.end > b1.first) parser_islands_isl_put(&d, parser_islands_isl_tok(a, b1.end - 1).ptr, parser_islands_isl_tok(a, b1.end - 1).len);
    if (binders > 1 && b2.end > b2.first) { parser_islands_isl_put_str(&d, ", "); parser_islands_isl_put(&d, parser_islands_isl_tok(a, b2.end - 1).ptr, parser_islands_isl_tok(a, b2.end - 1).len); }
    parser_islands_isl_put_str(&d, " : ");
    parser_islands_isl_put_range(&d, a, box.first, box.end);
    const Local *l = box.end == box.first + 1 && parser_islands_isl_ident(a, box.first) ? parser_islands_isl_find_local(c, parser_islands_isl_tok(a, box.first)) : NULL;
    int chain = 0;
    KTraversal tr = { .container = literal ? K_TRAV_RANGE_LITERAL : K_TRAV_UNTYPED };
    keel_slice_char sym = {0}, verbs = {0};
    Text module_verbs = { .ok = true };
    IslChain ch;
    bool typed_local = !literal && l && l->spec.text.len;

    int box_type = literal ? -1 : parser_islands_isl_type_of(c, box);
    const KType *bk = box_type >= 0 ? parser_islands_isl_kt(c, box_type) : NULL;
    if (typed_local || (bk && bk->kind != KT_ARRAY && bk->kind != KT_NONE)) {
        if (typed_local) { parser_islands_isl_put_str(&d, " ("); parser_islands_isl_put(&d, l->spec.text.ptr, l->spec.text.len); }



        if (binders >= (cursor ? 2u : 1u)) {
            static const char *const trav[] = { "Traversable" }, *const cnt[] = { "Countable" },
                                    *const ptr[] = { "IndexPtr" }, *const get[] = { "IndexGet", "IndexPtr" };
            const char *const *protos = cursor ? trav : binders == 1 ? cnt : pointer ? ptr : get;
            size_t np = cursor || binders == 1 || pointer ? 1 : 2;
            chain = typed_local ? parser_islands_chain_of_local(c, l, protos, np, box, &ch)
                  : bk->via ? parser_islands_isl_chain_search(c, bk->via, box_type, protos, np, box, &ch) : 0;
            if (chain > 0) {
                if (typed_local) {
                    parser_islands_isl_put_str(&d, " \xe2\x86\x92 "); parser_islands_isl_put_str(&d, ch.verbs);
                    if (strcmp(ch.verbs, ch.inst)) { parser_islands_isl_put_str(&d, "+"); parser_islands_isl_put_str(&d, ch.inst); }
                }
                verbs = diag_text(ch.verbs);
                sym = diag_text(ch.inst);
                tr.chain = strcmp(ch.verbs, ch.inst) != 0;
            }
        }
        if (typed_local) parser_islands_isl_put_str(&d, ")");
        int t = typed_local ? parser_islands_isl_kt_written(c, l->spec.text) : box_type;
        const KType *k = t >= 0 ? parser_islands_isl_kt(c, t) : NULL;
        const KAst *home = chain > 0 ? ch.home : k ? parser_islands_isl_ast_of(c, k->module) : NULL;
        if (chain <= 0 && k) {
            sym = verbs = diag_text(k->symbol);

            if (k->kind == KT_MODIFIER)
                parser_islands_isl_record_seed(c, t, k->symbol, K_CLOSURE_INSTANCE, k->module);

            if (k->kind == KT_NAMED && k->name.len && (k->module || !c->inst_mode)) {
                parser_islands_isl_put_module_prefix(&module_verbs, home);
                if (module_verbs.ok && module_verbs.n < sizeof module_verbs.s) {
                    verbs = (keel_slice_char){ module_verbs.n, module_verbs.s };
                    tr.chain = true;
                }
            }
        }
        Sig sig = home ? parser_islands_isl_find_verb(home, diag_text(cursor ? "begin" : binders == 1 ? "first" : "length"), 1) : (Sig){0};
        const KType *box_k = box_type >= 0 ? parser_islands_isl_kt(c, box_type) : NULL;
        tr.by_pointer = box_k ? box_k->pointers > 0 : l->pointers > 0;
        tr.is_const = box_k ? box_k->is_const : false;
        tr.by_value = sig.found && sig.n && !sig.p[0].pointer;
        tr.ptr_overloaded = pointer && home && parser_islands_isl_find_verb(home, diag_text("ptr"), 2).overloaded;

        if (sym.len && (tr.by_pointer || tr.by_value || !box_k || box_k->lvalue)) tr.container = K_TRAV_TYPED;
    }
    parser_islands_isl_emit_traversal(c, cursor ? K_ISLAND_WALK : K_ISLAND_FOREACH, at, &d, tr, sym, verbs);

    if (!pointer && b1.end > b1.first + 1) {
        KLexer lexer;
        TKPpKind pp;
        KSpecifier spec;
        KToken next = {0};
        KToken first = parser_islands_isl_enter(a, b1.first, &lexer, &pp);
        if (parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind == K_SPEC_MODIFIER)
            parser_islands_isl_diag3(c, K_DIAG_BINDER_COPIES_CONTAINER, parser_islands_isl_tok(a, b1.end - 1), parser_islands_isl_tok(a, b1.end - 1), spec.text, none);
    }

    if (cursor && binders == 2 && b2.end > b2.first + 1) {
        int t = parser_islands_isl_type_of(c, box);
        const KType *k = t >= 0 ? parser_islands_isl_kt(c, t) : NULL;


        const KAst *home = chain > 0 ? ch.home : k && k->kind == KT_MODIFIER && k->module ? parser_islands_isl_ast_of(c, k->module) : NULL;
        Sig sig = home ? parser_islands_isl_find_verb(home, diag_text("begin"), 1) : (Sig){0};
        int r = sig.found ? parser_islands_isl_ret_type(c, home, sig.fn, t) : -1;
        size_t last = b2.end - 1;
        while (last > b2.first && parser_islands_isl_punct(a, last - 1, "*")) last--;
        int b = last > b2.first ? parser_islands_isl_kt_written(c, parser_islands_isl_range_text(a, (Range){ b2.first, last })) : -1;
        const KType *rk = r >= 0 ? parser_islands_isl_kt(c, r) : NULL, *ck = b >= 0 ? parser_islands_isl_kt(c, b) : NULL;
        bool differ = rk && ck && *rk->symbol && *ck->symbol && strcmp(rk->symbol, ck->symbol) != 0;

        if (rk && ck && home == a && !*rk->symbol && rk->kind == KT_NAMED)
            differ = ck->kind != KT_NAMED || (ck->module && parser_islands_isl_ast_of(c, ck->module) != a) || !k_symtab_same_name(rk->name, ck->name);

        if (chain > 0 && home != (k && k->module ? parser_islands_isl_ast_of(c, k->module) : NULL) && differ) differ = rk->kind == KT_NAMED && parser_islands_names_aggregate(home, rk->name);
        if (differ) {
            Text prod = { .ok = true };
            if (*rk->symbol) parser_islands_isl_put_str(&prod, rk->symbol);
            else parser_islands_isl_put(&prod, rk->name.ptr, rk->name.len);
            parser_islands_isl_diag3(c, K_DIAG_CURSOR_TYPE_MISMATCH, parser_islands_isl_tok(a, b2.first), parser_islands_isl_range_text(a, (Range){ b2.first, last }), parser_islands_isl_keep(c, &prod), none);
        }
    }
    if (!literal) parser_islands_mutations(c, close + 1, parser_islands_statement_end(a, close + 1, n->end), box, cursor ? "walk" : "foreach");


    int parent = literal ? -1 : parser_islands_isl_local_of(c, box);
    if (parent >= 0) {
        if (pointer && b1.end > b1.first && c->pending_count < 8)
            c->pending[c->pending_count++] = (__typeof__(c->pending[0])){ parser_islands_isl_tok(a, b1.end - 1), parent, close };
        if (cursor && binders > 1 && b2.end > b2.first && c->pending_count < 8)
            c->pending[c->pending_count++] = (__typeof__(c->pending[0])){ parser_islands_isl_tok(a, b2.end - 1), parent, close };
    }

    Text missing = { .ok = true };
    if (cursor) {
        if (binders < 2) { parser_islands_isl_diag3(c, K_DIAG_WALK_WITHOUT_CURSOR, parser_islands_isl_tok(a, at), parser_islands_isl_range_text(a, b1), none, none); return; }
        if (!literal && !chain && !parser_islands_meets(c, box, "Traversable", &missing))
            parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, parser_islands_isl_tok(a, box.first), parser_islands_isl_range_text(a, box), diag_text("Traversable"),
                  parser_islands_isl_keep(c, &missing));
        return;
    }
    if (binders == 2 && literal)
        parser_islands_isl_diag3(c, K_DIAG_FOREACH_TWO_BINDERS_ON_LITERAL, parser_islands_isl_tok(a, box.first), parser_islands_isl_range_text(a, box), none, none);
    if (binders == 1 && literal && pointer)
        parser_islands_isl_diag3(c, K_DIAG_POINTER_BINDER_ON_RANGE, parser_islands_isl_tok(a, b1.first), parser_islands_isl_range_text(a, b1), none, none);
    if (binders == 2 && !(b2.end == b2.first + 2 && parser_islands_isl_word(a, b2.first, "size_t")))
        parser_islands_isl_diag3(c, K_DIAG_INDEX_NOT_SIZE_T, parser_islands_isl_tok(a, b2.first), parser_islands_isl_range_text(a, b2), none, none);
    if (literal) return;
    int t = parser_islands_isl_type_of(c, box);
    if (t >= 0 && parser_islands_isl_kt(c, t)->kind == KT_ARRAY) return;
    const char *proto = binders == 1 ? "Countable" : pointer ? "IndexPtr" : "IndexGet";
    if (!chain && !parser_islands_meets(c, box, proto, &missing)) {
        Text other = { .ok = true };
        if (binders == 2 && !pointer && parser_islands_meets(c, box, "IndexPtr", &other)) return;
        parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, parser_islands_isl_tok(a, box.first), parser_islands_isl_range_text(a, box), diag_text(proto),
              parser_islands_isl_keep(c, &missing));
    }
}


static bool parser_islands_isl_tags_decl(const KAst *where, keel_slice_char name, KTagsDecl *out) {
    for (size_t i = 0; i < where->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(where, i);
        if (n->kind != K_AST_TAGS || !k_symtab_same_name(parser_islands_isl_tok(where, n->name_first), name)) continue;
        size_t kw = n->first;
        while (kw < n->name_first && !parser_islands_isl_word(where, kw, "tags")) kw++;
        KToken t = parser_islands_isl_tok(where, kw);
        KLexer lexer;
        TKPpKind pp;
        lexer_init(&lexer, (keel_slice_char){ (size_t)(where->source.ptr + where->source.len - t.ptr), (char *)t.ptr }, NULL);
        KToken first = lexer_next(&lexer, &pp), next;
        KSymbol scratch[2];
        KSymbolTable none;
        k_symtab_init(&none, scratch, 2);
        return parser_decls_tags_decl(&lexer, first, &none, out, &next, &pp);
    }
    return false;
}




static int parser_islands_match_set(Ctx *c, Range op, const KAst **where, keel_slice_char *set) {
    int t = parser_islands_isl_type_of(c, op);
    if (t < 0) return -1;
    const KType *k = parser_islands_isl_kt(c, t);
    const KAst *own = k->module && k->module->ast ? k->module->ast : c->ast;
    if (k->kind == KT_NAMED) {
        const KSymbol *s = names_resolve(c->ast->symbols, k->name);
        if (s && s->kind == K_SYM_TAGS) { *where = own; *set = k->name; return 1; }

        KTagsDecl probe;
        if (k->module && k->module->ast && parser_islands_isl_tags_decl(k->module->ast, k->name, &probe)) {
            *where = k->module->ast; *set = k->name; return 1;
        }
    }
    if (k->kind != KT_MODIFIER && k->kind != KT_NAMED) return -1;
    Sig sig = parser_islands_isl_find_verb(own, diag_text("tag"), 1);
    if (!sig.found || (!sig.p[0].is_array && !k_symtab_same_name(sig.p[0].base, k->name))) return 0;
    size_t s = sig.fn->first;
    while (s < sig.fn->name_first && (parser_islands_isl_word(own, s, "pub") || parser_islands_isl_word(own, s, "priv") || parser_islands_isl_word(own, s, "inline")))
        s++;
    if (s >= sig.fn->name_first || !parser_islands_isl_ident(own, s)) return -1;
    keel_slice_char ret = parser_islands_isl_tok(own, s);
    if (k->kind == KT_MODIFIER) {
        const KAstNode *m = parser_islands_isl_module_node(own);
        int idx = 0;
        for (size_t j = m->dim_first; j < m->dim_end; j++) if (parser_islands_isl_ident(own, j)) idx++;
        for (size_t j = m->tags_first; j < m->tags_end; j++) {
            if (!parser_islands_isl_ident(own, j)) continue;
            if (k_symtab_same_name(parser_islands_isl_tok(own, j), ret) && idx < k->argc) {
                const KType *arg = parser_islands_isl_kt(c, k->arg[idx]);
                *where = arg->module && arg->module->ast ? arg->module->ast : c->ast;
                *set = arg->name;
                return 1;
            }
            idx++;
        }
    }
    for (size_t i = 0; i < own->nodes.len; i++)
        if (parser_islands_isl_node_at(own, i)->kind == K_AST_TAGS && k_symtab_same_name(parser_islands_isl_tok(own, parser_islands_isl_node_at(own, i)->name_first), ret)) {
            *where = own; *set = ret; return 1;
        }
    return 2;
}


static void parser_islands_match_island(Ctx *c, const KAstNode *n, size_t at, size_t close) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    Range op = { at + 2, close };
    size_t body = close + 1, depth = 0, end = SIZE_MAX;
    for (size_t j = body; j < n->end; j++) {
        if (parser_islands_isl_punct(a, j, "{")) depth++;
        else if (parser_islands_isl_punct(a, j, "}") && --depth == 0) { end = j; break; }
    }
    if (end == SIZE_MAX) return;
    size_t labels[K_TAGS_MAX_ITEMS * 2], count = 0;
    depth = 0;
    for (size_t j = body + 1; j < end; j++) {
        if (parser_islands_isl_punct(a, j, "{") || parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[")) depth++;
        else if (parser_islands_isl_punct(a, j, "}") || parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]")) depth--;
        else if (!depth && parser_islands_isl_ident(a, j) && parser_islands_isl_punct(a, j + 1, ":") &&
                 (parser_islands_isl_punct(a, j - 1, "{") || parser_islands_isl_punct(a, j - 1, ";") || parser_islands_isl_punct(a, j - 1, "}") || parser_islands_isl_punct(a, j - 1, ":")) &&
                 count < sizeof labels / sizeof *labels)
            labels[count++] = j;
    }
    Text d = { .ok = true };
    parser_islands_isl_put_range(&d, a, op.first, op.end);
    const Local *l = op.end == op.first + 1 && parser_islands_isl_ident(a, op.first) ? parser_islands_isl_find_local(c, parser_islands_isl_tok(a, op.first)) : NULL;
    if (l && l->spec.text.len) { parser_islands_isl_put_str(&d, " ("); parser_islands_isl_put(&d, l->spec.text.ptr, l->spec.text.len); parser_islands_isl_put_str(&d, ")"); }
    parser_islands_isl_put_str(&d, ":");
    for (size_t k = 0; k < count; k++) { parser_islands_isl_put_str(&d, " "); parser_islands_isl_put(&d, parser_islands_isl_tok(a, labels[k]).ptr, parser_islands_isl_tok(a, labels[k]).len); }
    parser_islands_isl_emit(c, K_ISLAND_MATCH, at, &d);

    const KAst *where = NULL;
    keel_slice_char set = {0};
    int found = parser_islands_match_set(c, op, &where, &set);
    if (found == 0) {
        parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, parser_islands_isl_tok(a, op.first), parser_islands_isl_range_text(a, op), diag_text("Taggable"), diag_text("tag"));
        return;
    }
    if (found == 2) { parser_islands_isl_diag3(c, K_DIAG_MATCH_WITHOUT_TAGS, parser_islands_isl_tok(a, op.first), parser_islands_isl_range_text(a, op), none, none); return; }
    KTagsDecl tags_;
    if (found != 1 || !parser_islands_isl_tags_decl(where, set, &tags_)) return;
    for (size_t k = 0; k < count; k++) {
        bool in = false;
        for (size_t m = 0; m < tags_.item_count; m++) if (k_symtab_same_name(parser_islands_isl_tok(a, labels[k]), tags_.items[m])) in = true;
        if (!in) parser_islands_isl_diag3(c, parser_islands_isl_tag_of_some_set(a, parser_islands_isl_tok(a, labels[k])) ? K_DIAG_TAG_FROM_OTHER_SET : K_DIAG_TAG_NOT_IN_SET,
                       parser_islands_isl_tok(a, labels[k]), parser_islands_isl_tok(a, labels[k]), set, none);
        for (size_t m = 0; m < k; m++)
            if (k_symtab_same_name(parser_islands_isl_tok(a, labels[k]), parser_islands_isl_tok(a, labels[m])))
                parser_islands_isl_diag3(c, K_DIAG_DUPLICATE_TAG, parser_islands_isl_tok(a, labels[k]), parser_islands_isl_tok(a, labels[k]), set, none);
    }
    for (size_t m = 0; m < tags_.item_count; m++) {
        bool labelled = false;
        for (size_t k = 0; k < count; k++) if (k_symtab_same_name(parser_islands_isl_tok(a, labels[k]), tags_.items[m])) labelled = true;
        if (!labelled) parser_islands_isl_diag3(c, K_DIAG_TAG_WITHOUT_LABEL, parser_islands_isl_tok(a, at), tags_.items[m], set, none);
    }
}



static bool parser_islands_inside_parallel(const Ctx *c, size_t i) { return c->par_close && i > c->par_open && i < c->par_close; }


static size_t parser_islands_split_semis(const KAst *a, size_t first, size_t end, Range *out, size_t cap) {
    size_t n = 0, depth = 0, st = first;
    for (size_t j = first; j <= end; j++) {
        if (j < end && (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{"))) depth++;
        else if (j < end && (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}"))) depth--;
        else if (j == end || (!depth && parser_islands_isl_punct(a, j, ";"))) {
            if (n < cap) out[n] = (Range){ st, j };
            n++;
            st = j + 1;
        }
    }
    return n;
}

static size_t parser_islands_colon_in(const KAst *a, Range r) {
    for (size_t j = r.first, depth = 0; j < r.end; j++) {
        if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[")) depth++;
        else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]")) depth--;
        else if (!depth && parser_islands_isl_punct(a, j, ":")) return j;
    }
    return SIZE_MAX;
}






static void parser_islands_parallel_island(Ctx *c, const KAstNode *n, size_t at) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    if (!parser_islands_isl_ident(a, at + 1) || parser_islands_isl_punct(a, at + 2, "(") || parser_islands_isl_word(a, at + 1, "ALL") || parser_islands_isl_word(a, at + 1, "ANY")) {
        parser_islands_isl_diag3(c, K_DIAG_UNNAMED_PARALLEL, parser_islands_isl_tok(a, at), none, none, none);
        return;
    }
    KToken name = parser_islands_isl_tok(a, at + 1);
    size_t open = at + 2;
    while (open < n->end && open < at + 6 && !parser_islands_isl_punct(a, open, "(")) open++;
    if (!parser_islands_isl_punct(a, open, "(")) return;
    Range policy = { at + 2, open };
    size_t close = parser_islands_isl_close_paren(a, open, n->end);
    if (close == SIZE_MAX || !parser_islands_isl_punct(a, close + 1, "{")) return;
    size_t body = close + 1, end = SIZE_MAX;
    for (size_t j = body, depth = 0; j < n->end; j++) {
        if (parser_islands_isl_punct(a, j, "{")) depth++;
        else if (parser_islands_isl_punct(a, j, "}") && --depth == 0) { end = j; break; }
    }
    if (end == SIZE_MAX) return;
    Range part[3];
    size_t parts = parser_islands_split_semis(a, open + 1, close, part, 3);
    if (parts < 2) return;
    size_t c1 = parser_islands_colon_in(a, part[0]), c2 = parser_islands_colon_in(a, part[1]);
    if (c1 == SIZE_MAX || c2 == SIZE_MAX || c1 == part[0].first || c2 == part[1].first) return;
    Range workers = { c1 + 1, part[0].end }, box = { c2 + 1, part[1].end };
    Range binder = { part[1].first, c2 };
    Range capture = { 0, 0 };
    if (parts > 2 && parser_islands_isl_punct(a, part[2].first, "(") && part[2].end > part[2].first &&
        parser_islands_isl_punct(a, part[2].end - 1, ")"))
        capture = (Range){ part[2].first + 1, part[2].end - 1 };

    Text d = { .ok = true };
    parser_islands_isl_put(&d, name.ptr, name.len);
    parser_islands_isl_put_str(&d, " ");
    parser_islands_isl_put_range(&d, a, policy.first, policy.end);
    parser_islands_isl_put_str(&d, " (");
    parser_islands_isl_put(&d, parser_islands_isl_tok(a, c1 - 1).ptr, parser_islands_isl_tok(a, c1 - 1).len);
    parser_islands_isl_put_str(&d, " : ");
    parser_islands_isl_put_range(&d, a, workers.first, workers.end);
    parser_islands_isl_put_str(&d, "; ");
    parser_islands_isl_put(&d, parser_islands_isl_tok(a, c2 - 1).ptr, parser_islands_isl_tok(a, c2 - 1).len);
    parser_islands_isl_put_str(&d, " : ");
    parser_islands_isl_put_range(&d, a, box.first, box.end);
    const Local *l = box.end == box.first + 1 && parser_islands_isl_ident(a, box.first) ? parser_islands_isl_find_local(c, parser_islands_isl_tok(a, box.first)) : NULL;
    if (l && l->spec.text.len) { parser_islands_isl_put_str(&d, " ("); parser_islands_isl_put(&d, l->spec.text.ptr, l->spec.text.len); parser_islands_isl_put_str(&d, ")"); }
    if (capture.end > capture.first) { parser_islands_isl_put_str(&d, "; ("); parser_islands_isl_put_range(&d, a, capture.first, capture.end); parser_islands_isl_put_str(&d, ")"); }
    parser_islands_isl_put_str(&d, ")");

    parser_islands_isl_resolution_begin(c);
    int t = parser_islands_isl_type_of(c, box);
    const KType *k = t >= 0 ? parser_islands_isl_kt(c, t) : NULL;
    if (k && k->kind == KT_MODIFIER && k->module && parser_islands_isl_ast_of(c, k->module)) {
        const KAst *home = parser_islands_isl_ast_of(c, k->module);
        Text sym = { .ok = true };
        bool adapt = false;
        if (parser_islands_isl_container_verb(k, home, diag_text("partition"), 3, &sym, &adapt)) {
            parser_islands_isl_put_str(&d, " \xe2\x86\x92 ");
            parser_islands_isl_put(&d, sym.s, sym.n);


            Sig sig = parser_islands_isl_find_verb(home, diag_text("partition"), 3);







            parser_islands_isl_put_str(&d, sig.found && sig.n && sig.p[0].pointer ? " &1" : " &0");
            int r = sig.found ? parser_islands_isl_ret_type(c, home, sig.fn, t) : -1;
            size_t last = binder.end - 1;
            while (last > binder.first && parser_islands_isl_punct(a, last - 1, "*")) last--;
            int b = last > binder.first ? parser_islands_isl_kt_written(c, parser_islands_isl_range_text(a, (Range){ binder.first, last })) : -1;
            if (r >= 0 && b >= 0 && *parser_islands_isl_kt(c, r)->symbol && *parser_islands_isl_kt(c, b)->symbol &&
                strcmp(parser_islands_isl_kt(c, r)->symbol, parser_islands_isl_kt(c, b)->symbol) != 0)
            {
                Text prod = { .ok = true };
                parser_islands_isl_put_str(&prod, parser_islands_isl_kt(c, r)->symbol);
                parser_islands_isl_diag3(c, K_DIAG_PARTITION_TYPE_MISMATCH, parser_islands_isl_tok(a, binder.first),
                      parser_islands_isl_range_text(a, (Range){ binder.first, last }), parser_islands_isl_range_text(a, box), parser_islands_isl_keep(c, &prod));
            }
        }
    }
    Text missing = { .ok = true };
    if (!parser_islands_meets(c, box, "Partitionable", &missing))
        parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, parser_islands_isl_tok(a, box.first), parser_islands_isl_range_text(a, box), diag_text("Partitionable"),
              parser_islands_isl_keep(c, &missing));
    parser_islands_isl_resolution_end(c);
    parser_islands_isl_emit(c, K_ISLAND_PARALLEL, at, &d);
    parser_islands_mutations(c, body, end, box, "parallel");
    {
        int parent = parser_islands_isl_local_of(c, box);
        if (parent >= 0 && c->pending_count < 8)
            c->pending[c->pending_count++] = (__typeof__(c->pending[0])){ parser_islands_isl_tok(a, c2 - 1), parent, close };
    }


    size_t dots = SIZE_MAX;
    for (size_t j = workers.first; j < workers.end; j++) if (parser_islands_isl_punct(a, j, "..")) dots = j;
    long v;
    if (dots != SIZE_MAX && !parser_islands_isl_decimal_of(c, (Range){ dots + 1, workers.end }, &v))
        parser_islands_isl_diag3(c, K_DIAG_NONCONSTANT_PARALLEL, parser_islands_isl_tok(a, dots + 1), parser_islands_isl_range_text(a, (Range){ dots + 1, workers.end }), none, none);
    bool qualified = policy.end == policy.first + 3 && parser_islands_isl_punct(a, policy.first + 1, ".");
    if (!parser_islands_isl_word(a, policy.first, "ALL") && !parser_islands_isl_word(a, policy.first, "ANY") && !qualified && !parser_islands_isl_decimal_of(c, policy, &v))
        parser_islands_isl_diag3(c, K_DIAG_NONCONSTANT_PARALLEL, parser_islands_isl_tok(a, policy.first), parser_islands_isl_range_text(a, policy), none, none);



    const KModule *pm = parser_islands_isl_module_by_name(a->symbols, "keel.parallel");
    if (pm && !c->quiet) {
        Text ty = { .ok = true };
        keel_slice_char alias = parser_islands_isl_alias_of(a->symbols, pm);
        parser_islands_isl_put(&ty, alias.ptr, alias.len);
        parser_islands_isl_put_str(&ty, ".control");
        keel_slice_char text = parser_islands_isl_keep(c, &ty);
        KLexer lexer;
        TKPpKind pp;
        KSpecifier spec;
        KToken next = {0};
        KToken first = parser_islands_isl_enter_text(text, &lexer, &pp);
        if (parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE)
            parser_islands_isl_add_local(c, (Local){ .name = name, .spec = spec, .decl_at = at + 1 });
    }
    for (size_t k2 = 0; k2 < c->par_count; k2++)
        if (k_symtab_same_name(c->par_names[k2], name))
            parser_islands_isl_diag3(c, K_DIAG_DUPLICATE_PARALLEL_NAME, name, name, none, none);
    if (c->par_count < sizeof c->par_names / sizeof *c->par_names) c->par_names[c->par_count++] = name;
    if (parser_islands_inside_parallel(c, at)) {
        parser_islands_isl_diag3(c, K_DIAG_NESTED_PARALLEL, parser_islands_isl_tok(a, at), name, c->par_name, none);
        return;
    }
    c->par_open = body;
    c->par_close = end;
    c->par_name = name;
    c->cap_first = capture.first;
    c->cap_end = capture.end;
}


static bool parser_islands_worker_flow(Ctx *c, size_t i) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    bool inside = parser_islands_inside_parallel(c, i);
    if ((parser_islands_isl_word(a, i, "win") || parser_islands_isl_word(a, i, "fail")) && parser_islands_isl_punct(a, i + 1, ";")) {
        if (!inside) {
            parser_islands_isl_diag3(c, K_DIAG_FLOW_VERB_OUTSIDE_PARALLEL, parser_islands_isl_tok(a, i), parser_islands_isl_tok(a, i), none, none);
            return true;
        }
        Text d = { .ok = true };
        parser_islands_isl_put(&d, parser_islands_isl_tok(a, i).ptr, parser_islands_isl_tok(a, i).len);
        parser_islands_isl_put_str(&d, " \xe2\x86\x92 ");
        parser_islands_isl_put(&d, c->par_name.ptr, c->par_name.len);
        parser_islands_isl_emit(c, K_ISLAND_WORKER_EXIT, i, &d);
        return true;
    }
    if (!inside) return false;
    bool write = parser_islands_isl_assignment_op(a, i + 1) || (i > 0 && (parser_islands_isl_punct(a, i - 1, "++") || parser_islands_isl_punct(a, i - 1, "--")));
    bool through = i > 0 && parser_islands_isl_punct(a, i - 1, "*") && !parser_islands_isl_after_operand(a, i - 1);
    if (!write || through) return false;
    for (size_t j = c->cap_first; j < c->cap_end; j++) {
        if (!parser_islands_isl_ident(a, j) || !k_symtab_same_name(parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, i))) continue;
        const Local *l = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, i));
        if (l && l->spec.kind == K_SPEC_MODIFIER && l->pointers == 0) return false;
        parser_islands_isl_diag3(c, K_DIAG_CAPTURED_WRITE, parser_islands_isl_tok(a, i), parser_islands_isl_tok(a, i), c->par_name, none);
        return false;
    }
    return false;
}


static bool parser_islands_extent_scan(const KAst *home, const KAstNode *n, parser_islands_Extent *e) {
    memset(e, 0, sizeof *e);
    e->home = home;
    size_t j = n->first;
    while (j < n->end && (parser_islands_isl_word(home, j, "pub") || parser_islands_isl_word(home, j, "priv"))) j++;
    if (!parser_islands_isl_word(home, j, "extent") || !parser_islands_isl_word(home, j + 1, "struct") || !parser_islands_isl_ident(home, j + 2)) return false;
    e->at = j;
    e->name = parser_islands_isl_tok(home, j + 2);
    j += 3;
    while (parser_islands_isl_punct(home, j, "[") && e->groups < 8) {
        size_t cl = parser_islands_isl_close_bracket(home, j, n->end);
        if (cl == SIZE_MAX || cl != j + 4 || !parser_islands_isl_punct(home, j + 2, ",")) return false;
        e->count[e->groups] = j + 1;
        e->cap[e->groups++] = j + 3;
        j = cl + 1;
    }
    if (!parser_islands_isl_punct(home, j, "{")) return false;
    size_t close = j, depth = 0;
    for (; close < n->end; close++) {
        if (parser_islands_isl_punct(home, close, "{")) depth++;
        else if (parser_islands_isl_punct(home, close, "}") && --depth == 0) break;
    }
    for (size_t f = j + 1; f < close; ) {
        size_t end = f;
        depth = 0;
        while (end < close && !(depth == 0 && parser_islands_isl_punct(home, end, ";"))) {
            if (parser_islands_isl_punct(home, end, "(") || parser_islands_isl_punct(home, end, "[") || parser_islands_isl_punct(home, end, "{")) depth++;
            else if (parser_islands_isl_punct(home, end, ")") || parser_islands_isl_punct(home, end, "]") || parser_islands_isl_punct(home, end, "}")) depth--;
            end++;
        }
        bool column = parser_islands_isl_word(home, f, "array");

        size_t name = SIZE_MAX, dims = SIZE_MAX;
        depth = 0;
        for (size_t k = f; k <= end; k++) {
            bool stop = k == end || (!depth && parser_islands_isl_punct(home, k, ","));
            if (!stop) {
                if (parser_islands_isl_punct(home, k, "[") && !depth && dims == SIZE_MAX) dims = k;
                if (parser_islands_isl_punct(home, k, "(") || parser_islands_isl_punct(home, k, "[") || parser_islands_isl_punct(home, k, "{")) depth++;
                else if (parser_islands_isl_punct(home, k, ")") || parser_islands_isl_punct(home, k, "]") || parser_islands_isl_punct(home, k, "}")) depth--;
                else if (!depth && dims == SIZE_MAX && parser_islands_isl_ident(home, k)) name = k;
                continue;
            }
            if (name != SIZE_MAX) {
                if (e->fields < 32) e->field[e->fields++] = parser_islands_isl_tok(home, name);
                if (column && e->columns < K_EXTENT_MAX) {
                    e->col[e->columns] = name;
                    e->embedded[e->columns] = dims != SIZE_MAX;
                    if (dims != SIZE_MAX)
                        e->dims[e->columns] = parser_islands_isl_range_text(home, (Range){ dims, k });
                    e->columns++;
                }
            }
            name = dims = SIZE_MAX;
        }
        f = end + 1;
    }
    return true;
}

static bool parser_islands_extent_field(const parser_islands_Extent *e, keel_slice_char name) {
    for (size_t k = 0; k < e->fields; k++) if (k_symtab_same_name(e->field[k], name)) return true;
    return false;
}


static const KAstNode *parser_islands_extent_named(const KAst *home, keel_slice_char name, parser_islands_Extent *e) {
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(home, i);
        if (n->kind == K_AST_TYPE && k_symtab_same_name(parser_islands_isl_tok(home, n->name_first), name))
            return parser_islands_extent_scan(home, n, e) ? n : NULL;
    }
    return NULL;
}


static void parser_islands_isl_extent_island(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    parser_islands_Extent e;
    if (!parser_islands_extent_scan(a, n, &e)) return;
    bool any_embedded = false, any_pointer = false;
    for (size_t k = 0; k < e.columns; k++) {
        if (e.embedded[k]) any_embedded = true;
        else any_pointer = true;
    }
    Text d = { .ok = true };
    parser_islands_isl_put(&d, e.name.ptr, e.name.len);
    for (size_t g = 0; g < e.groups; g++) {
        parser_islands_isl_put_str(&d, " [");
        parser_islands_isl_put(&d, parser_islands_isl_tok(a, e.count[g]).ptr, parser_islands_isl_tok(a, e.count[g]).len);
        parser_islands_isl_put_str(&d, ", ");
        parser_islands_isl_put(&d, parser_islands_isl_tok(a, e.cap[g]).ptr, parser_islands_isl_tok(a, e.cap[g]).len);
        parser_islands_isl_put_str(&d, "]");
    }
    parser_islands_isl_put_str(&d, any_embedded ? " embedded:" : " pointer:");
    for (size_t k = 0; k < e.columns; k++) { parser_islands_isl_put_str(&d, " "); parser_islands_isl_put(&d, parser_islands_isl_tok(a, e.col[k]).ptr, parser_islands_isl_tok(a, e.col[k]).len); }
    parser_islands_isl_emit(c, K_ISLAND_EXTENT, e.at, &d);

    bool field_cap = false;
    for (size_t g = 0; g < e.groups; g++) {
        KToken count = parser_islands_isl_tok(a, e.count[g]), cap = parser_islands_isl_tok(a, e.cap[g]);
        if (!parser_islands_extent_field(&e, count)) parser_islands_isl_diag3(c, K_DIAG_EXTENT_COUNT_NOT_FIELD, count, count, e.name, none);
        long v;
        if (parser_islands_extent_field(&e, cap)) field_cap = true;
        else if (!parser_islands_isl_decimal_of_token(c, cap, &v)) parser_islands_isl_diag3(c, K_DIAG_EXTENT_UNKNOWN_CAPACITY, cap, cap, e.name, none);
    }
    if (!e.columns) { parser_islands_isl_diag3(c, K_DIAG_EXTENT_WITHOUT_COLUMN, parser_islands_isl_tok(a, e.at), e.name, none, none); return; }
    if (any_embedded && any_pointer) parser_islands_isl_diag3(c, K_DIAG_EXTENT_MIXED_COLUMNS, parser_islands_isl_tok(a, e.at), e.name, none, none);
    Text caps = { .ok = true };
    parser_islands_isl_put_str(&caps, "[");
    for (size_t g = 0; g < e.groups; g++) {
        if (g) parser_islands_isl_put_str(&caps, ", ");
        parser_islands_isl_put(&caps, parser_islands_isl_tok(a, e.cap[g]).ptr, parser_islands_isl_tok(a, e.cap[g]).len);
    }
    parser_islands_isl_put_str(&caps, "]");
    for (size_t k = 0; k < e.columns; k++) {
        if (!e.embedded[k]) continue;
        KToken col = parser_islands_isl_tok(a, e.col[k]);
        if (field_cap) {
            for (size_t g = 0; g < e.groups; g++)
                if (parser_islands_extent_field(&e, parser_islands_isl_tok(a, e.cap[g]))) {
                    parser_islands_isl_diag3(c, K_DIAG_EXTENT_EMBEDDED_FIELD_CAPACITY, col, col, parser_islands_isl_tok(a, e.cap[g]), none);
                    break;
                }
            continue;
        }

        KLexer lexer;
        TKPpKind pp;
        lexer_init(&lexer, e.dims[k], NULL);
        size_t g = 0, depth = 0, tokens = 0;
        bool same = true;
        KToken only = {0};
        for (KToken t = lexer_next(&lexer, &pp); t.len; t = lexer_next(&lexer, &pp)) {
            bool open = token_is_punct(t, "["), close = token_is_punct(t, "]");
            if (open && depth++ == 0) { tokens = 0; continue; }
            if ((close && --depth == 0) || (depth == 1 && token_is_punct(t, ","))) {
                if (g >= e.groups || tokens != 1 || !k_symtab_same_name(only, parser_islands_isl_tok(a, e.cap[g]))) same = false;
                g++;
                tokens = 0;
                continue;
            }
            if (depth >= 1) { tokens++; only = t; }
        }
        if (!same || g != e.groups)
            parser_islands_isl_diag3(c, K_DIAG_EXTENT_DIMENSION_MISMATCH, col, col, e.dims[k], parser_islands_isl_keep(c, &caps));
    }
}




static size_t parser_islands_isl_column_access(Ctx *c, size_t i, size_t open, bool *any) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    if (open < i + 3 || !parser_islands_isl_ident(a, open - 1) || !(parser_islands_isl_punct(a, open - 2, ".") || parser_islands_isl_punct(a, open - 2, "->"))) return 0;
    int t = parser_islands_isl_type_of(c, (Range){ i, open - 2 });
    if (t < 0) return 0;
    const KType *k = parser_islands_isl_kt(c, t);
    if (k->kind != KT_NAMED || !*k->symbol) return 0;
    const KAst *home = parser_islands_isl_ast_of(c, k->module);
    parser_islands_Extent e;
    const KAstNode *extent_ = home ? parser_islands_extent_named(home, k->name, &e) : NULL;
    if (!extent_) return 0;
    size_t which = SIZE_MAX;
    for (size_t m = 0; m < e.columns; m++) if (k_symtab_same_name(parser_islands_isl_tok(home, e.col[m]), parser_islands_isl_tok(a, open - 1))) which = m;
    if (which == SIZE_MAX) return 0;
    size_t close = parser_islands_isl_close_bracket(a, open, a->tokens.len);
    if (close == SIZE_MAX) return 0;
    Range idx[8];
    size_t indices = 0, st = open + 1, depth = 0;
    for (size_t m = open + 1; m <= close; m++) {
        if (m < close && (parser_islands_isl_punct(a, m, "(") || parser_islands_isl_punct(a, m, "[") || parser_islands_isl_punct(a, m, "{"))) depth++;
        else if (m < close && (parser_islands_isl_punct(a, m, ")") || parser_islands_isl_punct(a, m, "]") || parser_islands_isl_punct(a, m, "}"))) depth--;
        else if (m == close || (!depth && parser_islands_isl_punct(a, m, ","))) {
            if (indices < 8) idx[indices] = (Range){ st, m };
            indices++;
            st = m + 1;
        }
    }
    keel_slice_char path = { (size_t)(parser_islands_isl_tok(a, open - 1).ptr + parser_islands_isl_tok(a, open - 1).len - parser_islands_isl_tok(a, i).ptr), parser_islands_isl_tok(a, i).ptr };
    Text d = { .ok = true };
    parser_islands_isl_put(&d, path.ptr, path.len);
    parser_islands_isl_put_str(&d, " rank ");
    parser_islands_isl_put_uint(&d, indices);
    parser_islands_isl_put_str(&d, " \xe2\x86\x92 ");
    if (c->inst_mode && !c->proto_mode && home == a && parser_islands_isl_names_instance(home, extent_)) {
        parser_islands_isl_put_str(&d, c->inst_types[0].symbol);
        parser_islands_isl_put_str(&d, "_");
        parser_islands_isl_put(&d, e.name.ptr, e.name.len);
    } else {
        parser_islands_isl_put_str(&d, k->symbol);
    }
    parser_islands_isl_put_str(&d, "_");
    parser_islands_isl_put(&d, parser_islands_isl_tok(a, open - 1).ptr, parser_islands_isl_tok(a, open - 1).len);
    parser_islands_isl_put_str(&d, "_ptr");
    if (parser_islands_isl_punct(a, open - 2, ".")) parser_islands_isl_put_str(&d, " &1");
    *any = parser_islands_isl_emit(c, K_ISLAND_COLUMN, i, &d) || *any;
    if (indices != e.groups) {
        Text r = { .ok = true }, w = { .ok = true };
        parser_islands_isl_put_uint(&r, e.groups);
        parser_islands_isl_put_uint(&w, indices);
        parser_islands_isl_diag3(c, K_DIAG_EXTENT_INDEX_ARITY, parser_islands_isl_tok(a, i), path, parser_islands_isl_keep(c, &r), parser_islands_isl_keep(c, &w));
        return close + 1;
    }
    for (size_t g = 0; g < indices && g < 8; g++) {
        long v, cap;
        if (parser_islands_isl_decimal_of(c, idx[g], &v) && parser_islands_isl_decimal_of_token(c, parser_islands_isl_tok(home, e.cap[g]), &cap) && v >= cap)
            parser_islands_isl_diag3(c, K_DIAG_EXTENT_INDEX_ABOVE_CAPACITY, parser_islands_isl_tok(a, idx[g].first), parser_islands_isl_range_text(a, idx[g]),
                  parser_islands_isl_tok(home, e.cap[g]), none);
    }
    return close + 1;
}



static void parser_islands_column_through_call(Ctx *c, const KAstNode *n, size_t i) {
    KAst *a = c->ast;
    if (!parser_islands_isl_punct(a, i, ")") || !(parser_islands_isl_punct(a, i + 1, ".") || parser_islands_isl_punct(a, i + 1, "->")) || !parser_islands_isl_ident(a, i + 2) ||
        !parser_islands_isl_punct(a, i + 3, "["))
        return;
    for (size_t m = 0; m < a->nodes.len; m++) {
        const KAstNode *t = parser_islands_isl_node_at(a, m);
        parser_islands_Extent e;
        if (t->kind != K_AST_TYPE || !parser_islands_extent_scan(a, t, &e)) continue;
        for (size_t k = 0; k < e.columns; k++)
            if (k_symtab_same_name(parser_islands_isl_tok(a, e.col[k]), parser_islands_isl_tok(a, i + 2))) {
                size_t start = i, depth = 0;
                while (start > n->first) {
                    if (parser_islands_isl_punct(a, start, ")")) depth++;
                    else if (parser_islands_isl_punct(a, start, "(") && --depth == 0) break;
                    start--;
                }
                if (start > n->first && parser_islands_isl_ident(a, start - 1)) start--;
                keel_slice_char path = { (size_t)(parser_islands_isl_tok(a, i + 2).ptr + parser_islands_isl_tok(a, i + 2).len - parser_islands_isl_tok(a, start).ptr),
                                         parser_islands_isl_tok(a, start).ptr };
                parser_islands_isl_diag3(c, K_DIAG_EXTENT_PATH_WITH_CALL, parser_islands_isl_tok(a, start), path, (keel_slice_char){0}, (keel_slice_char){0});
                return;
            }
    }
}








static void parser_islands_else_island(Ctx *c, const KAstNode *n, size_t at) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t s = at, depth = 0;
    while (s > n->first) {
        size_t j = s - 1;
        if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]")) depth++;
        else if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[")) { if (!depth) break; depth--; }
        else if (!depth && (parser_islands_isl_punct(a, j, ";") || parser_islands_isl_punct(a, j, "{") || parser_islands_isl_punct(a, j, "}"))) break;
        s = j;
    }
    size_t eq = SIZE_MAX, commas = 0;
    depth = 0;
    for (size_t j = s; j < at; j++) {
        if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{")) depth++;
        else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}")) depth--;
        else if (!depth && parser_islands_isl_punct(a, j, "=") && eq == SIZE_MAX) eq = j;
        else if (!depth && parser_islands_isl_punct(a, j, ",")) commas++;
    }
    KLexer lexer;
    TKPpKind pp;
    KSpecifier spec;
    KToken next = {0};
    size_t head = s;
    while (head < at && (parser_islands_isl_word(a, head, "const") || parser_islands_isl_word(a, head, "volatile") || parser_islands_isl_word(a, head, "static") ||
                         parser_islands_isl_word(a, head, "register")))
        head++;
    KToken first = parser_islands_isl_enter(a, head, &lexer, &pp);
    bool decl_ = parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE;
    if (decl_ && !(spec.kind == K_SPEC_NAMED_TYPE && names_primitive(spec.type_name))) {
        if (commas) { parser_islands_isl_diag3(c, K_DIAG_ELSE_MULTIPLE_DECLARATORS, parser_islands_isl_tok(a, at), none, none, none); return; }
        if (eq == SIZE_MAX) { parser_islands_isl_diag3(c, K_DIAG_ELSE_WITHOUT_INITIALIZER, parser_islands_isl_tok(a, at), none, none, none); return; }
    } else if (eq == SIZE_MAX) {
        parser_islands_isl_diag3(c, K_DIAG_ELSE_WITHOUT_INITIALIZER, parser_islands_isl_tok(a, at), none, none, none);
        return;
    } else if (eq != s + 1 || !parser_islands_isl_ident(a, s)) {


        bool c_decl = eq >= s + 2 && (parser_islands_isl_ident(a, s) || token_is_c_word(parser_islands_isl_tok(a, s))) && parser_islands_isl_ident(a, eq - 1) &&
                      (parser_islands_isl_ident(a, eq - 2) || token_is_c_word(parser_islands_isl_tok(a, eq - 2)) ||
                                                            parser_islands_isl_punct(a, eq - 2, "*"));
        for (size_t j = s; c_decl && j < eq; j++)
            if (parser_islands_isl_punct(a, j, ".") || parser_islands_isl_punct(a, j, "->") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "(")) c_decl = false;
        if (c_decl) parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, parser_islands_isl_tok(a, eq - 1), parser_islands_isl_range_text(a, (Range){ head, eq - 1 }),
                          diag_text("Failable"), diag_text("failed"));
        else parser_islands_isl_diag3(c, K_DIAG_ELSE_ON_COMPLEX_TARGET, parser_islands_isl_tok(a, s), parser_islands_isl_range_text(a, (Range){ s, eq }), none, none);
        return;
    }
    if (!parser_islands_isl_ident(a, eq - 1)) return;
    Range target = { eq - 1, eq };
    const Local *l = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, eq - 1));
    if (!decl_ && (!l || !l->spec.text.len)) {
        parser_islands_isl_diag3(c, K_DIAG_ELSE_ON_COMPLEX_TARGET, parser_islands_isl_tok(a, s), parser_islands_isl_range_text(a, target), none, none);
        return;
    }
    bool exit = parser_islands_isl_punct(a, at + 1, "{") || parser_islands_isl_word(a, at + 1, "return") || parser_islands_isl_word(a, at + 1, "break") ||
                parser_islands_isl_word(a, at + 1, "continue") || parser_islands_isl_word(a, at + 1, "goto");

    Text d = { .ok = true };
    parser_islands_isl_put(&d, parser_islands_isl_tok(a, eq - 1).ptr, parser_islands_isl_tok(a, eq - 1).len);
    if (l && l->spec.text.len) { parser_islands_isl_put_str(&d, " ("); parser_islands_isl_put(&d, l->spec.text.ptr, l->spec.text.len); parser_islands_isl_put_str(&d, ")"); }
    parser_islands_isl_put_str(&d, exit ? " exit" : " default");
    Text missing = { .ok = true };
    parser_islands_isl_resolution_begin(c);
    int t = parser_islands_isl_type_of(c, target);
    const KType *k = t >= 0 ? parser_islands_isl_kt(c, t) : NULL;
    if (!parser_islands_meets(c, target, "Failable", &missing))
        parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, parser_islands_isl_tok(a, eq - 1), parser_islands_isl_range_text(a, target), diag_text("Failable"),
              parser_islands_isl_keep(c, &missing));
    else if (!exit && (missing = (Text){ .ok = true }, !parser_islands_meets(c, target, "Winnable", &missing)))
        parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, parser_islands_isl_tok(a, eq - 1), parser_islands_isl_range_text(a, target), diag_text("Winnable"),
              parser_islands_isl_keep(c, &missing));
    else if (k && (k->kind == KT_MODIFIER || k->kind == KT_NAMED) && k->module && parser_islands_isl_ast_of(c, k->module)) {
        const KAst *home = parser_islands_isl_ast_of(c, k->module);
        Text sym = { .ok = true };
        bool adapt = false, win_adapt = false;
        if (parser_islands_isl_container_verb(k, home, diag_text("failed"), 1, &sym, &adapt) &&
            (exit || (parser_islands_isl_put_str(&sym, " "), parser_islands_isl_container_verb(k, home, diag_text("win"), 2, &sym, &win_adapt)))) {
            parser_islands_isl_put_str(&d, " \xe2\x86\x92 ");
            parser_islands_isl_put(&d, sym.s, sym.n);
            if (win_adapt) parser_islands_isl_put_str(&d, " &1");
        }
    }
    parser_islands_isl_resolution_end(c);
    parser_islands_isl_emit(c, K_ISLAND_ELSE, at, &d);
}

static size_t parser_islands_inst_spec_end(Ctx *c, size_t i) { return parser_islands_inst_arg_end(c, i, 0); }

static size_t parser_islands_inst_arg_end(Ctx *c, size_t i, int depth) {
    const KAst *a = c->ast;
    if (depth > 4 || !parser_islands_isl_ident(a, i)) return 0;
    KToken t = parser_islands_isl_tok(a, i);
    if (parser_islands_isl_is_modifier(a, t)) return i + 1;
    if (depth > 0 && (parser_islands_isl_binder(a, t) || names_primitive(t))) return i + 1;
    const KSymbol *s = names_resolve(a->symbols, t);
    if (depth > 0 && s && (s->kind == K_SYM_TYPE || s->kind == K_SYM_TAGS)) return i + 1;
    if (parser_islands_isl_punct(a, i + 1, ".") && parser_islands_isl_ident(a, i + 2)) {
        size_t qlen = 0;
        const KModule *m = parser_islands_isl_module_alias_at(a->symbols, a, i, &qlen);
        size_t member = i + qlen + 1;
        if (m && parser_islands_isl_ident(a, member)) {
            for (size_t k = 0; k < m->symbol_count; k++)
                if (m->symbols[k].kind == K_SYM_MODIFIER && k_symtab_same_name(m->symbols[k].name, parser_islands_isl_tok(a, member)))
                    return depth > 0 || !parser_islands_isl_punct(a, member + 1, "(") ? member + 1 : 0;
        }
        return 0;
    }
    if (!s || s->kind != K_SYM_MODIFIER) return 0;
    size_t j = i + 1;
    if (parser_islands_isl_punct(a, j, "(")) {
        size_t close = parser_islands_isl_close_paren(a, j, a->tokens.len);
        if (close == SIZE_MAX) return 0;
        j = close + 1;
    }
    bool generic_arg = false;
    for (int k = 0; k < s->arity - s->dim_arity; k++) {
        size_t e = parser_islands_inst_arg_end(c, j, depth + 1);


        if (!e && k == 0 && depth == 0 && i + 1 == j &&
            (parser_islands_isl_ident(a, j) || parser_islands_isl_punct(a, j, "*") || parser_islands_isl_punct(a, j, ")"))) return i + 1;
        if (!e) return 0;
        for (size_t q = j; q < e; q++)
            if (parser_islands_isl_binder(a, parser_islands_isl_tok(a, q)) || parser_islands_isl_is_modifier(a, parser_islands_isl_tok(a, q))) generic_arg = true;
        j = e;
    }
    return depth > 0 || generic_arg ? j : 0;
}



static void parser_islands_reparent_dependents(Ctx *c, int x) {
    const Local *old = &c->locals[x];
    for (size_t l = 0; l < c->local_count; l++) {
        Local *d = &c->locals[l];
        if ((int)l == x) continue;
        for (int k = 0; k < d->ndeps; k++) {
            if (d->deps[k] != x) continue;
            d->deps[k] = d->deps[--d->ndeps];
            for (int j = 0; j < old->ndeps; j++) {
                bool have = false;
                for (int m = 0; m < d->ndeps; m++) if (d->deps[m] == old->deps[j]) have = true;
                if (!have && old->deps[j] != (int)l && d->ndeps < 8) d->deps[d->ndeps++] = old->deps[j];
            }
            if (old->local_origin) d->local_origin = true;
            break;
        }
    }
}




static void parser_islands_copy_provenance(Ctx *c, int x, size_t at) {
    const KAst *a = c->ast;
    if (parser_islands_isl_punct(a, at, "&")) at++;
    if (!parser_islands_isl_ident(a, at) || !parser_islands_isl_punct(a, at + 1, ";")) return;
    int y = parser_islands_isl_local_of(c, (Range){ at, at + 1 });
    if (y < 0 || y == x || (size_t)y < c->global_count) return;
    const Local *src = &c->locals[y];
    if (!src->ndeps && !src->local_origin && !src->invalid) return;
    Local *dst = &c->locals[x];
    dst->ndeps = 0;
    dst->deps[dst->ndeps++] = y;
    for (int j = 0; j < src->ndeps && dst->ndeps < 8; j++)
        if (src->deps[j] != x) dst->deps[dst->ndeps++] = src->deps[j];
    dst->local_origin = src->local_origin;
    dst->invalid = src->invalid;
    dst->told = false;
    dst->invalid_by = src->invalid_by;
    dst->invalid_from = at;
}


static size_t parser_islands_qualified_end(const KAst *a, size_t i) {
    size_t end = i + 1;
    while (parser_islands_isl_punct(a, end, ".") && parser_islands_isl_ident(a, end + 1)) end += 2;
    return end;
}

static keel_slice_char parser_islands_tokens_text(const KAst *a, size_t first, size_t end) {
    KToken f = parser_islands_isl_tok(a, first), l = parser_islands_isl_tok(a, end - 1);
    return (keel_slice_char){ (size_t)(l.ptr + l.len - f.ptr), (char *)f.ptr };
}






static void parser_islands_unknown_argument(Ctx *c, size_t i, size_t *reported) {
    const KAst *a = c->ast;
    if (!parser_islands_isl_ident(a, i)) return;
    size_t at = parser_islands_qualified_end(a, i);
    keel_slice_char modifier_ = parser_islands_tokens_text(a, i, at);
    const KSymbol *m = names_resolve(a->symbols, modifier_);
    if (!m || m->kind != K_SYM_MODIFIER || !m->origin) return;
    int need = m->arity - m->dim_arity;
    while (parser_islands_isl_punct(a, at, "(")) {
        size_t depth = 0;
        do {
            if (parser_islands_isl_punct(a, at, "(")) depth++;
            else if (parser_islands_isl_punct(a, at, ")")) depth--;
            at++;
        } while (depth > 0 && at < a->tokens.len);
    }
    while (need > 0) {
        while (parser_islands_isl_word(a, at, "const") || parser_islands_isl_word(a, at, "volatile")) at++;
        if (!parser_islands_isl_ident(a, at) || token_is_c_word(parser_islands_isl_tok(a, at))) return;
        size_t end = parser_islands_qualified_end(a, at);
        keel_slice_char name = parser_islands_tokens_text(a, at, end);
        const KSymbol *s = names_resolve(a->symbols, name);
        if (names_primitive(name) || (s && (s->kind == K_SYM_TYPE || s->kind == K_SYM_TAGS)) || parser_islands_isl_binder(a, name)) {
            at = end;
            need--;
            continue;
        }
        if (s && s->kind == K_SYM_MODIFIER) {
            modifier_ = name;
            need += s->arity - s->dim_arity - 1;
            at = end;
            continue;
        }
        if (s) return;
        size_t decl = end;
        while (parser_islands_isl_punct(a, decl, "*") || parser_islands_isl_word(a, decl, "const") || parser_islands_isl_word(a, decl, "volatile")) decl++;
        if (!parser_islands_isl_ident(a, decl) || at == *reported) return;
        if (parser_islands_isl_punct(a, decl + 1, ";") || parser_islands_isl_punct(a, decl + 1, "=") || parser_islands_isl_punct(a, decl + 1, ",") ||
            parser_islands_isl_punct(a, decl + 1, ")") || parser_islands_isl_punct(a, decl + 1, "[") || names_primitive(parser_islands_isl_tok(a, decl))) {
            parser_islands_isl_diag3(c, K_DIAG_UNKNOWN_ARGUMENT_TYPE, parser_islands_isl_tok(a, at), modifier_, name, (keel_slice_char){0});
            *reported = at;
        }
        return;
    }
}


static void parser_islands_unknown_arguments_of_type(Ctx *c, const KAstNode *n) {
    size_t reported = SIZE_MAX;
    for (size_t i = n->first; i < n->end; i++)
        if (i == n->first || (!parser_islands_isl_punct(c->ast, i - 1, ".") && !parser_islands_isl_punct(c->ast, i - 1, "->"))) parser_islands_unknown_argument(c, i, &reported);
}

static void parser_islands_isl_walk(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    size_t reported = SIZE_MAX;
    memcpy(c->locals, c->globals, c->global_count * sizeof *c->globals);
    c->local_count = c->global_count;
    c->depth = 0;
    c->has_target = false;
    c->par_open = c->par_close = 0;
    c->par_count = 0;
    c->later_count = 0;
    c->fn = n;
    c->pending_count = 0;
    c->cap_first = c->cap_end = 0;
    for (size_t i = n->first; i < n->end && !c->failed; i++) {
        if (!parser_islands_isl_live(a, i)) continue;
        if (parser_islands_isl_punct(a, i, "{")) { c->depth++; continue; }
        if (parser_islands_isl_punct(a, i, "}")) {
            while (c->local_count && c->locals[c->local_count - 1].depth >= c->depth) c->local_count--;
            c->depth--;
            while (c->later_count && c->later[c->later_count - 1].depth > c->depth) c->later_count--;
            for (size_t k = 0; k < c->later_count; k++)
                if (c->later[k].shadow.len && c->later[k].shadow_depth > c->depth) c->later[k].shadow = (keel_slice_char){0};
            continue;
        }
        if (!parser_islands_isl_signature_of(n, i) && (parser_islands_isl_word(a, i, "return") || parser_islands_isl_word(a, i, "break") || parser_islands_isl_word(a, i, "continue") ||
                                    parser_islands_isl_word(a, i, "goto")))
            for (size_t k = 0; k < c->later_count; k++)
                if (c->later[k].shadow.len && !c->later[k].told) {
                    parser_islands_isl_diag3(c, K_DIAG_DEFER_LATER_SHADOWED, parser_islands_isl_tok(a, i), c->later[k].shadow, parser_islands_isl_tok(a, i), (keel_slice_char){0});
                    c->later[k].told = true;
                }
        if (parser_islands_isl_punct(a, i, ";")) { c->has_target = false; continue; }
        if (!parser_islands_isl_signature_of(n, i) && parser_islands_isl_punct(a, i, ")")) { parser_islands_column_through_call(c, n, i); continue; }
        if (parser_islands_isl_word(a, i, "constexpr") && !parser_islands_isl_signature_of(n, i)) {
            parser_islands_isl_check_constexpr(c, i, n->end);
            parser_islands_isl_block_constexpr(c, i);
            continue;
        }
        if (!parser_islands_isl_signature_of(n, i) && parser_islands_isl_word(a, i, "else") && i > n->first && !parser_islands_isl_punct(a, i - 1, ";") &&
            !parser_islands_isl_punct(a, i - 1, "}")) {
            parser_islands_else_island(c, n, i);
            continue;
        }

        if (!parser_islands_isl_signature_of(n, i) && parser_islands_isl_word(a, i, "return") && parser_islands_isl_ident(a, i + 1) && parser_islands_isl_punct(a, i + 2, ";")) {
            int x = parser_islands_isl_local_of(c, (Range){ i + 1, i + 2 });
            if (x >= 0 && c->locals[x].local_origin)
                parser_islands_isl_diag3(c, K_DIAG_REGION_ESCAPE, parser_islands_isl_tok(a, i + 1), parser_islands_isl_tok(a, i + 1), (keel_slice_char){0}, (keel_slice_char){0});
        }
        if (!parser_islands_isl_signature_of(n, i) && parser_islands_isl_word(a, i, "return")) parser_islands_isl_check_return(c, i, n->end);
        if (parser_islands_isl_word(a, i, "return") && parser_islands_inside_parallel(c, i)) {
            parser_islands_isl_diag3(c, K_DIAG_RETURN_IN_PARALLEL, parser_islands_isl_tok(a, i), c->par_name, (keel_slice_char){0}, (keel_slice_char){0});
            continue;
        }
        if (!parser_islands_isl_signature_of(n, i) && parser_islands_isl_punct(a, i, "..")) {

            bool open_left = parser_islands_isl_punct(a, i - 1, "(") || parser_islands_isl_punct(a, i - 1, ",") || parser_islands_isl_punct(a, i - 1, ":") ||
                             parser_islands_isl_punct(a, i - 1, "=") || parser_islands_isl_punct(a, i - 1, "[");
            bool open_right = parser_islands_isl_punct(a, i + 1, ")") || parser_islands_isl_punct(a, i + 1, ",") || parser_islands_isl_punct(a, i + 1, ";") ||
                              parser_islands_isl_punct(a, i + 1, "]");
            if (open_left || open_right) {
                size_t j = i;
                for (size_t depth = 0; j-- > n->first; ) {
                    if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}")) depth++;
                    else if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{")) { if (!depth) break; depth--; }
                }
                if (!parser_islands_isl_punct(a, j, "["))
                    parser_islands_isl_diag3(c, K_DIAG_OPEN_RANGE_OUTSIDE_INDEX, parser_islands_isl_tok(a, i), parser_islands_isl_tok(a, i), (keel_slice_char){0}, (keel_slice_char){0});
            }
            continue;
        }
        if (i == n->name_first || !parser_islands_isl_ident(a, i)) continue;
        if (!parser_islands_isl_signature_of(n, i) && !(i > n->first && (parser_islands_isl_punct(a, i - 1, ".") || parser_islands_isl_punct(a, i - 1, "->")))) {
            int x = parser_islands_isl_local_of(c, (Range){ i, i + 1 });

            bool assigned = parser_islands_isl_punct(a, i + 1, "=") && !(i > 0 && parser_islands_isl_punct(a, i - 1, "*"));
            if (x >= 0 && c->locals[x].decl_at != i) {
                if (assigned) {

                    parser_islands_reparent_dependents(c, x);

                    c->locals[x].ndeps = 0;
                    c->locals[x].local_origin = c->locals[x].invalid = false;
                } else if (c->locals[x].invalid && !c->locals[x].told && i >= c->locals[x].invalid_from) {
                    parser_islands_isl_diag3(c, K_DIAG_CHILD_REGION_AFTER_INVALIDATION, parser_islands_isl_tok(a, i), parser_islands_isl_tok(a, i), c->locals[x].invalid_by,
                          (keel_slice_char){0});
                    c->locals[x].told = true;
                }
            }

            if (x >= 0 && (assigned || c->locals[x].decl_at == i) && parser_islands_isl_punct(a, i + 1, "=")) parser_islands_copy_provenance(c, x, i + 2);

            if (x >= 0 && i >= 2 && parser_islands_isl_punct(a, i - 1, "=") && parser_islands_isl_ident(a, i - 2) && parser_islands_isl_punct(a, i + 1, "[")) {
                size_t close = parser_islands_isl_close_bracket(a, i + 1, n->end);
                bool range = false;
                for (size_t j = i + 2; close != SIZE_MAX && j < close; j++) if (parser_islands_isl_punct(a, j, "..")) range = true;
                if (range && close != SIZE_MAX && parser_islands_isl_punct(a, close + 1, ";")) {
                    int parent = x;
                    parser_islands_isl_produce(c, parser_islands_isl_local_of(c, (Range){ i - 2, i - 1 }), &parent, 1);
                }
            }
        }

        if (parser_islands_isl_word(a, i, "fault") && parser_islands_isl_punct(a, i + 1, "(") && i >= 2 && parser_islands_isl_punct(a, i - 1, ".") && parser_islands_isl_ident(a, i - 2)) {
            const KModule *m = parser_islands_isl_module_before_member(a, i);
            size_t close = parser_islands_isl_close_paren(a, i + 1, n->end);
            if (m && k_symtab_same_name(m->name, diag_text("keel.corot")) && close != SIZE_MAX) {
                size_t comma = i + 2;
                for (size_t depth = 0; comma < close; comma++) {
                    if (parser_islands_isl_punct(a, comma, "(") || parser_islands_isl_punct(a, comma, "[")) depth++;
                    else if (parser_islands_isl_punct(a, comma, ")") || parser_islands_isl_punct(a, comma, "]")) depth--;
                    else if (!depth && parser_islands_isl_punct(a, comma, ",")) break;
                }
                long v;
                bool negative = parser_islands_isl_punct(a, comma + 1, "-");
                Range code = { comma + 1 + negative, close };
                if (comma < close && parser_islands_isl_decimal_of(c, code, &v) && (negative || v == 0))
                    parser_islands_isl_diag3(c, K_DIAG_INVALID_FAULT_CODE, parser_islands_isl_tok(a, comma + 1), parser_islands_isl_range_text(a, (Range){ comma + 1, close }),
                          (keel_slice_char){0}, (keel_slice_char){0});
            }
        }
        if (!parser_islands_isl_signature_of(n, i) && parser_islands_isl_c_declares(a, i, n->body_first - 1)) {
            parser_islands_isl_check_name(c, parser_islands_isl_tok(a, i), false, false);
            if (c->later_count) parser_islands_isl_note_shadow(c, parser_islands_isl_tok(a, i));




            size_t ty = i - 1;
            while (ty > n->first && parser_islands_isl_punct(a, ty, "*")) ty--;
            const KSymbol *known = names_resolve(a->symbols, parser_islands_isl_tok(a, i));



            if (!parser_islands_isl_ident(a, ty) && known && known->origin &&
                (known->kind == K_SYM_VARIABLE || known->kind == K_SYM_FUNCTION || known->kind == K_SYM_CONSTANT) &&
                !parser_islands_isl_find_local(c, parser_islands_isl_tok(a, i)))
                parser_islands_isl_diag3(c, K_DIAG_SYMBOL_REDECLARATION, parser_islands_isl_tok(a, i), parser_islands_isl_tok(a, i), parser_islands_isl_tok(a, ty), parser_islands_isl_tok(a, i));
            const Local *had = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, i));
            if (!had || had->global)
                parser_islands_isl_add_local(c, (Local){ .name = parser_islands_isl_tok(a, i), .decl_at = i, .pointers = parser_islands_c_pointers(a, i) });
        }




        if (parser_islands_isl_signature_of(n, i) && parser_islands_isl_c_param_declares(a, i, n->first)) {
            const Local *had = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, i));
            if (!had || had->global)
                parser_islands_isl_add_local(c, (Local){ .name = parser_islands_isl_tok(a, i), .decl_at = i, .pointers = parser_islands_c_pointers(a, i) });
        }
        if (i > n->first && (parser_islands_isl_punct(a, i - 1, ".") || parser_islands_isl_punct(a, i - 1, "->"))) continue;

        KToken t = parser_islands_isl_tok(a, i);
        bool signature = parser_islands_isl_signature_of(n, i);
        if (!signature && parser_islands_isl_word(a, i, "defer")) { parser_islands_defer_island(c, n, i); continue; }
        if (!signature && parser_islands_isl_word(a, i, "extern_c") && (parser_islands_isl_punct(a, i + 1, "{") || parser_islands_isl_punct(a, i + 1, "["))) {

            parser_islands_isl_diag3(c, K_DIAG_NESTED_EXTERN_C, parser_islands_isl_tok(a, i), (keel_slice_char){0}, (keel_slice_char){0}, (keel_slice_char){0});
            size_t b = i + 1;
            while (b < n->end && !parser_islands_isl_punct(a, b, "{")) b++;
            for (size_t depth = 0; b < n->end; b++) {
                if (parser_islands_isl_punct(a, b, "{")) depth++;
                else if (parser_islands_isl_punct(a, b, "}") && --depth == 0) break;
            }
            i = b;
            continue;
        }
        if (!signature && parser_islands_isl_word(a, i, "instance") && parser_islands_isl_ident(a, i + 1) && !parser_islands_isl_punct(a, i + 1, "=")) {
            size_t e = i + 1;
            while (e < n->end && !parser_islands_isl_punct(a, e, ";") && !parser_islands_isl_punct(a, e, "=") && !parser_islands_isl_punct(a, e, "{")) e++;
            if (parser_islands_isl_punct(a, e, ";")) {
                parser_islands_isl_diag3(c, K_DIAG_INSTANCE_OUTSIDE_FILE_SCOPE, parser_islands_isl_tok(a, i), parser_islands_isl_range_text(a, (Range){ i + 1, e }),
                      (keel_slice_char){0}, (keel_slice_char){0});
                i = e;
                continue;
            }
        }
        if (!signature && parser_islands_isl_punct(a, i + 1, "(") && (parser_islands_isl_word(a, i, "foreach") || parser_islands_isl_word(a, i, "walk"))) {
            parser_islands_isl_resolution_begin(c);
            parser_islands_traversal(c, n, i, parser_islands_isl_word(a, i, "walk"));
            parser_islands_isl_resolution_end(c);
            continue;
        }
        if (!signature && parser_islands_isl_word(a, i, "match") && parser_islands_isl_punct(a, i + 1, "(")) {
            size_t close = parser_islands_isl_close_paren(a, i + 1, n->end);

            if (close != SIZE_MAX && parser_islands_isl_punct(a, close + 1, "{")) {
                parser_islands_isl_resolution_begin(c);
                parser_islands_match_island(c, n, i, close);
                parser_islands_isl_resolution_end(c);
                continue;
            }
        }


        if (!signature && parser_islands_isl_word(a, i, "parallel") &&
            (parser_islands_isl_ident(a, i + 1) || parser_islands_isl_punct(a, i + 1, "(") || token_is_number(parser_islands_isl_tok(a, i + 1)))) {
            parser_islands_parallel_island(c, n, i);
            continue;
        }
        if (!signature && parser_islands_worker_flow(c, i)) continue;
        parser_islands_isl_check_uses(c, i);


        if (token_spelled(t, "array") && !parser_islands_isl_punct(a, i + 1, ".")) {
            i = parser_islands_isl_array_decl(c, i, signature);
            continue;
        }
        if (token_spelled(t, "ref") && parser_islands_isl_ident(a, i + 1) &&
            (parser_islands_isl_punct(a, i - 1, "*") || parser_islands_isl_word(a, i - 1, "const") || parser_islands_isl_word(a, i - 1, "volatile"))) {
            Text d = { .ok = true };
            parser_islands_isl_put(&d, parser_islands_isl_tok(a, i + 1).ptr, parser_islands_isl_tok(a, i + 1).len);
            parser_islands_isl_emit(c, K_ISLAND_REF, i, &d);
            if (!signature && !parser_islands_isl_punct(a, i + 2, "="))
                parser_islands_isl_diag3(c, K_DIAG_REF_WITHOUT_INITIALIZER, parser_islands_isl_tok(a, i + 1), parser_islands_isl_tok(a, i + 1), (keel_slice_char){0},
                      (keel_slice_char){0});
            parser_islands_isl_add_local(c, (Local){ .name = parser_islands_isl_tok(a, i + 1), .pointers = 1, .decl_at = i + 1, .is_ref = true });
            continue;
        }


        KLexer lexer;
        TKPpKind pp;
        KSpecifier spec;
        KToken next = {0};
        KToken first = parser_islands_isl_enter(a, i, &lexer, &pp);
        bool scanned = parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp);
        size_t inst_end, after_param;
        if (c->proto_mode && parser_islands_isl_proto_param(c, i, &after_param)) { i = after_param - 1; continue; }
        if (c->inst_mode && !(scanned && spec.kind != K_SPEC_NONE) && (inst_end = parser_islands_inst_spec_end(c, i)) != 0) {


            KToken last = parser_islands_isl_tok(a, inst_end - 1);
            spec = (KSpecifier){ .kind = K_SPEC_MODIFIER, .modifier_name = t,
                                 .text = { (size_t)(last.ptr + last.len - t.ptr), (char *)t.ptr } };
            next = parser_islands_isl_enter(a, inst_end, &lexer, &pp);
            i = parser_islands_isl_declaration(c, i, &spec, &lexer, next, signature, true);
            continue;
        }




        if (scanned && spec.kind == K_SPEC_NAMED_TYPE && spec.text.len == t.len) {
            const Local *shadow = parser_islands_isl_find_local(c, t);
            if (shadow && !shadow->global) scanned = false;
        }
        if (scanned && spec.kind != K_SPEC_NONE) {
            if (spec.kind == K_SPEC_MODIFIER && i > n->first && parser_islands_isl_word(a, i - 1, "restrict"))
                parser_islands_isl_diag3(c, K_DIAG_RESTRICT_ON_CONTAINER, parser_islands_isl_tok(a, i - 1), spec.text, (keel_slice_char){0},
                      (keel_slice_char){0});
            i = parser_islands_isl_declaration(c, i, &spec, &lexer, next, signature, true);
            continue;
        }
        if (!scanned && parser_islands_isl_punct(a, i + 1, "(") == false) {

            const KSymbol *m = names_resolve(a->symbols, t);
            static const char *const arithmetic[] = { "int", "long", "short", "unsigned", "signed", "float", "double" };
            if (m && m->kind == K_SYM_MODIFIER)
                for (size_t k = 0; k < sizeof arithmetic / sizeof *arithmetic; k++)
                    if (parser_islands_isl_word(a, i + 1, arithmetic[k])) {
                        parser_islands_isl_diag3(c, K_DIAG_C_TYPE_AS_ARGUMENT, parser_islands_isl_tok(a, i + 1), parser_islands_isl_tok(a, i), parser_islands_isl_tok(a, i + 1),
                              (keel_slice_char){0});
                        break;
                    }
        }
        if (!scanned && (i == n->first || !parser_islands_isl_punct(a, i - 1, "."))) parser_islands_unknown_argument(c, i, &reported);


        if (!scanned && !c->inst_mode && !c->proto_mode && !parser_islands_isl_punct(a, i + 1, ".") && !parser_islands_isl_punct(a, i + 1, "(") &&
            (i == n->first || parser_islands_isl_punct(a, i - 1, "(") || parser_islands_isl_punct(a, i - 1, ",") || parser_islands_isl_punct(a, i - 1, ";") ||
             parser_islands_isl_punct(a, i - 1, "{") || parser_islands_isl_punct(a, i - 1, "}") || parser_islands_isl_word(a, i - 1, "const") || parser_islands_isl_word(a, i - 1, "volatile"))) {
            const KSymbol *m = parser_islands_isl_ident(a, i) ? names_resolve(a->symbols, t) : NULL;
            const KAst *home = m && m->kind == K_SYM_MODIFIER && m->origin ? m->origin->ast : NULL;
            size_t need = m ? (size_t)(m->arity - m->dim_arity) : 0;
            size_t nm = parser_islands_isl_punct(a, i + 1, "*") ? i + 1 : i + 1;
            while (parser_islands_isl_punct(a, nm, "*")) nm++;
            bool declarator = parser_islands_isl_ident(a, nm) && (parser_islands_isl_punct(a, nm + 1, ";") || parser_islands_isl_punct(a, nm + 1, "=") || parser_islands_isl_punct(a, nm + 1, ",") ||
                                                   parser_islands_isl_punct(a, nm + 1, ")") || parser_islands_isl_punct(a, nm + 1, "["));

            bool bare = nm > i + 1 || !names_resolve(a->symbols, parser_islands_isl_tok(a, i + 1));
            if (home && home != a && need > 0 && declarator && bare && !names_primitive(parser_islands_isl_tok(a, i + 1)) &&
                !token_is_c_word(parser_islands_isl_tok(a, i + 1))) {
                Text want = { .ok = true };
                parser_islands_isl_put_uint(&want, need);
                parser_islands_isl_diag3(c, K_DIAG_MODIFIER_ARGUMENT_COUNT, t, t, parser_islands_isl_keep(c, &want), diag_text("0"));
            }
        }

        bool stmt_start = i == n->body_first + 1 || parser_islands_isl_punct(a, i - 1, ";") || parser_islands_isl_punct(a, i - 1, "{") || parser_islands_isl_punct(a, i - 1, "}");


        if (!signature && stmt_start) {
            size_t second = parser_islands_isl_punct(a, i + 1, "*") ? i + 2 : i + 1;
            if (parser_islands_isl_ident(a, second) && (parser_islands_isl_punct(a, second + 1, ";") || parser_islands_isl_punct(a, second + 1, "=") ||
                                     parser_islands_isl_punct(a, second + 1, ",") || parser_islands_isl_punct(a, second + 1, "["))) {
                KToken nm = parser_islands_isl_tok(a, second);
                const Local *l = parser_islands_isl_find_local(c, nm);
                const KSymbol *sym = l ? NULL : names_resolve(a->symbols, nm);
                bool known = (l && l->spec.kind != K_SPEC_NONE) ||
                             (sym && sym->origin && (sym->kind == K_SYM_VARIABLE || sym->kind == K_SYM_FUNCTION ||
                                                     sym->kind == K_SYM_CONSTANT));
                if (known) parser_islands_isl_diag3(c, K_DIAG_SYMBOL_REDECLARATION, nm, nm, parser_islands_isl_tok(a, i), nm);
            }
        }


        if (!signature && stmt_start && parser_islands_isl_punct(a, i + 1, "=") && parser_islands_isl_ident(a, i + 2) && parser_islands_isl_punct(a, i + 3, ";")) {
            const Local *l = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, i)), *r = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, i + 2));
            if (l && r && l->pointers == 0 && r->pointers == 0 && l->spec.kind != K_SPEC_NONE &&
                r->spec.kind != K_SPEC_NONE && parser_islands_isl_spec_byref(a, &l->spec) && parser_islands_isl_spec_byref(a, &r->spec))
                parser_islands_isl_diag3(c, K_DIAG_BYREF_ASSIGNMENT, parser_islands_isl_tok(a, i), parser_islands_isl_tok(a, i), parser_islands_isl_tok(a, i + 2), (keel_slice_char){0});
        }



        if (parser_islands_isl_punct(a, i + 1, ".") || parser_islands_isl_punct(a, i + 2, ".")) {
            size_t own = parser_islands_isl_own_qualified_name(c, i);
            if (own) { i += own; continue; }
        }
        if (parser_islands_isl_call_at(c, i)) continue;
        if (parser_islands_isl_punct(a, i + 1, ".") && parser_islands_isl_ident(a, i + 2)) {


            size_t qlen = 0;
            const KModule *module_ = parser_islands_isl_module_alias_at(a->symbols, a, i, &qlen);
            if (module_ && parser_islands_isl_punct(a, i + qlen, ".") && parser_islands_isl_ident(a, i + qlen + 1) && !parser_islands_isl_punct(a, i + qlen + 2, "(")) {
                i += parser_islands_isl_qualified_name(c, i, qlen, module_);
                continue;
            }
            if (parser_islands_isl_tag_qualified(c, i)) { i += 2; continue; }
        }
        if (parser_islands_isl_punct(a, i + 1, "(")) continue;

        if (parser_islands_isl_punct(a, i + 1, ":") && (i == n->first || parser_islands_isl_punct(a, i - 1, "{") || parser_islands_isl_punct(a, i - 1, ";") ||
                                     parser_islands_isl_punct(a, i - 1, "}") || parser_islands_isl_punct(a, i - 1, ":")))
            continue;


        if (!signature && !c->inst_mode && (parser_islands_isl_punct(a, i + 1, ".") || parser_islands_isl_punct(a, i + 1, "->")) && parser_islands_isl_ident(a, i + 2) && !parser_islands_isl_punct(a, i + 3, "(")) {
            const Local *l = parser_islands_isl_find_local(c, t);
            if (l && l->spec.kind == K_SPEC_MODIFIER && !l->rank)
                parser_islands_isl_diag3(c, K_DIAG_INSTANCE_FIELD_ACCESS, parser_islands_isl_tok(a, i + 2), parser_islands_isl_tok(a, i + 2), t, l->spec.text);
        }
        if ((parser_islands_isl_punct(a, i + 1, "[") || parser_islands_isl_punct(a, i + 1, ".") || parser_islands_isl_punct(a, i + 1, "->")) && parser_islands_isl_path_forms(c, i)) continue;
        parser_islands_isl_name_island(c, i);
    }
}






static void parser_islands_specifier_island(Ctx *c, size_t i) {
    KAst *a = c->ast;
    KLexer lexer;
    TKPpKind pp;
    KSpecifier spec;
    KToken next = {0};
    KToken first = parser_islands_isl_enter(a, i, &lexer, &pp);
    if (parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE &&
        !(spec.kind == K_SPEC_NAMED_TYPE && names_primitive(spec.type_name)))
        parser_islands_isl_declaration(c, i, &spec, &lexer, next, true, false);
}



static bool parser_islands_opens_parameters(const KAst *a, size_t i, size_t name) {
    return parser_islands_isl_punct(a, i, "(") && i > 0 && (parser_islands_isl_punct(a, i - 1, ")") || i - 1 == name);
}


static size_t parser_islands_parameter_type(const KAst *a, size_t i) {
    while (parser_islands_isl_word(a, i, "const") || parser_islands_isl_word(a, i, "volatile")) i++;
    if (parser_islands_isl_word(a, i, "struct") || parser_islands_isl_word(a, i, "union") || parser_islands_isl_word(a, i, "enum")) i++;
    return i;
}


static void parser_islands_parameter_islands(Ctx *c, size_t first, size_t end, size_t name) {
    KAst *a = c->ast;
    for (size_t i = first; i < end; i++) {
        if (!parser_islands_opens_parameters(a, i, name)) continue;
        size_t close = parser_islands_isl_close_paren(a, i, end), depth = 0;
        if (close == SIZE_MAX) return;
        for (size_t j = i; j < close; j++) {
            if (j > i && (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "["))) depth++;
            else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]")) depth--;
            if (j != i && (depth || !parser_islands_isl_punct(a, j, ","))) continue;
            size_t at = parser_islands_parameter_type(a, j + 1);
            if (at < close && parser_islands_isl_ident(a, at)) parser_islands_specifier_island(c, at);
        }
    }
}

static void parser_islands_isl_struct_fields(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    size_t open = n->first;
    while (open < n->end && !parser_islands_isl_punct(a, open, "{")) open++;
    if (open >= n->end) return;
    for (size_t j = n->first; j < open; j++)
        if (parser_islands_isl_word(a, j, "extent")) return;
    size_t close = open, depth = 0;
    for (; close < n->end; close++) {
        if (parser_islands_isl_punct(a, close, "{")) depth++;
        else if (parser_islands_isl_punct(a, close, "}") && --depth == 0) break;
    }
    if (close >= n->end) return;
    for (size_t i = open + 1; i < close; i++) {
        if (!(parser_islands_isl_punct(a, i - 1, "{") || parser_islands_isl_punct(a, i - 1, ";"))) continue;

        size_t at = i;
        while (parser_islands_isl_word(a, at, "const") || parser_islands_isl_word(a, at, "volatile")) at++;
        if (parser_islands_isl_word(a, at, "struct") || parser_islands_isl_word(a, at, "union") || parser_islands_isl_word(a, at, "enum")) at++;
        if (parser_islands_isl_word(a, at, "array")) at++;
        if (!parser_islands_isl_ident(a, at)) continue;
        parser_islands_specifier_island(c, at);
    }
    parser_islands_parameter_islands(c, open + 1, close, SIZE_MAX);
}



static void parser_islands_isl_typedef_specifier(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    size_t i = n->first;
    while (i < n->end && !parser_islands_isl_word(a, i, "typedef")) i++;
    while (parser_islands_isl_word(a, i + 1, "const") || parser_islands_isl_word(a, i + 1, "volatile")) i++;
    if (++i < n->end && parser_islands_isl_ident(a, i) && !parser_islands_isl_word(a, i, "struct") && !parser_islands_isl_word(a, i, "union") && !parser_islands_isl_word(a, i, "enum"))
        parser_islands_specifier_island(c, i);
    size_t open = n->first;
    while (open < n->end && !parser_islands_isl_punct(a, open, "{")) open++;
    if (open >= n->end && i < n->end) parser_islands_parameter_islands(c, i, n->end, n->name_first);
}



static bool parser_islands_qualified_const(const char *symbol) { return !strncmp(symbol, "const_", 6); }


static Range parser_islands_isl_param_type(const KAst *home, const Param *p) {
    Range r = { p->first, p->end ? p->end - 1 : p->first };
    r.first = p->lead;
    while (r.end > r.first && parser_islands_isl_punct(home, r.end - 1, "*")) r.end--;
    return r;
}



static bool parser_islands_declared_type(const KAst *home, const KAstNode *fn, KToken name, size_t before, keel_slice_char *out) {
    Param p[K_PARAMS_MAX];
    size_t n = parser_islands_isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
    for (size_t k = 0; n != SIZE_MAX && k < n; k++)
        if (p[k].end > p[k].first && k_symtab_same_name(parser_islands_isl_tok(home, p[k].end - 1), name)) {
            Range r = parser_islands_isl_param_type(home, &p[k]);
            if (r.end <= r.first) return false;
            *out = parser_islands_isl_range_text(home, r);
            return true;
        }
    for (size_t j = fn->body_first; j < before && j < fn->body_end; j++) {
        if (!k_symtab_same_name(parser_islands_isl_tok(home, j), name) || !(parser_islands_isl_punct(home, j + 1, "=") || parser_islands_isl_punct(home, j + 1, ";"))) continue;
        size_t st = j;
        while (st > fn->body_first && !parser_islands_isl_punct(home, st - 1, ";") && !parser_islands_isl_punct(home, st - 1, "{") && !parser_islands_isl_punct(home, st - 1, "}"))
            st--;
        size_t e = j;
        while (e > st && parser_islands_isl_punct(home, e - 1, "*")) e--;
        if (e <= st) return false;
        *out = parser_islands_isl_range_text(home, (Range){ st, e });
        return true;
    }
    return false;
}



static bool parser_islands_binder_field(const KAst *home, keel_slice_char b, keel_slice_char field, bool *pointer) {
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *m = parser_islands_isl_node_at(home, i);
        if (m->kind != K_AST_MODIFIER || m->body_first == SIZE_MAX) continue;
        for (size_t j = m->body_first; j + 2 < m->body_end; j++) {
            if (!k_symtab_same_name(parser_islands_isl_tok(home, j), b)) continue;
            if (j > m->body_first && !parser_islands_isl_punct(home, j - 1, ";") && !parser_islands_isl_punct(home, j - 1, "{")) continue;
            if (parser_islands_isl_ident(home, j + 1) && k_symtab_same_name(parser_islands_isl_tok(home, j + 1), field)) { *pointer = false; return true; }
            if (parser_islands_isl_punct(home, j + 1, "*") && parser_islands_isl_ident(home, j + 2) && k_symtab_same_name(parser_islands_isl_tok(home, j + 2), field)) {
                *pointer = true;
                return true;
            }
        }
    }
    return false;
}


static size_t parser_islands_isl_call_args(const KAst *a, size_t open, size_t close, Range *first) {
    size_t n = 0, depth = 0, st = open + 1;
    if (close == open + 1) return 0;
    for (size_t j = open + 1; j <= close; j++) {
        if (j < close && (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{"))) depth++;
        else if (j < close && (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}"))) depth--;
        else if (j == close || (!depth && parser_islands_isl_punct(a, j, ","))) {
            if (n == 0) *first = (Range){ st, j };
            n++;
            st = j + 1;
        }
    }
    return n;
}





static bool parser_islands_compute_surface(Ctx *c, const KAst *home, const KAstNode *fn, int t, Text *why) {
    const KType *k = parser_islands_isl_kt(c, t);
    keel_slice_char binders[8];
    size_t nb = parser_islands_isl_binders_of(home, binders);
    bool is_void[8] = {0}, is_const[8] = {0};
    for (size_t b = 0; b < nb && b < (size_t)k->argc; b++) {
        const char *sym = parser_islands_isl_kt_symbol(c, k->arg[b]);
        is_void[b] = !strcmp(sym, "void");
        is_const[b] = parser_islands_qualified_const(sym);
    }
    Param p[K_PARAMS_MAX];
    size_t np = parser_islands_isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
    for (size_t q = 0; np != SIZE_MAX && q < np; q++) {
        Range r = parser_islands_isl_param_type(home, &p[q]);
        if (r.end != r.first + 1 || p[q].pointer) continue;
        for (size_t b = 0; b < nb; b++)
            if (is_void[b] && k_symtab_same_name(parser_islands_isl_tok(home, r.first), binders[b])) {
                parser_islands_isl_put_str(why, "void-param ");
                parser_islands_isl_put(why, parser_islands_isl_tok(home, p[q].end - 1).ptr, parser_islands_isl_tok(home, p[q].end - 1).len);
                return false;
            }
    }
    if (fn->body_first == SIZE_MAX) return true;
    for (size_t j = fn->body_first; j < fn->body_end; j++) {

        if (parser_islands_isl_ident(home, j) && j > fn->body_first && (parser_islands_isl_punct(home, j - 1, "->") || parser_islands_isl_punct(home, j - 1, ".")) &&
            !parser_islands_isl_punct(home, j + 1, "(")) {
            for (size_t b = 0; b < nb; b++) {
                bool pointer;
                if ((!is_void[b] && !is_const[b]) || !parser_islands_binder_field(home, binders[b], parser_islands_isl_tok(home, j), &pointer)) continue;
                if (is_void[b] && !pointer) {
                    parser_islands_isl_put_str(why, "void-field ");
                    parser_islands_isl_put(why, parser_islands_isl_tok(home, j).ptr, parser_islands_isl_tok(home, j).len);
                    return false;
                }
                if (!is_const[b]) continue;
                size_t after = j + 1;
                if (pointer) {
                    if (!parser_islands_isl_punct(home, after, "[")) continue;
                    after = parser_islands_isl_close_bracket(home, after, fn->body_end);
                    if (after == SIZE_MAX) continue;
                    after++;
                }
                if (parser_islands_isl_assignment_op(home, after) || (j >= 3 && (parser_islands_isl_punct(home, j - 3, "++") || parser_islands_isl_punct(home, j - 3, "--")))) {
                    parser_islands_isl_put_str(why, "const-write ");
                    parser_islands_isl_put(why, parser_islands_isl_tok(home, j).ptr, parser_islands_isl_tok(home, j).len);
                    return false;
                }
            }
            continue;
        }

        if (!parser_islands_isl_ident(home, j) || !parser_islands_isl_punct(home, j + 1, "(")) continue;
        if (j > fn->body_first && parser_islands_isl_punct(home, j - 1, "->")) continue;
        const KAst *callee = home;
        if (j > fn->body_first + 1 && parser_islands_isl_punct(home, j - 1, ".")) {
            if (!parser_islands_isl_ident(home, j - 2)) continue;
            const KModule *m = parser_islands_isl_module_before_member(home, j);
            callee = m ? parser_islands_isl_ast_of(c, m) : NULL;
            if (!callee) continue;
        }
        size_t close = parser_islands_isl_close_paren(home, j + 1, fn->body_end);
        if (close == SIZE_MAX) continue;
        Range first = {0, 0};
        size_t arity = parser_islands_isl_call_args(home, j + 1, close, &first);
        if (!arity) continue;
        while (first.first < first.end && (parser_islands_isl_punct(home, first.first, "&") || parser_islands_isl_punct(home, first.first, "*"))) first.first++;
        if (first.end != first.first + 1 || !parser_islands_isl_ident(home, first.first)) continue;
        keel_slice_char text;
        if (!parser_islands_declared_type(home, fn, parser_islands_isl_tok(home, first.first), j, &text)) continue;
        int saved = c->type_count;
        int obj = parser_islands_isl_kt_from_home(c, home, text, t);
        if (obj >= 0 && parser_islands_isl_kt(c, obj)->kind == KT_MODIFIER && parser_islands_isl_kt(c, obj)->module && parser_islands_isl_ast_of(c, parser_islands_isl_kt(c, obj)->module) == callee) {
            Sig sig = parser_islands_isl_find_verb(callee, parser_islands_isl_tok(home, j), arity);
            const char *inner = NULL;
            if (sig.found && !sig.p[0].is_protocol && !parser_islands_isl_verb_available(c, callee, sig.fn, obj, &inner)) {
                parser_islands_isl_put_str(why, "calls ");
                parser_islands_isl_put_str(why, parser_islands_isl_kt(c, obj)->symbol);
                parser_islands_isl_put_str(why, ".");
                parser_islands_isl_put(why, parser_islands_isl_tok(home, j).ptr, parser_islands_isl_tok(home, j).len);
                parser_islands_isl_put_str(why, "/");
                parser_islands_isl_put_uint(why, arity);
                c->type_count = saved;
                return false;
            }
        }
        c->type_count = saved;
    }
    return true;
}

static bool parser_islands_isl_verb_available(Ctx *c, const KAst *home, const KAstNode *fn, int t, const char **cause) {
    const char *inst = parser_islands_isl_kt_symbol(c, t);
    if (!*inst) return true;
    for (size_t i = 0; i < c->surface_count; i++) {
        Surface *s = &c->surface[i];
        if (s->fn != fn || strcmp(s->inst, inst)) continue;
        *cause = s->cause;
        return s->state != 2;
    }
    if (c->surface_count == K_SURFACE_MAX) return true;
    size_t at = c->surface_count++;
    Surface *s = &c->surface[at];
    memset(s, 0, sizeof *s);
    strncpy(s->inst, inst, sizeof s->inst - 1);
    s->fn = fn;
    Text why = { .ok = true };
    bool ok = parser_islands_compute_surface(c, home, fn, t, &why);
    s = &c->surface[at];
    s->state = ok ? 1 : 2;
    size_t n = why.n < sizeof s->cause - 1 ? why.n : sizeof s->cause - 1;
    memcpy(s->cause, why.s, n);
    s->cause[n] = 0;
    *cause = s->cause;
    return ok;
}


static size_t parser_islands_isl_instances_in(Ctx *c, int t, int *out, size_t n, size_t cap, int depth) {
    if (t < 0 || depth > 8) return n;
    const KType *k = parser_islands_isl_kt(c, t);
    if (k->kind != KT_MODIFIER) return n;

    const char *symbol = k->symbol;
    if (k->module && k->name.len) {
        char prefix[K_SYMBOL_MAX];
        KSymbol modifier_ = { .kind = K_SYM_MODIFIER, .name = k->name, .origin = k->module };
        size_t len = names_mangle(&modifier_, (keel_slice_char){ sizeof prefix, prefix });
        if (len < sizeof prefix) {
            const char *base = symbol;
            while (strncmp(base, prefix, len) || (base[len] && base[len] != '_')) {
                if (!strncmp(base, "const_", 6)) base += 6;
                else if (!strncmp(base, "volatile_", 9)) base += 9;
                else if (!strncmp(base, "atomic_", 7)) base += 7;
                else break;
            }
            if (!strncmp(base, prefix, len) && (!base[len] || base[len] == '_')) symbol = base;
        }
    }
    if (*symbol && n < cap) {
        if (symbol == k->symbol) out[n++] = t;
        else {
            int base = parser_islands_isl_kt_new(c);
            if (base >= 0) {
                *parser_islands_isl_kt(c, base) = *k;
                parser_islands_isl_kt_set_symbol(parser_islands_isl_kt(c, base), symbol, strlen(symbol));
                out[n++] = base;
            }
        }
    }
    for (int i = 0; i < k->argc; i++) n = parser_islands_isl_instances_in(c, k->arg[i], out, n, cap, depth + 1);
    return n;
}


static int parser_islands_isl_kt_deep(Ctx *c, const KType *nodes, int t) {
    int copy = parser_islands_isl_kt_new(c);
    if (copy < 0) return -1;
    c->types[copy] = nodes[t];
    if (nodes[t].kind == KT_MODIFIER)
        for (int i = 0; i < nodes[t].argc; i++) {
            int arg = parser_islands_isl_kt_deep(c, nodes, nodes[t].arg[i]);
            if (arg < 0) return -1;
            c->types[copy].arg[i] = arg;
        }
    if (nodes[t].kind == KT_ARRAY && nodes[t].elem >= 0) c->types[copy].elem = parser_islands_isl_kt_deep(c, nodes, nodes[t].elem);
    return copy;
}




static int parser_islands_isl_local_of(const Ctx *c, Range r) {
    const KAst *a = c->ast;
    while (r.first < r.end && (parser_islands_isl_punct(a, r.first, "&") || parser_islands_isl_punct(a, r.first, "*"))) r.first++;
    if (r.end != r.first + 1 || !parser_islands_isl_ident(a, r.first)) return -1;
    for (size_t i = c->local_count; i-- > 0;)
        if (k_symtab_same_name(c->locals[i].name, parser_islands_isl_tok(a, r.first))) return (int)i;
    return -1;
}

static bool parser_islands_descends(const Ctx *c, int l, int x, int depth) {
    if (depth > 16 || l < 0 || (size_t)l >= c->local_count) return false;
    for (int k = 0; k < c->locals[l].ndeps; k++) {
        int d = c->locals[l].deps[k];
        if (d == x || parser_islands_descends(c, d, x, depth + 1)) return true;
    }
    return false;
}


static void parser_islands_invalidate(Ctx *c, int x, bool self, keel_slice_char by, size_t from) {
    for (size_t l = 0; l < c->local_count; l++)
        if (((int)l == x && self) || parser_islands_descends(c, (int)l, x, 0)) {
            c->locals[l].invalid = true;
            c->locals[l].told = false;
            c->locals[l].invalid_by = by;
            c->locals[l].invalid_from = from;
        }
}


static void parser_islands_isl_produce(Ctx *c, int p, const int *parents, int np) {
    if (p < 0) return;
    Local *l = &c->locals[p];
    l->ndeps = 0;
    l->local_origin = false;
    l->invalid = l->told = false;
    for (int k = 0; k < np && l->ndeps < 8; k++) {
        if (parents[k] < 0 || parents[k] == p) continue;
        l->deps[l->ndeps++] = parents[k];
        if (c->locals[parents[k]].local_origin) l->local_origin = true;
    }
}

static parser_islands_RoleMask parser_islands_role_bit(KRole r) {
    switch (r) {
        case K_ROLE_PARENT: return ROLE_BIT_PARENT;
        case K_ROLE_CHILD: return ROLE_BIT_CHILD;
        case K_ROLE_INVALIDATES: return ROLE_BIT_INVALIDATES;
        case K_ROLE_CONSUMES: return ROLE_BIT_CONSUMES;
        default: return 0;
    }
}

static parser_islands_RoleMask parser_islands_role_collapse(parser_islands_RoleMask m) {
    return (m & ROLE_BIT_INVALIDATES) && (m & ROLE_BIT_CONSUMES) ? m & ~(parser_islands_RoleMask)ROLE_BIT_INVALIDATES : m;
}



static bool parser_islands_role_mask_as_one(parser_islands_RoleMask m, KRole *out) {
    if (!m) { *out = K_ROLE_NONE; return true; }
    if (m & (m - 1)) return false;
    *out = m == ROLE_BIT_PARENT ? K_ROLE_PARENT : m == ROLE_BIT_CHILD ? K_ROLE_CHILD
         : m == ROLE_BIT_INVALIDATES ? K_ROLE_INVALIDATES : K_ROLE_CONSUMES;
    return true;
}



static void parser_islands_split_mask(parser_islands_RoleMask m, KRole *rel, KRole *inv) {
    KRole r;
    if (parser_islands_role_mask_as_one(m & (ROLE_BIT_PARENT | ROLE_BIT_CHILD), &r)) *rel = r;
    if (parser_islands_role_mask_as_one(m & (ROLE_BIT_INVALIDATES | ROLE_BIT_CONSUMES), &r)) *inv = r;
}

static void parser_islands_put_mask(Text *t, parser_islands_RoleMask m) {
    static const struct { parser_islands_RoleMask bit; const char *name; } names[] = {
        { ROLE_BIT_PARENT, "parent" }, { ROLE_BIT_CHILD, "child" },
        { ROLE_BIT_INVALIDATES, "invalidates" }, { ROLE_BIT_CONSUMES, "consumes" },
    };
    bool first = true;
    for (size_t i = 0; i < 4; i++)
        if (m & names[i].bit) { if (!first) parser_islands_isl_put_str(t, " "); parser_islands_isl_put_str(t, names[i].name); first = false; }
}





static size_t parser_islands_verb_role_union(Ctx *c, const KAst *home, keel_slice_char name, size_t arity,
                               parser_islands_RoleMask *p, size_t pn, parser_islands_RoleMask *result, keel_slice_char *names) {
    size_t matches = 0;
    *result = 0;
    for (size_t k = 0; k < pn; k++) p[k] = 0;
    if (!home || !home->symbols) return 0;
    for (size_t i = 0; i < home->symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(home->symbols, i);
        if (s->kind != K_SYM_PROTOCOL) continue;
        bool seen = false;
        for (size_t m = 0; m < matches && m < ROLE_UNION_NAMES_MAX; m++)
            if (k_symtab_same_name(names[m], s->name)) seen = true;
        if (seen) continue;
        KProtocolDecl pd;
        if (!parser_islands_isl_protocol_decl(c, home, s->name, &pd, 0)) continue;
        for (size_t k = 0; k < pd.verb_count; k++) {
            const KProtocolVerb *v = &pd.verbs[k];
            if (!k_symtab_same_name(v->name, name) || v->arity != arity) continue;
            if (matches < ROLE_UNION_NAMES_MAX) names[matches] = pd.name;
            matches++;
            for (size_t j = 0; j < v->arity && j < pn; j++) p[j] |= parser_islands_role_bit(v->roles[j]) | parser_islands_role_bit(v->roles_inv[j]);
            *result |= parser_islands_role_bit(v->result_role);
            break;
        }
    }
    for (size_t k = 0; k < pn; k++) p[k] = parser_islands_role_collapse(p[k]);
    *result = parser_islands_role_collapse(*result);
    return matches;
}





static void parser_islands_roles_of(Ctx *c, const KAst *home, const KAstNode *fn, parser_islands_Roles *out) {
    *out = (parser_islands_Roles){0};
    Param p[K_PARAMS_MAX];
    size_t np = parser_islands_isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX) return;
    bool over_protocol = false;
    size_t arity = 0;
    for (size_t k = 0; k < np; k++) {
        bool solo_inv = p[k].role == K_ROLE_INVALIDATES || p[k].role == K_ROLE_CONSUMES;
        out->p[k] = solo_inv ? K_ROLE_NONE : p[k].role;
        out->inv[k] = solo_inv ? p[k].role : p[k].inv;
        if (p[k].is_protocol) over_protocol = true;
        if (!p[k].is_type) arity++;
    }
    out->n = np;
    for (size_t j = fn->first; j < fn->name_first; j++)
        if (parser_decls_token_role(parser_islands_isl_tok(home, j)) == K_ROLE_CHILD) out->result = K_ROLE_CHILD;
    if (over_protocol) return;

    parser_islands_RoleMask pmask[K_PARAMS_MAX], rmask;
    keel_slice_char names[ROLE_UNION_NAMES_MAX];
    size_t matches = parser_islands_verb_role_union(c, home, parser_islands_isl_tok(home, fn->name_first), arity, pmask, np, &rmask, names);
    if (!matches) return;
    if (matches == 1) {


        bool written = out->result != K_ROLE_NONE;
        for (size_t k = 0; k < np && !written; k++) if (p[k].role != K_ROLE_NONE) written = true;
        if (written) return;
        for (size_t k = 0; k < np; k++) parser_islands_split_mask(pmask[k], &out->p[k], &out->inv[k]);
        { KRole r; if (parser_islands_role_mask_as_one(rmask, &r)) out->result = r; }
        return;
    }


    for (size_t k = 0; k < np; k++)
        if (p[k].role == K_ROLE_NONE) parser_islands_split_mask(pmask[k], &out->p[k], &out->inv[k]);
    if (out->result == K_ROLE_NONE) { KRole r; if (parser_islands_role_mask_as_one(rmask, &r)) out->result = r; }
}




static void parser_islands_isl_check_protocol_roles(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    Param p[K_PARAMS_MAX];
    size_t np = parser_islands_isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX) return;
    size_t arity = 0;
    for (size_t k = 0; k < np; k++) if (!p[k].is_type) arity++;
    KRole written_result = K_ROLE_NONE;
    for (size_t j = fn->first; j < fn->name_first; j++)
        if (parser_decls_token_role(parser_islands_isl_tok(a, j)) == K_ROLE_CHILD) written_result = K_ROLE_CHILD;
    parser_islands_RoleMask pmask[K_PARAMS_MAX], rmask;
    keel_slice_char names[ROLE_UNION_NAMES_MAX];
    size_t matches = parser_islands_verb_role_union(c, a, parser_islands_isl_tok(a, fn->name_first), arity, pmask, np, &rmask, names);
    if (matches < 2) return;
    Text where = { .ok = true };
    bool any = false;
    for (size_t k = 0; k < np; k++) {
        parser_islands_RoleMask missing = pmask[k] & ~parser_islands_role_bit(p[k].role) & ~parser_islands_role_bit(p[k].inv);
        if (!missing) continue;
        if (any) parser_islands_isl_put_str(&where, "; ");
        parser_islands_isl_put_str(&where, "position "); parser_islands_isl_put_uint(&where, k + 1); parser_islands_isl_put_str(&where, " needs "); parser_islands_put_mask(&where, missing);
        any = true;
    }
    parser_islands_RoleMask missing_result = rmask & ~parser_islands_role_bit(written_result);
    if (missing_result) {
        if (any) parser_islands_isl_put_str(&where, "; ");
        parser_islands_isl_put_str(&where, "the result needs "); parser_islands_put_mask(&where, missing_result);
        any = true;
    }
    if (!any) return;
    Text list = { .ok = true };
    for (size_t m = 0; m < matches && m < ROLE_UNION_NAMES_MAX; m++) {
        if (m) parser_islands_isl_put_str(&list, ", ");
        parser_islands_isl_put(&list, names[m].ptr, names[m].len);
    }
    parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_ROLE_AMBIGUOUS, parser_islands_isl_tok(a, fn->name_first), parser_islands_isl_tok(a, fn->name_first),
          parser_islands_isl_keep(c, &list), parser_islands_isl_keep(c, &where));
}


static size_t parser_islands_own_params(Ctx *c, parser_islands_Own *out, KRole *result) {
    *result = K_ROLE_NONE;
    const KAstNode *fn = c->fn;
    if (!fn || fn->kind != K_AST_FUNCTION) return 0;
    Param p[K_PARAMS_MAX];
    size_t np = parser_islands_isl_params_of(c->ast, fn, p, K_PARAMS_MAX, NULL), n = 0;
    if (np == SIZE_MAX) return 0;
    parser_islands_Roles r;
    parser_islands_roles_of(c, c->ast, fn, &r);
    *result = r.result;
    for (size_t k = 0; k < np; k++) {
        if (p[k].is_type || p[k].end < p[k].first + 2) continue;
        for (size_t l = c->local_count; l-- > c->global_count;)
            if (c->locals[l].decl_at == p[k].end - 1) { out[n++] = (parser_islands_Own){ (int)l, r.p[k], r.inv[k], c->locals[l].name }; break; }
    }
    return n;
}


static void parser_islands_reach(const Ctx *c, int l, const parser_islands_Own *own, size_t nown, bool *hit, bool *origin, int depth) {
    if (depth > 16 || l < 0 || (size_t)l >= c->local_count) return;
    for (size_t k = 0; k < nown; k++) if (own[k].local == l) hit[k] = true;
    if (c->locals[l].local_origin) *origin = true;
    for (int k = 0; k < c->locals[l].ndeps; k++) parser_islands_reach(c, c->locals[l].deps[k], own, nown, hit, origin, depth + 1);
}

static void parser_islands_role_missing(Ctx *c, KToken at, const char *what, keel_slice_char sym, const char *role, keel_slice_char on) {
    Text t = { .ok = true };
    parser_islands_isl_put_str(&t, "`");
    parser_islands_isl_put_str(&t, role);
    parser_islands_isl_put_str(&t, "` on ");
    if (on.len) { parser_islands_isl_put_str(&t, "`"); parser_islands_isl_put(&t, on.ptr, on.len); parser_islands_isl_put_str(&t, "`"); }
    else parser_islands_isl_put_str(&t, "the result");
    parser_islands_isl_diag3(c, K_DIAG_ROLE_MISSING, at, diag_text(what), sym, parser_islands_isl_keep(c, &t));
}



static void parser_islands_isl_returned_from(Ctx *c, KToken at, const int *srcs, int ns, bool origin_too) {
    if (c->quiet) return;
    parser_islands_Own own[K_PARAMS_MAX];
    KRole result;
    size_t nown = parser_islands_own_params(c, own, &result);
    bool hit[K_PARAMS_MAX] = {0}, origin = false;
    for (int k = 0; k < ns; k++) parser_islands_reach(c, srcs[k], own, nown, hit, &origin, 0);
    if (origin && origin_too) parser_islands_isl_diag3(c, K_DIAG_REGION_ESCAPE, at, at, (keel_slice_char){0}, (keel_slice_char){0});
    bool any = false;
    for (size_t k = 0; k < nown; k++) {
        if (!hit[k]) continue;
        any = true;
        if (own[k].role != K_ROLE_PARENT) parser_islands_role_missing(c, at, "returns something that comes from", own[k].name, "parent", own[k].name);
    }
    if (any && result != K_ROLE_CHILD)
        for (size_t k = 0; k < nown; k++)
            if (hit[k]) { parser_islands_role_missing(c, at, "returns something that comes from", own[k].name, "child", (keel_slice_char){0}); break; }
}


static void parser_islands_own_invalidation(Ctx *c, KToken at, int x, bool self) {
    parser_islands_Own own[K_PARAMS_MAX];
    KRole result;
    size_t nown = parser_islands_own_params(c, own, &result);
    for (size_t k = 0; k < nown; k++) {
        if (own[k].local != x) continue;
        bool ok = own[k].inv == K_ROLE_CONSUMES || (!self && own[k].inv == K_ROLE_INVALIDATES);
        if (!ok) parser_islands_role_missing(c, at, self ? "consumes" : "invalidates", own[k].name, self ? "consumes" : "invalidates", own[k].name);
    }
}


static bool parser_islands_may_escape(Ctx *c, int x, keel_slice_char *why_param, bool *why_local) {
    parser_islands_Own own[K_PARAMS_MAX];
    KRole result;
    size_t nown = parser_islands_own_params(c, own, &result);
    bool hit[K_PARAMS_MAX] = {0}, origin = c->locals[x].local_origin;
    for (int k = 0; k < c->locals[x].ndeps; k++) parser_islands_reach(c, c->locals[x].deps[k], own, nown, hit, &origin, 0);
    *why_local = origin;
    for (size_t k = 0; k < nown; k++)
        if (hit[k] && (own[k].role != K_ROLE_PARENT || result != K_ROLE_CHILD)) { *why_param = own[k].name; return true; }
    return origin;
}



static void parser_islands_isl_check_return(Ctx *c, size_t i, size_t end) {
    KAst *a = c->ast;
    if (c->quiet) return;
    size_t semi = i + 1;
    for (int depth = 0; semi < end && !(depth == 0 && parser_islands_isl_punct(a, semi, ";")); semi++) {
        if (parser_islands_isl_punct(a, semi, "(") || parser_islands_isl_punct(a, semi, "[") || parser_islands_isl_punct(a, semi, "{")) depth++;
        else if (parser_islands_isl_punct(a, semi, ")") || parser_islands_isl_punct(a, semi, "]") || parser_islands_isl_punct(a, semi, "}")) depth--;
    }
    if (semi >= end || semi == i + 1) return;
    if (semi == i + 2 && parser_islands_isl_ident(a, i + 1)) {
        int x = parser_islands_isl_local_of(c, (Range){ i + 1, i + 2 });
        if (x >= 0 && (size_t)x >= c->global_count) parser_islands_isl_returned_from(c, parser_islands_isl_tok(a, i + 1), c->locals[x].deps, c->locals[x].ndeps, false);
        return;
    }
    if (parser_islands_isl_ident(a, i + 1) && parser_islands_isl_punct(a, i + 2, "[") && parser_islands_isl_close_bracket(a, i + 2, end) == semi - 1) {
        bool range = false;
        for (size_t j = i + 3; j < semi - 1; j++) if (parser_islands_isl_punct(a, j, "..")) range = true;
        int x = parser_islands_isl_local_of(c, (Range){ i + 1, i + 2 });
        if (range && x >= 0) { parser_islands_isl_returned_from(c, parser_islands_isl_tok(a, i + 1), &x, 1, true); return; }
    }
    for (size_t j = i + 1; j < semi; j++) {
        if (parser_islands_isl_punct(a, j, "(") && j > i + 1 && (parser_islands_isl_ident(a, j - 1) || parser_islands_isl_punct(a, j - 1, ")") || parser_islands_isl_punct(a, j - 1, "]"))) {
            size_t close = parser_islands_isl_close_paren(a, j, semi);
            if (close != SIZE_MAX) j = close;
            continue;
        }
        if (!parser_islands_isl_ident(a, j) || parser_islands_isl_punct(a, j - 1, ".") || parser_islands_isl_punct(a, j - 1, "->")) continue;
        if (parser_islands_isl_punct(a, j + 1, ".") || parser_islands_isl_punct(a, j + 1, "->") || parser_islands_isl_punct(a, j + 1, "[")) continue;
        if (parser_islands_isl_punct(a, j - 1, "*") && !(j - 2 > i && (parser_islands_isl_ident(a, j - 2) || parser_islands_isl_punct(a, j - 2, ")") || parser_islands_isl_punct(a, j - 2, "]")))) continue;
        int x = parser_islands_isl_local_of(c, (Range){ j, j + 1 });
        keel_slice_char param = {0};
        bool local = false;
        if (x < 0 || (size_t)x < c->global_count || !parser_islands_may_escape(c, x, &param, &local)) continue;
        Text t = { .ok = true };
        if (local) parser_islands_isl_put_str(&t, "comes from storage local to the function");
        else {
            parser_islands_isl_put_str(&t, "depends on `");
            parser_islands_isl_put(&t, param.ptr, param.len);
            parser_islands_isl_put_str(&t, "`, a parameter the signature leaves without `parent` and `child`");
        }
        parser_islands_isl_diag3(c, K_DIAG_RETURN_MAY_ESCAPE, parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, j), parser_islands_isl_keep(c, &t), (keel_slice_char){0});
        break;
    }
}



static void parser_islands_isl_roles_at_call(Ctx *c, const KAst *home, const Sig *sig, const Range *args, size_t argc, size_t callee,
                          keel_slice_char verb) {
    KAst *a = c->ast;
    if ((c->quiet && !c->probe) || !sig->found) return;
    parser_islands_Roles roles;
    parser_islands_roles_of(c, home, sig->fn, &roles);
    int parents[K_PARAMS_MAX], np = 0;
    for (size_t k = 0; k < argc && k < sig->n; k++) {
        if (roles.p[k] != K_ROLE_PARENT) continue;


        int sym = parser_islands_isl_local_of(c, args[k]);
        CallProbe inner;
        if (sym < 0 && parser_islands_isl_call_probe(c, args[k], &inner)) {
            if (inner.child)
                for (int q = 0; q < inner.np && np < K_PARAMS_MAX; q++) parents[np++] = inner.parents[q];
        } else if (np < K_PARAMS_MAX) {
            parents[np++] = sym;
        }
    }
    if (c->probe) {
        c->probe->np = np;
        memcpy(c->probe->parents, parents, sizeof(int) * (size_t)np);
        c->probe->child = roles.result == K_ROLE_CHILD;
        c->probe->seen = true;
        return;
    }

    size_t from = callee;
    for (size_t k = 0; k < argc; k++)
        if (args[k].end > from) from = args[k].end;
    for (size_t k = 0; k < argc && k < sig->n; k++) {
        int x = parser_islands_isl_local_of(c, args[k]);
        if (x < 0) continue;
        if (roles.inv[k] == K_ROLE_INVALIDATES) { parser_islands_own_invalidation(c, parser_islands_isl_tok(a, callee), x, false); parser_islands_invalidate(c, x, false, verb, from); }
        if (roles.inv[k] == K_ROLE_CONSUMES) { parser_islands_own_invalidation(c, parser_islands_isl_tok(a, callee), x, true); parser_islands_invalidate(c, x, true, verb, from); }
    }
    for (size_t k = 0; k < argc && k < sig->n; k++)
        if (roles.p[k] == K_ROLE_CHILD) parser_islands_isl_produce(c, parser_islands_isl_local_of(c, args[k]), parents, np);
    bool child_return = roles.result == K_ROLE_CHILD;
    if (child_return && callee >= 2 && parser_islands_isl_punct(a, callee - 1, "=") && parser_islands_isl_ident(a, callee - 2))
        parser_islands_isl_produce(c, parser_islands_isl_local_of(c, (Range){ callee - 2, callee - 1 }), parents, np);
    else if (child_return && callee >= 1 && parser_islands_isl_word(a, callee - 1, "return")) {
        size_t stop = c->fn ? c->fn->end : callee, open = callee;
        while (open < stop && !parser_islands_isl_punct(a, open, "(")) open++;
        size_t close = open < stop ? parser_islands_isl_close_paren(a, open, stop) : SIZE_MAX;
        if (close != SIZE_MAX && parser_islands_isl_punct(a, close + 1, ";")) parser_islands_isl_returned_from(c, parser_islands_isl_tok(a, callee), parents, np, true);
    }
}






static void parser_islands_isl_instance_decl(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    keel_slice_char text = parser_islands_isl_range_text(a, (Range){ n->name_first, n->name_end });
    KLexer lexer;
    TKPpKind pp;
    KSpecifier spec;
    KToken next = {0};
    KToken first = parser_islands_isl_enter(a, n->name_first, &lexer, &pp);
    if (!parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) || spec.kind != K_SPEC_MODIFIER ||
        (next.len && next.ptr < text.ptr + text.len)) {
        parser_islands_isl_diag3(c, K_DIAG_INSTANCE_NOT_MODIFIER, parser_islands_isl_tok(a, n->name_first), text, none, none);
        return;
    }
    parser_islands_isl_check_arguments(c, &spec, parser_islands_isl_tok(a, n->name_first));
    const KSymbol *m = names_resolve(a->symbols, spec.modifier_name);
    const KAst *home = m && m->origin ? parser_islands_isl_ast_of(c, m->origin) : NULL;
    if (!home) return;
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *fn = parser_islands_isl_node_at(home, i);
        if ((fn->kind == K_AST_FUNCTION && !fn->is_inline) || fn->kind == K_AST_VARIABLE) return;
    }
    parser_islands_isl_diag3(c, K_DIAG_REDUNDANT_INSTANCE, parser_islands_isl_tok(a, n->first), text, none, none);
}





static bool parser_islands_own_modifier(const KAst *a, size_t j) {
    if (!parser_islands_isl_ident(a, j)) return false;
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *d = parser_islands_isl_node_at(a, k);
        if (d->kind == K_AST_MODIFIER && k_symtab_same_name(parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, d->name_first))) return true;
    }
    return false;
}

static bool parser_islands_type_binder(const KAst *a, KToken t) {
    const KAstNode *m = parser_islands_isl_module_node(a);
    for (size_t k = m->type_first; k < m->type_end; k++) if (parser_islands_isl_ident(a, k) && k_symtab_same_name(parser_islands_isl_tok(a, k), t)) return true;
    return false;
}




static void parser_islands_check_opaque(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    if (fn->body_first == SIZE_MAX) return;
    keel_slice_char names[32];
    size_t nn = 0;
    Param p[K_PARAMS_MAX];
    size_t np = parser_islands_isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    for (size_t k = 0; np != SIZE_MAX && k < np && nn < 32; k++) {
        Range r = parser_islands_isl_param_type(a, &p[k]);
        if (!p[k].is_type && r.end == r.first + 1 && parser_islands_type_binder(a, parser_islands_isl_tok(a, r.first)) && parser_islands_isl_ident(a, p[k].end - 1))
            names[nn++] = parser_islands_isl_tok(a, p[k].end - 1);
    }
    for (size_t j = fn->body_first; j + 1 < fn->body_end && nn < 32; j++) {
        if (!parser_islands_type_binder(a, parser_islands_isl_tok(a, j)) || !(parser_islands_isl_punct(a, j - 1, ";") || parser_islands_isl_punct(a, j - 1, "{") || parser_islands_isl_punct(a, j - 1, "}") ||
                                            parser_islands_isl_punct(a, j - 1, "(")))
            continue;
        size_t d = j + 1;
        while (parser_islands_isl_punct(a, d, "*")) d++;
        if (parser_islands_isl_ident(a, d)) names[nn++] = parser_islands_isl_tok(a, d);
    }
    if (!nn) return;
    for (size_t j = fn->body_first; j < fn->body_end; j++) {
        const char *what = NULL;
        size_t at = j, x = SIZE_MAX;
        if ((parser_islands_isl_word(a, j, "foreach") || parser_islands_isl_word(a, j, "walk")) && parser_islands_isl_punct(a, j + 1, "(")) {
            size_t close = parser_islands_isl_close_paren(a, j + 1, fn->body_end);
            if (close != SIZE_MAX && parser_islands_isl_punct(a, close - 2, ":")) { x = close - 1; what = parser_islands_isl_word(a, j, "foreach") ? "foreach" : "walk"; }
        } else if (parser_islands_isl_word(a, j, "match") && parser_islands_isl_punct(a, j + 1, "(") && parser_islands_isl_punct(a, j + 3, ")")) {
            x = j + 2; what = "match";
        } else if (parser_islands_isl_ident(a, j) && parser_islands_isl_punct(a, j + 1, "[")) {
            size_t close = parser_islands_isl_close_bracket(a, j + 1, fn->body_end);
            for (size_t k = j + 2; close != SIZE_MAX && k < close; k++) if (parser_islands_isl_punct(a, k, "..")) { x = j; what = "range-index"; }
        } else if (parser_islands_isl_ident(a, j) && parser_islands_isl_punct(a, j + 1, "(") &&
                   parser_islands_isl_module_before_member(a, j)) {
            size_t arg = j + 2;
            while (at >= 2 && parser_islands_isl_punct(a, at - 1, ".") && parser_islands_isl_ident(a, at - 2)) at -= 2;
            while (parser_islands_isl_punct(a, arg, "&") || parser_islands_isl_punct(a, arg, "*")) arg++;
            if (parser_islands_isl_punct(a, arg + 1, ",") || parser_islands_isl_punct(a, arg + 1, ")")) { x = arg; what = "qualified call"; }
        } else if (parser_islands_isl_word(a, j, "else") && !parser_islands_isl_punct(a, j - 1, ";") && !parser_islands_isl_punct(a, j - 1, "}")) {
            for (size_t k = j; k > fn->body_first && !parser_islands_isl_punct(a, k - 1, ";") && !parser_islands_isl_punct(a, k - 1, "{"); k--)
                if (parser_islands_isl_punct(a, k, "=") && parser_islands_isl_ident(a, k - 1)) { x = k - 1; what = "else"; break; }
        }
        if (x == SIZE_MAX || !parser_islands_isl_ident(a, x)) continue;
        for (size_t k = 0; k < nn; k++)
            if (k_symtab_same_name(names[k], parser_islands_isl_tok(a, x))) {
                parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_ON_PARAMETER, parser_islands_isl_tok(a, at), diag_text(what), parser_islands_isl_tok(a, x), none);
                break;
            }
    }
}

static void parser_islands_isl_check_generic(Ctx *c) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    const KAstNode *m = parser_islands_isl_module_node(a);



    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_FUNCTION && n->kind != K_AST_MODIFIER) continue;
        size_t end = n->kind == K_AST_FUNCTION && n->body_first != SIZE_MAX ? n->body_first : n->end;
        size_t from = n->kind == K_AST_MODIFIER ? n->name_end : n->first;
        for (size_t j = from; j + 1 < end; j++)
            if (parser_islands_own_modifier(a, j) && parser_islands_own_modifier(a, j + 1)) {
                Text chain = { .ok = true };
                parser_islands_isl_put_range(&chain, a, j, j + 2);
                parser_islands_isl_put_str(&chain, " needs ");
                parser_islands_isl_put(&chain, parser_islands_isl_tok(a, j).ptr, parser_islands_isl_tok(a, j).len);
                parser_islands_isl_put_str(&chain, " ");
                parser_islands_isl_put_range(&chain, a, j, j + 2);
                parser_islands_isl_put_str(&chain, ", and so on");
                parser_islands_isl_diag3(c, K_DIAG_CIRCULAR_GENERIC, parser_islands_isl_tok(a, j), parser_islands_isl_keep(c, &chain), none, none);
                break;
            }
        if (n->kind == K_AST_FUNCTION) parser_islands_check_opaque(c, n);
    }
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (!((n->kind == K_AST_FUNCTION && !n->is_inline && !n->is_draft) || n->kind == K_AST_VARIABLE)) continue;
        bool mentions = false;
        size_t end = n->body_first != SIZE_MAX ? n->body_first : n->end;
        for (size_t j = n->first; j < end && !mentions; j++) {
            if (!parser_islands_isl_ident(a, j)) continue;
            for (size_t k = m->dim_first; k < m->type_end; k++)
                if (parser_islands_isl_ident(a, k) && k_symtab_same_name(parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, k))) mentions = true;
            for (size_t k = 0; k < a->nodes.len && !mentions; k++) {
                const KAstNode *d = parser_islands_isl_node_at(a, k);
                if (d->kind == K_AST_MODIFIER && k_symtab_same_name(parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, d->name_first))) mentions = true;
            }
        }
        if (!mentions)
            parser_islands_isl_diag3(c, K_DIAG_NONPARAMETRIC_OUT_OF_LINE, parser_islands_isl_tok(a, n->name_first), parser_islands_isl_tok(a, n->name_first), none, none);
    }
}



static void parser_islands_isl_check_modifiers(Ctx *c) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_MODIFIER) continue;
        KToken name = parser_islands_isl_tok(a, n->name_first);
        if (token_spelled(name, "instance")) parser_islands_isl_diag3(c, K_DIAG_MODIFIER_NAMED_INSTANCE, name, name, none, none);
        if (!parser_islands_isl_generic(a)) parser_islands_isl_diag3(c, K_DIAG_MODIFIER_OUTSIDE_GENERIC, name, name, none, none);
    }
}



static bool parser_islands_module_generic(const KModule *m) {
    if (!m || !m->ast) return false;
    const KAstNode *n = parser_islands_isl_node_at(m->ast, m->ast->module);
    return n->dim_first != n->type_end;
}


static size_t parser_islands_canonical_names(const KSymbol *sym, const KAst *own, char out[][K_SYMBOL_MAX], size_t cap) {
    char buf[K_SYMBOL_MAX];
    size_t n = names_mangle(sym, (keel_slice_char){ sizeof buf, buf });
    if (n >= sizeof buf || !cap) return 0;
    memcpy(out[0], buf, n);
    out[0][n] = 0;
    size_t count = 1;
    KTagsDecl tags_;
    const KAst *home = sym->origin && sym->origin->ast ? sym->origin->ast : own;
    if (sym->kind == K_SYM_TAGS && home && parser_islands_isl_tags_decl(home, sym->name, &tags_))
        for (size_t k = 0; k < tags_.item_count && count < cap; k++) {
            if (n + 1 + tags_.items[k].len >= K_SYMBOL_MAX) continue;
            memcpy(out[count], buf, n);
            out[count][n] = '_';
            memcpy(out[count] + n + 1, tags_.items[k].ptr, tags_.items[k].len);
            out[count][n + 1 + tags_.items[k].len] = 0;
            count++;
        }
    return count;
}



static void parser_islands_isl_check_collisions(Ctx *c) {
    KAst *a = c->ast;
    const KAstNode *mod = parser_islands_isl_module_node(a);
    keel_slice_char self = parser_islands_isl_range_text(a, (Range){ mod->name_first, mod->name_end });
    const KModule *seen[64];
    size_t ns = 0;
    for (size_t i = 0; i < a->symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(a->symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin && ns < 64) {
            bool dup = false;
            for (size_t k = 0; k < ns; k++) if (seen[k] == s->origin) dup = true;
            if (!dup) seen[ns++] = s->origin;
        }
    }
    for (size_t q = 0; q < ns; q++) {
        const KAst *ma = seen[q]->ast;
        if (!ma || !ma->symbols) continue;
        for (size_t i = 0; i < ma->symbols->len && ns < 64; i++) {
            const KSymbol *s = keel_buffer_KSymbol_ptr(ma->symbols, i);
            if (s->kind != K_SYM_MODULE || !s->origin) continue;
            bool dup = false;
            for (size_t k = 0; k < ns; k++) if (seen[k] == s->origin) dup = true;
            if (!dup) seen[ns++] = s->origin;
        }
    }
    for (size_t i = 0; i < a->symbols->len; i++) {
        const KSymbol *own = keel_buffer_KSymbol_ptr(a->symbols, i);
        if (!own->origin || !k_symtab_same_name(own->origin->name, self) || own->kind == K_SYM_MODULE ||
            own->kind == K_SYM_MODIFIER || own->kind == K_SYM_PROTOCOL)
            continue;
        char mine[K_TAGS_MAX_ITEMS + 1][K_SYMBOL_MAX];
        size_t nm = parser_islands_canonical_names(own, a, mine, K_TAGS_MAX_ITEMS + 1);
        for (size_t q = 0; q < ns; q++) {
            const KModule *m = seen[q];
            if (parser_islands_module_generic(m) || k_symtab_same_name(m->name, self)) continue;
            for (size_t k = 0; k < m->symbol_count; k++) {
                const KSymbol *other = &m->symbols[k];
                if (other->kind == K_SYM_MODIFIER || other->kind == K_SYM_PROTOCOL) continue;
                char theirs[K_TAGS_MAX_ITEMS + 1][K_SYMBOL_MAX];
                size_t nt = parser_islands_canonical_names(other, NULL, theirs, K_TAGS_MAX_ITEMS + 1);
                for (size_t x = 0; x < nm; x++)
                    for (size_t y = 0; y < nt; y++)
                        if (!strcmp(mine[x], theirs[y])) {
                            Text name = { .ok = true };
                            parser_islands_isl_put_str(&name, mine[x]);
                            KToken at = own->name;
                            for (size_t j = 0; j < a->nodes.len; j++) {
                                const KAstNode *d = parser_islands_isl_node_at(a, j);
                                if (d->name_first != d->name_end && k_symtab_same_name(parser_islands_isl_tok(a, d->name_first), own->name))
                                    { at = parser_islands_isl_tok(a, d->name_first); break; }
                            }
                            parser_islands_isl_diag3(c, K_DIAG_SYMBOL_COLLISION, at, parser_islands_isl_keep(c, &name), own->name, m->name);
                        }
            }
        }
    }
}




static void parser_islands_isl_check_alias_types(Ctx *c) {
    KAst *a = c->ast;
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_IMPORT || n->alias == SIZE_MAX) continue;
        KToken alias = parser_islands_isl_tok(a, n->alias);
        const KSymbol *m = NULL;
        for (size_t k = 0; k < a->symbols->len; k++) {
            const KSymbol *s = keel_buffer_KSymbol_ptr(a->symbols, k);
            if (s->kind == K_SYM_MODULE && s->origin && k_symtab_same_name(s->name, alias)) { m = s; break; }
        }
        if (!m) continue;
        for (size_t k = 0; k < a->symbols->len; k++) {
            const KSymbol *s = keel_buffer_KSymbol_ptr(a->symbols, k);
            bool typeish = s->kind == K_SYM_TYPE || s->kind == K_SYM_MODIFIER || s->kind == K_SYM_TAGS ||
                           s->kind == K_SYM_PROTOCOL;
            if (typeish && s->origin != m->origin && k_symtab_same_name(s->name, alias)) {
                parser_islands_isl_diag3(c, K_DIAG_ALIAS_TYPE_COLLISION, alias, alias, s->origin ? s->origin->name : diag_text("this file"),
                      m->origin ? m->origin->name : alias);
                break;
            }
        }
    }
}







static void parser_islands_isl_check_name(Ctx *c, KToken name, bool top, bool function) {
    KAst *a = c->ast;
    keel_slice_char none = {0};

    if ((token_starts_with(name, "keel_") || token_starts_with(name, "KEEL_")) && !parser_islands_isl_module_in_base(a))
        parser_islands_isl_diag3(c, K_DIAG_RESERVED_NAME, name, name, none, none);



    bool verb = function && (token_spelled(name, "win") || token_spelled(name, "fail"));
    bool shadows = token_is_keel_word(name) && !verb;

    for (size_t k = 0; !shadows && k < a->symbols->len; k++) {
        const KSymbol *q = keel_buffer_KSymbol_ptr(a->symbols, k);
        if (q->kind == K_SYM_MODULE && q->origin && k_symtab_same_name(q->name, name)) shadows = true;
    }
    if (shadows) parser_islands_isl_diag3(c, K_DIAG_KEEL_NAME_SHADOWED, name, name, none, none);


    const KAstNode *mod = parser_islands_isl_module_node(a);
    keel_slice_char self = parser_islands_isl_range_text(a, (Range){ mod->name_first, mod->name_end });
    for (size_t k = 0; k < a->symbols->len; k++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(a->symbols, k);
        if ((s->kind == K_SYM_TYPE || s->kind == K_SYM_MODIFIER || s->kind == K_SYM_PROTOCOL || s->kind == K_SYM_TAGS) &&
            s->origin &&
            !k_symtab_same_name(s->origin->name, self) && k_symtab_same_name(s->name, name)) {
            parser_islands_isl_diag3(c, K_DIAG_SHADOWED_INJECTED_NAME, name, name, s->origin->name, none);
            break;
        }
    }
    (void)top;
}



static bool parser_islands_isl_spec_byref(const KAst *a, const KSpecifier *spec) {
    if (parser_islands_isl_is_arena(a, spec)) return true;
    keel_slice_char name = spec->kind == K_SPEC_MODIFIER ? spec->modifier_name : spec->type_name;
    const KSymbol *sym = names_resolve(a->symbols, name);
    const KAst *home = sym && sym->origin && sym->origin->ast ? sym->origin->ast : a;
    if (!sym) return false;
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(home, i);
        if (n->name_first == n->name_end || !k_symtab_same_name(parser_islands_isl_tok(home, n->name_first), sym->name)) continue;
        if (n->kind == K_AST_MODIFIER) return parser_islands_isl_word(home, n->name_end, "byref");
        if (n->kind == K_AST_TYPE)
            for (size_t j = n->name_end; j < n->end; j++) if (parser_islands_isl_word(home, j, "byref")) return true;
    }
    return false;
}





static void parser_islands_isl_check_arguments(Ctx *c, const KSpecifier *spec, KToken at) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    if (spec->kind != K_SPEC_MODIFIER) return;


    {
        KLexer lx;
        TKPpKind pp;
        lexer_init(&lx, spec->text, NULL);
        KToken t = lexer_next(&lx, &pp);
        while (t.len) {
            if (token_is_c_word_named(t, "struct") || token_is_c_word_named(t, "union") || token_is_c_word_named(t, "enum")) {
                t = lexer_next(&lx, &pp);
                if (t.len) t = lexer_next(&lx, &pp);
                continue;
            }
            if (!names_c_arith_word(t) && !token_is_c_word_named(t, "char")) { t = lexer_next(&lx, &pp); continue; }
            KToken run[8];
            size_t n = 0;
            bool arith = false;
            while (t.len && n < 8 && (names_c_arith_word(t) || token_is_c_word_named(t, "char"))) {
                arith = arith || names_c_arith_word(t);
                run[n++] = t;
                t = lexer_next(&lx, &pp);
            }
            const char *kl_ = arith ? names_c_words_primitive(run, n) : NULL;
            if (kl_) {
                keel_slice_char written = { (size_t)(run[n - 1].ptr + run[n - 1].len - run[0].ptr), (char *)run[0].ptr };
                parser_islands_isl_diag3(c, K_DIAG_C_TYPE_SPELLING, at, written, diag_text(kl_), diag_text(kl_));
            }
        }
    }
    for (size_t d = 0; d < spec->dim_count; d++) {
        keel_slice_char t = spec->dims[d];
        while (t.len && t.ptr[0] == ' ') { t.ptr++; t.len--; }
        while (t.len && t.ptr[t.len - 1] == ' ') t.len--;
        long v = -1;
        bool known = parser_islands_isl_digits(t, &v);
        if (!known) {
            const Local *l = parser_islands_isl_find_local(c, t);
            const KSymbol *sym = l ? NULL : names_resolve(a->symbols, t);
            known = l ? l->is_constexpr && parser_islands_isl_digits(l->value, &v) : sym && sym->kind == K_SYM_CONSTANT && parser_islands_isl_digits(sym->value, &v);
        }
        if (!known) parser_islands_isl_diag3(c, K_DIAG_NONCONSTANT_DIM, at, t, spec->text, none);
        else if (v < 1) parser_islands_isl_diag3(c, K_DIAG_DIM_BELOW_ONE, at, t, spec->text, none);
    }
    const KSymbol *m = names_resolve(a->symbols, spec->modifier_name);
    const KAst *home = m && m->origin ? m->origin->ast : NULL;
    if (!home) return;
    const KAstNode *mn = parser_islands_isl_module_node(home);

    size_t dims = 0;
    for (size_t j = mn->dim_first; j < mn->dim_end; j++) if (parser_islands_isl_ident(home, j) && !parser_islands_isl_word(home, j, "dim")) dims++;
    if (home != a && dims != spec->dim_count) {
        Text want = { .ok = true }, got = { .ok = true };
        parser_islands_isl_put_uint(&want, dims);
        parser_islands_isl_put_uint(&got, spec->dim_count);
        keel_slice_char w = parser_islands_isl_keep(c, &want), g = parser_islands_isl_keep(c, &got);
        parser_islands_isl_diag3(c, K_DIAG_MODIFIER_DIMENSION_COUNT, at, spec->modifier_name, w, g);
    }
    size_t tags_ = 0;
    for (size_t j = mn->tags_first; j < mn->tags_end; j++) if (parser_islands_isl_ident(home, j)) tags_++;
    for (size_t k = 0; k < tags_ && k < spec->arg_count; k++) {
        const KSymbol *s = names_resolve(a->symbols, spec->args[k]);
        if (!s || s->kind != K_SYM_TAGS) parser_islands_isl_diag3(c, K_DIAG_UNDECLARED_TAGS, at, spec->args[k], spec->text, none);
    }
}

static void parser_islands_isl_check_declarations(Ctx *c) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    const KAstNode *mod = parser_islands_isl_module_node(a);
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        bool named = n->name_first != n->name_end;

        size_t name_at = named ? n->name_first : n->end;
        bool has_static = false, has_inline = false, has_pub = parser_islands_isl_word(a, n->first, "pub");
        bool has_typedef = false;
        for (size_t j = n->first; j < name_at && j < n->end; j++) {
            if (parser_islands_isl_word(a, j, "static")) has_static = true;
            if (parser_islands_isl_word(a, j, "inline")) has_inline = true;
            if (parser_islands_isl_word(a, j, "typedef")) has_typedef = true;
        }
        if (n->kind == K_AST_FUNCTION || n->kind == K_AST_VARIABLE) {
            if (has_pub && has_static && !has_inline) parser_islands_isl_diag3(c, K_DIAG_PUB_STATIC, parser_islands_isl_tok(a, n->first), none, none, none);
            if (parser_islands_isl_word(a, n->first, "static") && has_inline) parser_islands_isl_diag3(c, K_DIAG_INLINE_WITHOUT_VISIBILITY, parser_islands_isl_tok(a, n->first), none, none, none);
            if (n->kind == K_AST_FUNCTION && has_static && !has_inline && !has_pub && !parser_islands_isl_word(a, n->first, "priv"))
                parser_islands_isl_diag3(c, K_DIAG_STATIC_WITHOUT_VISIBILITY, parser_islands_isl_tok(a, n->first), none, none, none);
        }

        if (has_typedef && mod->dim_first != mod->type_end) {
            for (size_t j = n->first; j + 1 < n->end; j++) {
                if (!parser_islands_isl_word(a, j, "struct") && !parser_islands_isl_word(a, j, "union") && !parser_islands_isl_word(a, j, "enum")) continue;
                size_t b = j + 1;
                if (parser_islands_isl_ident(a, b) && !parser_islands_isl_punct(a, b, "{")) b++;
                if (!parser_islands_isl_punct(a, b, "{")) continue;
                for (size_t k = b + 1; k < n->end; k++) {
                    if (!parser_islands_isl_ident(a, k)) continue;
                    for (size_t m = mod->dim_first; m < mod->type_end; m++)
                        if (parser_islands_isl_ident(a, m) && !parser_islands_isl_word(a, m, "dim") && !parser_islands_isl_word(a, m, "tags") && !parser_islands_isl_word(a, m, "type") &&
                            k_symtab_same_name(parser_islands_isl_tok(a, m), parser_islands_isl_tok(a, k))) {
                            parser_islands_isl_diag3(c, K_DIAG_TYPEDEF_AGGREGATE_OF_BINDER, parser_islands_isl_tok(a, k), parser_islands_isl_tok(a, k), none, none);
                            goto typedef_done;
                        }
                }
            }
        }
        typedef_done:;
        if ((n->kind == K_AST_TYPE || has_typedef) && has_static) parser_islands_isl_diag3(c, K_DIAG_STATIC_ON_TYPE, parser_islands_isl_tok(a, n->first), none, none, none);

        if (n->kind == K_AST_TAGS) {
            if (!named) { parser_islands_isl_diag3(c, K_DIAG_UNNAMED_TAGS, parser_islands_isl_tok(a, n->first), none, none, none); continue; }
            KTagsDecl t;
            if (parser_islands_isl_tags_decl(a, parser_islands_isl_tok(a, n->name_first), &t)) {
                if (!t.item_count) parser_islands_isl_diag3(c, K_DIAG_EMPTY_TAGS, parser_islands_isl_tok(a, n->name_first), parser_islands_isl_tok(a, n->name_first), none, none);
                if (t.has_values && !t.all_values)
                    parser_islands_isl_diag3(c, K_DIAG_PARTIAL_TAG_VALUES, parser_islands_isl_tok(a, n->name_first), parser_islands_isl_tok(a, n->name_first), none, none);
                for (size_t k = 0; k < t.item_count; k++) {
                    long v;
                    keel_slice_char val = t.values[k];
                    if (!val.len) continue;
                    if (val.ptr[0] == '-') { val.ptr++; val.len--; while (val.len && val.ptr[0] == ' ') { val.ptr++; val.len--; } }
                    const KSymbol *sym = parser_islands_isl_digits(val, &v) ? NULL : names_resolve(a->symbols, val);
                    if (!parser_islands_isl_digits(val, &v) && !(sym && sym->kind == K_SYM_CONSTANT))
                        parser_islands_isl_diag3(c, K_DIAG_NONCONSTANT_TAG_VALUE, t.items[k], t.values[k], t.items[k], none);
                }
            }
            for (size_t k = 0; k < i; k++) {
                const KAstNode *o = parser_islands_isl_node_at(a, k);
                if (o->kind == K_AST_TAGS && o->name_first != o->name_end &&
                    k_symtab_same_name(parser_islands_isl_tok(a, o->name_first), parser_islands_isl_tok(a, n->name_first))) {
                    parser_islands_isl_diag3(c, K_DIAG_DUPLICATE_TAGS_NAME, parser_islands_isl_tok(a, n->name_first), parser_islands_isl_tok(a, n->name_first), none, none);
                    break;
                }
            }
        }
        if (!named || n->kind == K_AST_IMPORT || n->kind == K_AST_IMPORT_C || n->kind == K_AST_MODULE ||
            n->kind == K_AST_INSTANCE)
            continue;
        KToken name = parser_islands_isl_tok(a, n->name_first);
        parser_islands_isl_check_name(c, name, true, n->kind == K_AST_FUNCTION);

        for (size_t k = mod->dim_first; k < mod->type_end; k++)
            if (parser_islands_isl_ident(a, k) && k_symtab_same_name(parser_islands_isl_tok(a, k), name))
                parser_islands_isl_diag3(c, K_DIAG_PARAMETER_NAME_REUSE, name, name, none, none);



        if (n->body_first != SIZE_MAX &&
            (parser_islands_isl_punct(a, n->name_first - 1, "(") || (parser_islands_isl_punct(a, n->name_first - 1, "*") && parser_islands_isl_punct(a, n->name_first - 2, "(")))) {
            bool deferred = false, valued = false;
            for (size_t j = n->body_first; j < n->body_end; j++) {
                if (parser_islands_isl_word(a, j, "defer")) deferred = true;
                if (parser_islands_isl_word(a, j, "return") && !parser_islands_isl_punct(a, j + 1, ";")) valued = true;
            }
            if (deferred && valued) parser_islands_isl_diag3(c, K_DIAG_HIDDEN_DECLARATOR, parser_islands_isl_tok(a, n->name_first), parser_islands_isl_tok(a, n->name_first), none, none);
        }
        if (n->kind != K_AST_FUNCTION) continue;
        parser_islands_check_type_params(c, n);

        for (size_t j = n->body_first; n->body_first != SIZE_MAX && j + 1 < n->body_end; j++)
            if (parser_islands_isl_ident(a, j) && parser_islands_isl_punct(a, j - 1, "[") && parser_islands_isl_punct(a, j + 1, "]") && parser_islands_isl_ident(a, j - 2) &&
                parser_islands_isl_c_declares(a, j - 2, n->body_first - 1) && parser_islands_isl_binder_of(a, n, parser_islands_isl_tok(a, j)))
                parser_islands_isl_diag3(c, K_DIAG_BINDER_AS_DIMENSION, parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, j), none, none);
        parser_islands_check_protocol_body(c, n);
        Param p[K_PARAMS_MAX];
        size_t np = parser_islands_isl_params_of(a, n, p, K_PARAMS_MAX, NULL);




        if (n->body_first != SIZE_MAX && np != SIZE_MAX)
            for (size_t k = 0; k < i; k++) {
                const KAstNode *o = parser_islands_isl_node_at(a, k);
                if (o->kind != K_AST_FUNCTION || o->body_first == SIZE_MAX || o->name_first >= o->name_end ||
                    !k_symtab_same_name(parser_islands_isl_tok(a, o->name_first), name))
                    continue;
                Param op[K_PARAMS_MAX];
                size_t onp = parser_islands_isl_params_of(a, o, op, K_PARAMS_MAX, NULL);
                if (onp == np) {
                    parser_islands_isl_diag3(c, K_DIAG_DUPLICATE_VERB_ARITY, name, name, none, none);
                    break;
                }
            }
        for (size_t k = 0; np != SIZE_MAX && k < np; k++) {
            if (p[k].end <= p[k].first) continue;
            KToken pn = parser_islands_isl_tok(a, p[k].end - 1);
            if (parser_islands_isl_ident(a, p[k].end - 1) && !p[k].is_type) {
                parser_islands_isl_check_name(c, pn, false, false);
                for (size_t m = mod->dim_first; m < mod->type_end; m++)
                    if (parser_islands_isl_ident(a, m) && k_symtab_same_name(parser_islands_isl_tok(a, m), pn))
                        parser_islands_isl_diag3(c, K_DIAG_PARAMETER_NAME_REUSE, pn, pn, none, none);
            }

            Range r = parser_islands_isl_param_type(a, &p[k]);
            if (p[k].pointer || p[k].is_type || p[k].is_array || r.end <= r.first) continue;
            KLexer lexer;
            TKPpKind pp;
            KSpecifier spec;
            KToken next = {0};
            KToken first = parser_islands_isl_enter(a, r.first, &lexer, &pp);
            if (parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE &&
                parser_islands_isl_spec_byref(a, &spec))
                parser_islands_isl_diag3(c, K_DIAG_BYREF_PARAM, pn, pn, spec.text, none);
        }
    }

    keel_slice_char self = parser_islands_isl_range_text(a, (Range){ mod->name_first, mod->name_end });
    char names[96][K_SYMBOL_MAX];
    keel_slice_char whose[96];
    size_t nn = 0;
    for (size_t i = 0; i < a->symbols->len && nn < 96; i++) {
        const KSymbol *own = keel_buffer_KSymbol_ptr(a->symbols, i);
        if (!own->origin || !k_symtab_same_name(own->origin->name, self) || own->kind == K_SYM_MODULE) continue;
        char mine[K_TAGS_MAX_ITEMS + 1][K_SYMBOL_MAX];
        size_t nm = parser_islands_canonical_names(own, a, mine, K_TAGS_MAX_ITEMS + 1);
        bool told = false;
        for (size_t x = 0; x < nm && nn < 96; x++) {
            for (size_t y = 0; y < nn && !told; y++)
                if (!strcmp(names[y], mine[x]) && !k_symtab_same_name(whose[y], own->name)) {
                    Text t = { .ok = true };
                    parser_islands_isl_put_str(&t, mine[x]);
                    parser_islands_isl_diag3(c, K_DIAG_CANONICAL_NAME_COLLISION, own->name, parser_islands_isl_keep(c, &t), whose[y], own->name);
                    told = true;
                }
            memcpy(names[nn], mine[x], K_SYMBOL_MAX);
            whose[nn++] = own->name;
        }
    }
}










static void parser_islands_isl_check_constexpr(Ctx *c, size_t kw, size_t end) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t eq = SIZE_MAX, depth = 0;
    for (size_t j = kw + 1; j < end && !(depth == 0 && parser_islands_isl_punct(a, j, ";")); j++) {
        if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{")) depth++;
        else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}")) depth--;
        else if (!depth && parser_islands_isl_punct(a, j, "=")) { eq = j; break; }
    }
    if (eq == SIZE_MAX) return;
    if (parser_islands_isl_punct(a, eq - 1, "]") || parser_islands_isl_punct(a, eq + 1, "{")) {
        parser_islands_isl_diag3(c, K_DIAG_NONSCALAR_CONSTEXPR, parser_islands_isl_tok(a, kw), none, none, none);
        return;
    }
    bool missing = !parser_islands_isl_ident(a, eq - 1);
    bool ambiguous = false;
    if (!missing) {


        bool seen = false;
        for (size_t j = kw + 1; j < eq - 1 && !ambiguous; j++)
            if (parser_islands_isl_ident(a, j)) { if (seen) ambiguous = true; seen = true; }
    }
    if (missing || ambiguous)
        parser_islands_isl_diag3(c, K_DIAG_CONSTEXPR_NAME_MISSING, parser_islands_isl_tok(a, eq - 1), parser_islands_isl_tok(a, eq - 1), none, none);
}




static const KAstNode *parser_islands_protocol_node(const KAst *home, keel_slice_char name, const KAst **where) {
    *where = home;
    const KSymbol *s = home->symbols ? k_symtab_lookup(home->symbols, name) : NULL;
    if (s && s->origin && s->origin->ast) *where = s->origin->ast;
    for (size_t i = 0; i < (*where)->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(*where, i);
        if (n->kind == K_AST_PROTOCOL && k_symtab_same_name(parser_islands_isl_tok(*where, n->name_first), name)) return n;
    }
    return NULL;
}

static bool parser_islands_raw_protocol(const KAst *where, const KAstNode *n, KProtocolDecl *out) {
    size_t kw = n->first;
    while (kw < n->name_first && !parser_islands_isl_word(where, kw, "protocol")) kw++;
    KToken t = parser_islands_isl_tok(where, kw);
    KLexer lexer;
    TKPpKind pp;
    lexer_init(&lexer, (keel_slice_char){ (size_t)(where->source.ptr + where->source.len - t.ptr), (char *)t.ptr }, NULL);
    KToken first = lexer_next(&lexer, &pp), next;
    KSymbol scratch[2];
    KSymbolTable none;
    k_symtab_init(&none, scratch, 2);
    return parser_decls_decl_protocol(&lexer, first, &none, out, &next, &pp);
}


static bool parser_islands_reaches(const KAst *home, keel_slice_char name, keel_slice_char target, int depth) {
    if (depth > 8) return true;
    const KAst *where;
    const KAstNode *n = parser_islands_protocol_node(home, name, &where);
    KProtocolDecl pd;
    if (!n || !parser_islands_raw_protocol(where, n, &pd)) return false;
    for (size_t k = 0; k < pd.component_count; k++)
        if (k_symtab_same_name(pd.components[k], target) || parser_islands_reaches(where, pd.components[k], target, depth + 1)) return true;
    return false;
}

static void parser_islands_isl_check_protocols(Ctx *c) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_PROTOCOL) continue;
        KProtocolDecl pd;
        if (!parser_islands_raw_protocol(a, n, &pd)) continue;
        bool sound = true;
        for (size_t k = 0; k < pd.component_count; k++) {
            const KAst *where;
            if (!parser_islands_protocol_node(a, pd.components[k], &where)) {
                parser_islands_isl_diag3(c, K_DIAG_UNKNOWN_PROTOCOL, pd.components[k], pd.components[k], none, none);
                sound = false;
            } else if (parser_islands_reaches(a, pd.components[k], pd.name, 0) || k_symtab_same_name(pd.components[k], pd.name)) {
                parser_islands_isl_diag3(c, K_DIAG_CIRCULAR_PROTOCOL, pd.components[k], pd.name, pd.components[k], none);
                sound = false;
            }
        }

        for (size_t k = 0; k < pd.assoc_count; k++) {
            size_t uses = 0;
            for (size_t j = n->name_end; j < n->end; j++)
                if (parser_islands_isl_ident(a, j) && k_symtab_same_name(parser_islands_isl_tok(a, j), pd.assoc[k]) && !parser_islands_isl_word(a, j - 1, "type")) uses++;
            if (!uses) parser_islands_isl_diag3(c, K_DIAG_ASSOCIATED_TYPE_UNBOUND, pd.assoc[k], pd.assoc[k], pd.name, none);
        }
        if (!sound) continue;
        KProtocolDecl all;
        if (!parser_islands_isl_protocol_decl(c, a, pd.name, &all, 0)) continue;

        for (size_t x = 0; x < all.verb_count; x++)
            for (size_t y = x + 1; y < all.verb_count; y++) {
                const KProtocolVerb *p = &all.verbs[x], *q = &all.verbs[y];
                if (!k_symtab_same_name(p->name, q->name) || p->arity != q->arity) continue;
                bool differ = p->receiver != q->receiver || p->result_role != q->result_role ||
                              !k_symtab_same_name(p->returns, q->returns);
                for (size_t r = 0; r < p->arity && r < K_PROTOCOL_MAX_PARAMS; r++) if (p->roles[r] != q->roles[r]) differ = true;
                if (differ) {
                    parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_VERB_CONFLICT, parser_islands_isl_tok(a, n->name_first), p->name, pd.name, none);
                    x = all.verb_count;
                    break;
                }
            }
    }
}









static void parser_islands_check_type_params(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    const KAstNode *mod = parser_islands_isl_module_node(a);
    Param p[K_PARAMS_MAX];
    size_t np = parser_islands_isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX) return;
    bool selects = false, covered[8] = {0};
    for (size_t k = 0; k < np; k++) {
        if (!p[k].is_type) continue;
        KToken x = parser_islands_isl_tok(a, p[k].end - 1);
        size_t b = 0;
        bool binder = false;
        for (size_t j = mod->type_first; j < mod->type_end; j++) {
            if (!parser_islands_isl_ident(a, j)) continue;
            if (k_symtab_same_name(parser_islands_isl_tok(a, j), x)) { binder = true; if (b < 8) covered[b] = true; }
            b++;
        }
        if (binder) { selects = true; continue; }
        const KSymbol *s = names_resolve(a->symbols, x);
        if (names_primitive(x) || (s && (s->kind == K_SYM_TYPE || s->kind == K_SYM_MODIFIER || s->kind == K_SYM_TAGS))) {
            parser_islands_isl_diag3(c, K_DIAG_TYPE_PARAM_SHADOWS_TYPE, x, x, none, none);
            continue;
        }
        size_t end = fn->body_end != SIZE_MAX ? fn->body_end : fn->end;
        for (size_t j = fn->first; j < end; j++) {
            if (j == p[k].end - 1 || !parser_islands_isl_ident(a, j) || !k_symtab_same_name(parser_islands_isl_tok(a, j), x)) continue;
            bool body = fn->body_first != SIZE_MAX && j > fn->body_first;
            bool ok = body ? (parser_islands_isl_punct(a, j - 1, "(") && parser_islands_isl_punct(a, j + 1, ")") &&
                              (parser_islands_isl_word(a, j - 2, "sizeof") || parser_islands_isl_word(a, j - 2, "alignof") || parser_islands_isl_word(a, j - 2, "_Alignof")))
                           : parser_islands_isl_punct(a, j + 1, "*");
            if (ok && body) {
                size_t open = j;
                for (size_t depth = 0; open > fn->body_first; open--) {
                    if (parser_islands_isl_punct(a, open, "]")) depth++;
                    else if (parser_islands_isl_punct(a, open, "[")) { if (!depth) { ok = false; break; } depth--; }
                    else if (parser_islands_isl_punct(a, open, ";") || parser_islands_isl_punct(a, open, "{")) break;
                }
            }
            if (!ok) { parser_islands_isl_diag3(c, K_DIAG_TYPE_PARAM_OUTSIDE_SIZE, parser_islands_isl_tok(a, j), x, x, x); break; }
        }
    }
    if (!selects) return;
    size_t b = 0;
    bool partial = mod->dim_first != mod->dim_end || mod->tags_first != mod->tags_end;
    for (size_t j = mod->type_first; j < mod->type_end; j++)
        if (parser_islands_isl_ident(a, j)) { if (b < 8 && !covered[b]) partial = true; b++; }
    if (partial) parser_islands_isl_diag3(c, K_DIAG_PARTIAL_INSTANCE_SELECTION, parser_islands_isl_tok(a, fn->name_first), parser_islands_isl_tok(a, fn->name_first), none, none);
}



static void parser_islands_check_protocol_body(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    Param p[K_PARAMS_MAX];
    size_t np = parser_islands_isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX || fn->body_first == SIZE_MAX) return;
    for (size_t k = 0; k < np; k++) {
        if (!p[k].is_protocol) continue;
        KProtocolDecl pd;
        if (!parser_islands_isl_protocol_decl(c, a, p[k].base, &pd, 0)) continue;
        KToken x = parser_islands_isl_tok(a, p[k].end - 1);
        for (size_t j = fn->body_first; j < fn->body_end; j++) {
            if (!parser_islands_isl_ident(a, j) || !parser_islands_isl_punct(a, j + 1, "(") || parser_islands_isl_punct(a, j - 1, ".") || parser_islands_isl_punct(a, j - 1, "->")) continue;
            size_t arg = j + 2;
            while (parser_islands_isl_punct(a, arg, "&") || parser_islands_isl_punct(a, arg, "*")) arg++;
            if (!k_symtab_same_name(parser_islands_isl_tok(a, arg), x) || !(parser_islands_isl_punct(a, arg + 1, ",") || parser_islands_isl_punct(a, arg + 1, ")"))) continue;
            size_t close = parser_islands_isl_close_paren(a, j + 1, fn->body_end);
            Range first;
            size_t arity = close == SIZE_MAX ? 0 : parser_islands_isl_call_args(a, j + 1, close, &first);
            bool known = false;
            for (size_t v = 0; v < pd.verb_count; v++)
                if (k_symtab_same_name(pd.verbs[v].name, parser_islands_isl_tok(a, j)) && pd.verbs[v].arity == arity) known = true;
            if (!known) parser_islands_isl_diag3(c, K_DIAG_VERB_NOT_IN_PROTOCOL, parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, j), p[k].base, (keel_slice_char){0});
        }
    }
}



static size_t parser_islands_block_end(const KAst *a, size_t open, size_t end) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_BRACE);
    for (size_t j = open; j < end; j++) {
        KLexeme l = *keel_buffer_KLexeme_ptr(&a->tokens, j);
        group_depth_feed(&gd, l.token, l.pp_kind);
        if (gd.depth == 0 && parser_islands_isl_punct(a, j, "}")) return j;
    }
    return end;
}





static void parser_islands_isl_check_jumps(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    if (fn->body_first == SIZE_MAX) return;
    for (size_t d = fn->body_first; d < fn->body_end; d++) {
        if (!parser_islands_isl_word(a, d, "defer")) continue;
        size_t open = parser_islands_isl_enclosing_brace(a, fn->body_first, d);
        if (open == SIZE_MAX) continue;
        size_t close = parser_islands_block_end(a, open, fn->body_end);
        const char *ctl = parser_islands_isl_control_before(a, fn->body_first, open);
        bool sw = ctl && !strcmp(ctl, "switch");
        for (size_t j = d + 1; j < close; j++) {
            if (parser_islands_isl_enclosing_brace(a, fn->body_first, j) != open) continue;
            if (sw && (parser_islands_isl_word(a, j, "case") || (parser_islands_isl_word(a, j, "default") && parser_islands_isl_punct(a, j + 1, ":")))) {
                parser_islands_isl_diag3(c, K_DIAG_JUMP_OVER_DEFER, parser_islands_isl_tok(a, j), parser_islands_isl_tok(a, j), (keel_slice_char){0}, (keel_slice_char){0});
                continue;
            }
            if (!parser_islands_isl_ident(a, j) || !parser_islands_isl_punct(a, j + 1, ":") || parser_islands_isl_punct(a, j + 2, ":")) continue;
            if (!(parser_islands_isl_punct(a, j - 1, ";") || parser_islands_isl_punct(a, j - 1, "{") || parser_islands_isl_punct(a, j - 1, "}"))) continue;
            for (size_t g = fn->body_first; g + 1 < fn->body_end; g++)
                if (parser_islands_isl_word(a, g, "goto") && k_symtab_same_name(parser_islands_isl_tok(a, g + 1), parser_islands_isl_tok(a, j)) && (g < open || g > close))
                    parser_islands_isl_diag3(c, K_DIAG_JUMP_OVER_DEFER, parser_islands_isl_tok(a, g), parser_islands_isl_tok(a, j), (keel_slice_char){0}, (keel_slice_char){0});
        }
    }
}




static bool parser_islands_binder_by_value(const KAst *home, keel_slice_char b) {
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *m = parser_islands_isl_node_at(home, i);
        if (m->kind != K_AST_MODIFIER || m->body_first == SIZE_MAX) continue;
        for (size_t j = m->body_first; j + 1 < m->body_end; j++)
            if (k_symtab_same_name(parser_islands_isl_tok(home, j), b) && parser_islands_isl_ident(home, j + 1) &&
                (j == m->body_first || parser_islands_isl_punct(home, j - 1, ";") || parser_islands_isl_punct(home, j - 1, "{")))
                return true;
    }
    return false;
}



static bool parser_islands_holds(const KAst *a, keel_slice_char text, keel_slice_char target, Text *chain, int depth) {
    if (depth > 8) return false;
    KLexer lexer;
    TKPpKind pp;
    KSpecifier spec;
    KToken next = {0};
    KToken first = parser_islands_isl_enter_text(text, &lexer, &pp);
    if (token_spelled(first, "struct")) first = lexer_next(&lexer, &pp);
    if (!first.len || !token_is_ident(first)) return false;
    if (!parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) || spec.kind == K_SPEC_NONE)
        return k_symtab_same_name(first, target);
    if (spec.kind == K_SPEC_NAMED_TYPE) return k_symtab_same_name(spec.type_name, target);
    const KSymbol *m = names_resolve(a->symbols, spec.modifier_name);
    const KAst *home = m && m->origin ? m->origin->ast : NULL;
    if (!home) return false;
    keel_slice_char binders[8];
    size_t nb = parser_islands_isl_binders_of(home, binders);
    for (size_t k = 0; k < nb && k < spec.arg_count; k++)
        if (parser_islands_binder_by_value(home, binders[k]) && parser_islands_holds(a, spec.args[k], target, chain, depth + 1)) {
            parser_islands_isl_put_str(chain, " \xe2\x86\x92 ");
            parser_islands_isl_put(chain, spec.text.ptr, spec.text.len);
            return true;
        }
    return false;
}



static void parser_islands_isl_check_layout(Ctx *c) {
    KAst *a = c->ast;
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = parser_islands_isl_node_at(a, i);
        if (n->kind != K_AST_TYPE || n->body_first == SIZE_MAX || n->name_first == n->name_end) continue;
        KToken self = parser_islands_isl_tok(a, n->name_first);
        for (size_t f = n->body_first; f < n->body_end; ) {
            size_t e = f, depth = 0;
            while (e < n->body_end && !(depth == 0 && parser_islands_isl_punct(a, e, ";"))) {
                if (parser_islands_isl_punct(a, e, "(") || parser_islands_isl_punct(a, e, "[") || parser_islands_isl_punct(a, e, "{")) depth++;
                else if (parser_islands_isl_punct(a, e, ")") || parser_islands_isl_punct(a, e, "]") || parser_islands_isl_punct(a, e, "}")) depth--;
                e++;
            }
            size_t start = f;
            if (parser_islands_isl_punct(a, start, "{")) start++;
            KLexer lexer;
            TKPpKind pp;
            KSpecifier spec;
            KToken next = {0};
            KToken first = start < e ? parser_islands_isl_enter(a, start, &lexer, &pp) : (KToken){0};
            if (first.len && token_is_ident(first) &&
                parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind == K_SPEC_MODIFIER &&
                !token_is_punct(next, "*")) {
                Text chain = { .ok = true };
                if (parser_islands_holds(a, spec.text, self, &chain, 0)) {
                    Text all = { .ok = true };
                    parser_islands_isl_put(&all, self.ptr, self.len);
                    parser_islands_isl_put(&all, chain.s, chain.n);
                    parser_islands_isl_put_str(&all, " \xe2\x86\x92 ");
                    parser_islands_isl_put(&all, self.ptr, self.len);
                    parser_islands_isl_diag3(c, K_DIAG_LAYOUT_CYCLE, first, parser_islands_isl_keep(c, &all), (keel_slice_char){0}, (keel_slice_char){0});
                }
            }
            f = e + 1;
        }
    }
}







static size_t parser_islands_isl_array_decl(Ctx *c, size_t i, bool signature) {
    KAst *a = c->ast;
    if (i + 1 >= a->tokens.len) return i;
    KLexer lexer;
    TKPpKind pp;
    KToken next = {0}, first = parser_islands_isl_enter(a, i + 1, &lexer, &pp);
    keel_slice_char element;
    if (!parser_declarator_argument(&lexer, first, a->symbols, &element, &next, &pp)) return i;
    size_t last = parser_islands_isl_index_at(a, i + 1, next.len ? next.ptr : a->source.ptr + a->source.len) - 1;


    KLexer look;
    KSpecifier spec;
    KToken after_type = {0}, head = parser_islands_isl_enter(a, i + 1, &look, &pp);
    if (token_is_ident(head) && parser_declarator_known_type(&look, head, a->symbols, &spec, &after_type, &pp) &&
        spec.kind != K_SPEC_NONE)
        parser_islands_isl_declaration(c, i + 1, &spec, &look, after_type, signature, false);

    const char *source_end = a->source.ptr + a->source.len;
    for (KToken d = next; d.len; ) {
        KDeclarator decl;
        KToken after;
        if (!(token_is_punct(d, "*") || token_is_ident(d))) break;
        if (!parser_declarator_scan(&lexer, d, &decl, &after, &pp) || !decl.name.len ||
            !decl.has_array_suffix || decl.parenthesized) break;
        const char *dims = decl.name.ptr + decl.name.len, *end = after.len ? after.ptr : source_end;
        Text t = { .ok = true };
        parser_islands_isl_put(&t, decl.name.ptr, decl.name.len);
        parser_islands_isl_put_str(&t, " ");
        parser_islands_isl_put_source(&t, dims, end);
        parser_islands_isl_emit(c, K_ISLAND_ARRAY, i, &t);
        if (signature) {

            const char *p = dims, *q = end;
            while (p < q && (*p == ' ' || *p == '[')) p++;
            bool empty = p < q && *p == ']';
            bool binder_written = q - p >= 6 && !memcmp(p, "size_t", 6);
            if (empty)
                parser_islands_isl_diag3(c, K_DIAG_ARRAY_PARAMETER_WITHOUT_DIMENSION, decl.name, decl.name, (keel_slice_char){0},
                      (keel_slice_char){0});
            else if (parser_islands_isl_rank_of(dims, end) == 1 && !binder_written)
                parser_islands_isl_diag3(c, K_DIAG_ARRAY_1D_AS_PARAMETER, decl.name, decl.name, (keel_slice_char){ (size_t)(end - dims), (char *)dims },
                      (keel_slice_char){0});
        }
        parser_islands_isl_add_local(c, (Local){ .name = decl.name, .pointers = decl.pointer_depth + 1,
                              .decl_at = parser_islands_isl_index_at(a, i, decl.name.ptr), .rank = parser_islands_isl_rank_of(dims, end),
                              .element = element, .dims = { (size_t)(end - dims), (char *)dims },

                              .local_origin = !signature && c->depth > 0 && !(i > 0 && parser_islands_isl_word(a, i - 1, "static")) });
        if (token_is_punct(after, "=")) {
            static const char *const stops[] = { ",", ";" };
            size_t which;
            KToken value = lexer_next(&lexer, &pp);
            parser_scan_opaque_until(&lexer, value, stops, 2, &which, &after, &pp);
        }
        if (signature || !token_is_punct(after, ",")) break;
        d = lexer_next(&lexer, &pp);
    }
    return last;
}


static void parser_islands_check_inverted(Ctx *c, KToken name, size_t open, size_t range, size_t close) {
    const KAst *a = c->ast;
    long low, high;
    if (range > open + 1 && range + 1 < close &&
        parser_islands_isl_decimal_of(c, (Range){ open + 1, range }, &low) && parser_islands_isl_decimal_of(c, (Range){ range + 1, close }, &high) &&
        low > high + (token_is_inclusive_dots(parser_islands_isl_tok(a, range)) ? 1 : 0))
        parser_islands_isl_diag3(c, K_DIAG_INVERTED_RANGE_INDEX, name,
              (keel_slice_char){ (size_t)(parser_islands_isl_tok(a, close).ptr - parser_islands_isl_tok(a, open).ptr) - 1, parser_islands_isl_tok(a, open).ptr + 1 },
              (keel_slice_char){0}, (keel_slice_char){0});
}



static bool parser_islands_isl_container_verb_in(const char *prefix, const KType *k, const KAst *home, keel_slice_char verb, size_t arity, Text *tx,
                           bool *adapt) {
    Sig sig = parser_islands_isl_find_verb(home, verb, arity);
    if (!sig.found || !*prefix) return false;
    parser_islands_isl_put_str(tx, prefix);
    parser_islands_isl_put_str(tx, "_");
    parser_islands_isl_put(tx, verb.ptr, verb.len);


    if (sig.rank_binder >= 0) return false;
    if (sig.overloaded && arity > 1) parser_islands_isl_put_uint(tx, arity - 1);
    if (sig.n && sig.p[0].pointer && k->pointers == 0 && k->lvalue) *adapt = true;
    return true;
}

static bool parser_islands_isl_container_verb(const KType *k, const KAst *home, keel_slice_char verb, size_t arity, Text *tx,
                           bool *adapt) {
    return parser_islands_isl_container_verb_in(k->symbol, k, home, verb, arity, tx, adapt);
}






static size_t parser_islands_index_group(Ctx *c, size_t i, size_t open, bool *any) {
    KAst *a = c->ast;
    size_t close = parser_islands_isl_close_bracket(a, open, a->tokens.len);
    if (close == SIZE_MAX) return a->tokens.len;
    KToken name = parser_islands_isl_tok(a, i);
    int t = parser_islands_isl_type_of(c, (Range){ i, open });
    if (t < 0) return close + 1;
    const KType *k = parser_islands_isl_kt(c, t);
    if (k->c_rank > 0) return close + 1;
    keel_slice_char path = { (size_t)(parser_islands_isl_tok(a, open - 1).ptr + parser_islands_isl_tok(a, open - 1).len - name.ptr), name.ptr };
    keel_slice_char none = {0};

    size_t commas = 0, range = SIZE_MAX, depth = 0;
    for (size_t j = open + 1; j < close; j++) {
        if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{")) depth++;
        else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}")) depth--;
        else if (depth == 0 && parser_islands_isl_punct(a, j, ",")) commas++;
        else if (depth == 0 && parser_islands_isl_punct(a, j, "..") && range == SIZE_MAX) range = j;
    }



    for (size_t o = close + 1; range == SIZE_MAX && parser_islands_isl_punct(a, o, "["); ) {
        size_t next = parser_islands_isl_close_bracket(a, o, a->tokens.len);
        if (next == SIZE_MAX) break;
        for (size_t j = o + 1, d = 0; j < next; j++) {
            if (parser_islands_isl_punct(a, j, "(") || parser_islands_isl_punct(a, j, "[") || parser_islands_isl_punct(a, j, "{")) d++;
            else if (parser_islands_isl_punct(a, j, ")") || parser_islands_isl_punct(a, j, "]") || parser_islands_isl_punct(a, j, "}")) d--;
            else if (d == 0 && parser_islands_isl_punct(a, j, "..") && j > o + 1 && j + 1 == next)
                parser_islands_isl_diag3(c, K_DIAG_OPEN_RANGE_INDEX_ON_COMPLEX_PATH, name,
                      (keel_slice_char){ (size_t)(parser_islands_isl_tok(a, next).ptr - parser_islands_isl_tok(a, o).ptr) + 1, parser_islands_isl_tok(a, o).ptr }, none, none);
        }
        o = next + 1;
    }

    Text tx = { .ok = true };
    if (k->kind == KT_ARRAY) {
        if (range != SIZE_MAX) {


            parser_islands_check_inverted(c, name, open, range, close);
            const char *elem = parser_islands_isl_kt_symbol(c, k->elem);
            if (commas || !*elem) return close + 1;
            keel_slice_char group = { (size_t)(parser_islands_isl_tok(a, close).ptr - parser_islands_isl_tok(a, open).ptr) + 1, parser_islands_isl_tok(a, open).ptr };
            if (k->rank > 1) {
                parser_islands_isl_diag3(c, K_DIAG_FLAT_VIEW_OF_N_DIM_ARRAY, name, diag_text("as_slice"), group, k->dims);
                return close + 1;
            }
            const KModule *am = parser_islands_isl_module_by_name(a->symbols, "keel.array");
            Sig sig = am && parser_islands_isl_ast_of(c, am) ? parser_islands_isl_find_verb(parser_islands_isl_ast_of(c, am), diag_text("as_slice"), 3) : (Sig){0};
            if (!sig.found) {
                parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, name, path, diag_text("Sliceable"), diag_text("length, as_slice"));
                return close + 1;
            }


            int inst = parser_islands_isl_kt_new(c);
            if (inst >= 0) {
                parser_islands_isl_kt(c, inst)->kind = KT_MODIFIER;
                parser_islands_isl_kt(c, inst)->module = am;
                parser_islands_isl_kt(c, inst)->argc = 1;
                parser_islands_isl_kt(c, inst)->arg[0] = k->elem;
                Text own = { .ok = true };
                parser_islands_isl_put_module_prefix(&own, parser_islands_isl_ast_of(c, am));
                parser_islands_isl_put_str(&own, "_");
                parser_islands_isl_put_str(&own, elem);
                if (own.ok && own.n < K_SYMBOL_MAX) {
                    own.s[own.n] = 0;
                    parser_islands_isl_record_seed(c, inst, own.s, K_CLOSURE_INSTANCE, am);
                }
            }
            bool high = range + 1 < close;
            parser_islands_isl_put(&tx, path.ptr, path.len);
            parser_islands_isl_put_str(&tx, " ");
            parser_islands_isl_put_source(&tx, parser_islands_isl_tok(a, open).ptr + 1, parser_islands_isl_tok(a, close).ptr);
            parser_islands_isl_put_str(&tx, " \xe2\x86\x92 ");
            parser_islands_isl_put_module_prefix(&tx, parser_islands_isl_ast_of(c, am));
            parser_islands_isl_put_str(&tx, "_");
            parser_islands_isl_put_str(&tx, elem);
            parser_islands_isl_put_str(&tx, sig.overloaded ? "_as_slice2" : "_as_slice");
            if (!high) parser_islands_isl_put_str(&tx, " core");
            parser_islands_isl_put_str(&tx, " dim:1");
            *any = parser_islands_isl_emit(c, K_ISLAND_RANGE_INDEX, i, &tx) || *any;
            return close + 1;
        }
        Range idx[8];
        size_t indices = 0, last = close;
        for (size_t o = open; parser_islands_isl_punct(a, o, "[") && indices < (size_t)k->rank; ) {
            size_t cl = parser_islands_isl_close_bracket(a, o, a->tokens.len);
            if (cl == SIZE_MAX) break;
            size_t st = o + 1, d = 0;
            for (size_t m = o + 1; m <= cl; m++) {
                if (parser_islands_isl_punct(a, m, "(") || parser_islands_isl_punct(a, m, "[") || parser_islands_isl_punct(a, m, "{")) d++;
                else if (m < cl && (parser_islands_isl_punct(a, m, ")") || parser_islands_isl_punct(a, m, "]") || parser_islands_isl_punct(a, m, "}"))) d--;
                else if (m == cl || (d == 0 && parser_islands_isl_punct(a, m, ","))) {
                    if (indices < 8) idx[indices] = (Range){ st, m };
                    indices++;
                    st = m + 1;
                }
            }
            last = cl;
            o = cl + 1;
        }
        parser_islands_isl_put(&tx, path.ptr, path.len);
        parser_islands_isl_put_str(&tx, " rank ");
        parser_islands_isl_put_uint(&tx, indices);
        if (indices < (size_t)k->rank) parser_islands_isl_diag3(c, K_DIAG_PARTIAL_ARRAY_INDEX, name, k->dims, none, none);
        long dims[8];
        size_t known = parser_islands_isl_dims_of(c, k->dims, dims);
        for (size_t n = 0; n < indices && n < known && n < 8; n++) {
            long v;
            if (dims[n] >= 0 && parser_islands_isl_decimal_of(c, idx[n], &v) && v >= dims[n])
                parser_islands_isl_diag3(c, K_DIAG_ARRAY_INDEX_ABOVE_DIMENSION, parser_islands_isl_tok(a, idx[n].first), parser_islands_isl_range_text(a, idx[n]), k->dims, none);
        }
        *any = parser_islands_isl_emit(c, K_ISLAND_ARRAY_INDEX, i, &tx) || *any;
        return last + 1;
    }

    if (k->kind != KT_MODIFIER || !k->module) return close + 1;
    const KAst *home = parser_islands_isl_ast_of(c, k->module);
    if (!home || close == open + 1) return close + 1;




    const KAstNode *hm = parser_islands_isl_module_node(home);
    size_t dims = 0;
    for (size_t j = hm->dim_first; j < hm->dim_end; j++)
        if (parser_islands_isl_ident(home, j) && !parser_islands_isl_word(home, j, "dim")) dims++;
    if (range == SIZE_MAX && dims && !commas) return close + 1;
    keel_slice_char text = { (size_t)(parser_islands_isl_tok(a, close).ptr - parser_islands_isl_tok(a, open).ptr) + 1, parser_islands_isl_tok(a, open).ptr };
    bool adapt = false;


    IslChain ch = { .home = home };
    const char *prefix = k->symbol;
    if (!dims && k->via) {
        static const char *const idx[] = { "IndexPtr" }, *const slc[] = { "Sliceable" };
        int r = parser_islands_isl_chain_search(c, k->via, t, range == SIZE_MAX ? idx : slc, 1, (Range){ i, open }, &ch);
        if (r < 0) return close + 1;
        if (r > 0) { prefix = ch.verbs; home = ch.home; }
    }
    parser_islands_isl_put(&tx, path.ptr, path.len);
    if (range == SIZE_MAX && dims) {


        Sig sig = parser_islands_isl_find_verb(home, diag_text("ptr"), 2);
        parser_islands_isl_put_str(&tx, " \xe2\x86\x92 ");
        parser_islands_isl_put_str(&tx, k->symbol);
        parser_islands_isl_put_str(&tx, "_ptr");


        Text sfx = { .ok = true };
        size_t rank = 0, digits = 0;
        bool fits = sig.found && sig.rank_binder >= 0 && *k->symbol && parser_islands_isl_put_verb_suffix(c, k, &sig, 2, &sfx) && sfx.ok;
        for (size_t d = 1; fits && d < sfx.n; d++, digits++) rank = rank * 10 + (size_t)(sfx.s[d] - '0');
        if (!fits || !digits || rank != commas + 1) {
            parser_islands_isl_diag3(c, K_DIAG_NO_PTR_FOR_ARITY, name, path, text, none);
            return close + 1;
        }
        parser_islands_isl_put(&tx, sfx.s, sfx.n);
        if (sig.n && sig.p[0].pointer && k->pointers == 0 && k->lvalue) adapt = true;
    } else if (range == SIZE_MAX) {


        parser_islands_isl_put_str(&tx, " \xe2\x86\x92 ");
        if (commas || !parser_islands_isl_container_verb_in(prefix, k, home, diag_text("ptr"), 2, &tx, &adapt)) {
            parser_islands_isl_diag3(c, K_DIAG_NO_PTR_FOR_ARITY, name, path, text, none);
            return close + 1;
        }
    } else {


        if (commas) return close + 1;
        parser_islands_check_inverted(c, name, open, range, close);
        bool high = range + 1 < close;
        parser_islands_isl_put_str(&tx, " ");
        parser_islands_isl_put_source(&tx, parser_islands_isl_tok(a, open).ptr + 1, parser_islands_isl_tok(a, close).ptr);
        parser_islands_isl_put_str(&tx, " \xe2\x86\x92 ");
        bool ignored = false;
        if (!parser_islands_isl_container_verb_in(prefix, k, home, diag_text("as_slice"), 3, &tx, &adapt) ||
            (!high && (parser_islands_isl_put_str(&tx, " "), !parser_islands_isl_container_verb_in(prefix, k, home, diag_text("length"), 1, &tx, &ignored)))) {
            parser_islands_isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, name, path, diag_text("Sliceable"), diag_text("length, as_slice"));
            return close + 1;
        }
    }
    if (adapt) parser_islands_isl_put_str(&tx, " &1");


    if (k->kind == KT_MODIFIER && *k->symbol) parser_islands_isl_record_seed(c, t, k->symbol, K_CLOSURE_INSTANCE, k->module);
    *any = parser_islands_isl_emit(c, range == SIZE_MAX ? K_ISLAND_INDEX : K_ISLAND_RANGE_INDEX, i, &tx) || *any;
    return close + 1;
}




static bool parser_islands_isl_path_forms(Ctx *c, size_t i) {
    KAst *a = c->ast;
    const Local *head = parser_islands_isl_find_local(c, parser_islands_isl_tok(a, i));
    if (!head || head->decl_at == i) return false;
    return parser_islands_path_groups(c, i, i + 1);
}


static bool parser_islands_path_groups(Ctx *c, size_t i, size_t j) {
    KAst *a = c->ast;
    bool any = false;
    for (;;) {
        if ((parser_islands_isl_punct(a, j, ".") || parser_islands_isl_punct(a, j, "->")) && parser_islands_isl_ident(a, j + 1)) { j += 2; continue; }
        if (!parser_islands_isl_punct(a, j, "[")) break;
        parser_islands_isl_resolution_begin(c);
        size_t past = parser_islands_isl_column_access(c, i, j, &any);
        j = past ? past : parser_islands_index_group(c, i, j, &any);
        parser_islands_isl_resolution_end(c);
    }
    return any;
}

static bool parser_islands_isl_signature_of(const KAstNode *n, size_t i) {
    return n->body_first != SIZE_MAX ? i < n->body_first : n->kind == K_AST_FUNCTION;
}



static void parser_islands_isl_block_constexpr(Ctx *c, size_t i) {
    const KAst *a = c->ast;
    for (size_t j = i + 1; j < a->tokens.len && !parser_islands_isl_punct(a, j, ";"); j++) {
        if (!parser_islands_isl_punct(a, j, "=") || !parser_islands_isl_ident(a, j - 1)) continue;
        size_t end = j + 1;
        while (end < a->tokens.len && !parser_islands_isl_punct(a, end, ";")) end++;
        parser_islands_isl_add_local(c, (Local){ .name = parser_islands_isl_tok(a, j - 1), .decl_at = j - 1, .is_constexpr = true,
                              .value = parser_islands_isl_range_text(a, (Range){ j + 1, end }) });
        return;
    }
}

static bool parser_islands_isl_assignment_op(const KAst *a, size_t i) {
    static const char *const ops[] = { "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "++", "--" };
    for (size_t k = 0; k < sizeof ops / sizeof *ops; k++)
        if (parser_islands_isl_punct(a, i, ops[k])) return true;
    return false;
}


static bool parser_islands_isl_after_operand(const KAst *a, size_t i) {
    return i > 0 && (parser_islands_isl_ident(a, i - 1) || token_is_number(parser_islands_isl_tok(a, i - 1)) || parser_islands_isl_punct(a, i - 1, ")") || parser_islands_isl_punct(a, i - 1, "]"));
}


static void parser_islands_isl_check_uses(Ctx *c, size_t i) {
    const KAst *a = c->ast;
    KToken name = parser_islands_isl_tok(a, i);
    const Local *l = parser_islands_isl_find_local(c, name);
    if (l && l->decl_at == i) return;
    bool constant = l ? l->is_constexpr : false;
    if (!l) {
        const KSymbol *sym = names_resolve(a->symbols, name);
        constant = sym && sym->kind == K_SYM_CONSTANT && sym->origin;
    }
    bool address = i > 0 && parser_islands_isl_punct(a, i - 1, "&") && !parser_islands_isl_after_operand(a, i - 1);
    if (constant && (address || parser_islands_isl_assignment_op(a, i + 1) || (i > 0 && (parser_islands_isl_punct(a, i - 1, "++") || parser_islands_isl_punct(a, i - 1, "--")))))
        parser_islands_isl_diag3(c, K_DIAG_CONSTEXPR_AS_LVALUE, name, name, (keel_slice_char){0}, (keel_slice_char){0});
    if (l && l->is_ref) {
        bool before = i > 0 && (parser_islands_isl_punct(a, i - 1, "++") || parser_islands_isl_punct(a, i - 1, "--") ||
                                ((parser_islands_isl_punct(a, i - 1, "+") || parser_islands_isl_punct(a, i - 1, "-")) && parser_islands_isl_after_operand(a, i - 1)));
        bool after = parser_islands_isl_punct(a, i + 1, "+") || parser_islands_isl_punct(a, i + 1, "-") || parser_islands_isl_punct(a, i + 1, "+=") || parser_islands_isl_punct(a, i + 1, "-=") ||
                     parser_islands_isl_punct(a, i + 1, "++") || parser_islands_isl_punct(a, i + 1, "--") || parser_islands_isl_punct(a, i + 1, "[");
        if (before || after) parser_islands_isl_diag3(c, K_DIAG_REF_ARITHMETIC, name, name, (keel_slice_char){0}, (keel_slice_char){0});
    }
}

