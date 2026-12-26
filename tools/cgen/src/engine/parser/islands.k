/*
   FILE: islands.k
   DESC: Parser: the keel islands inside C, collection and checks (one module)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module parser.islands;

import_c "engine/parser/islands_internal.h";

/* ---- declarations of the file: types, macros, and the drafts of its functions ---- */

#define K_IMPORT_CLOSURE_MAX 64

/* How a call written at token `i` is dispatched: `alias.verb(`; `verb(x, …)`
   as the verb of the type of the container `x` (spec §4.4, item 1); or a
   function of the file itself. */
typedef struct { size_t verb, open; const KModule *module; } Callee;

#define K_BRACE_STACK_MAX 256

/* ---- extent (stage 4h) ------------------------------------------------ */

#define K_EXTENT_MAX 16

typedef struct {
    const KAst *home;
    size_t at;                              /* the word `extent` */
    keel_slice_char name;
    size_t groups;
    size_t count[8], cap[8];                /* token indexes of each group's names */
    size_t columns;
    size_t col[K_EXTENT_MAX];               /* the column's name */
    bool embedded[K_EXTENT_MAX];
    keel_slice_char dims[K_EXTENT_MAX];     /* an embedded column's dimensions, as written */
    size_t fields;
    keel_slice_char field[32];              /* every field's name, columns included */
} Extent;

/* ---- the roles of a function, written or inherited (spec §5.1, rule 10) ---- */

typedef struct {
    KRole p[K_PARAMS_MAX];      /* by position among the parameters, `type` ones included: `parent`/`child` */
    KRole inv[K_PARAMS_MAX];    /* and, apart, `invalidates`/`consumes` (spec §4.12, rule 19) */
    size_t n;
    KRole result;               /* K_ROLE_CHILD or K_ROLE_NONE */
} Roles;

/* A role set, as the bits that make it up: `invalidates` and `consumes` collapse to `consumes`, the only
   pair that reduces (spec §5.1, rule 10) — the other three bits never conflict with one another. */
typedef unsigned RoleMask;

enum { ROLE_BIT_PARENT = 1u << 0, ROLE_BIT_CHILD = 1u << 1, ROLE_BIT_INVALIDATES = 1u << 2, ROLE_BIT_CONSUMES = 1u << 3 };

#define ROLE_UNION_NAMES_MAX 8

/* ---- the body against its own signature (spec §4.12, rules 16 and 17) ---- */

typedef struct { int local; KRole role, inv; keel_slice_char name; } Own;

priv KToken isl_tok(const KAst *a, size_t i);

priv bool isl_live(const KAst *a, size_t i);

priv bool isl_punct(const KAst *a, size_t i, const char *s);

priv bool isl_word(const KAst *a, size_t i, const char *s);

priv bool isl_ident(const KAst *a, size_t i);

priv size_t isl_index_at(const KAst *a, size_t from, const char *ptr);

priv KToken isl_enter(const KAst *a, size_t i, KLexer *lexer, TKPpKind *pp);

priv size_t isl_close_paren(const KAst *a, size_t open, size_t end);

priv size_t isl_close_bracket(const KAst *a, size_t open, size_t end);

priv void isl_put(Text *t, const char *p, size_t n);

priv void isl_put_str(Text *t, const char *s);

priv void isl_put_uint(Text *t, size_t v);

priv void isl_put_tokens(Text *t, const KAst *a, size_t first, size_t end);

priv void isl_put_glued(Text *t, const KAst *a, size_t first, size_t end);

priv void isl_put_source(Text *t, const char *p, const char *end);

priv keel_slice_char isl_keep(Ctx *c, const Text *t);

priv bool isl_emit(Ctx *c, KIslandKind kind, size_t anchor, const Text *t);

priv bool isl_emit_traversal(Ctx *c, KIslandKind kind, size_t anchor, const Text *t, KTraversal tr, keel_slice_char sym, keel_slice_char verbs);

priv const Local *isl_find_local(const Ctx *c, keel_slice_char name);

priv bool isl_digits(keel_slice_char s, long *out);

priv bool isl_decimal_of_token(const Ctx *c, KToken t, long *out);

priv bool isl_decimal_of(const Ctx *c, Range r, long *out);

priv size_t isl_dims_of(const Ctx *c, keel_slice_char text, long out[8]);

priv void isl_add_local(Ctx *c, Local local);

priv int isl_rank_of(const char *p, const char *end);

priv const KAstNode *isl_node_at(const KAst *a, size_t i);

priv const KAstNode *isl_module_node(const KAst *a);

priv bool isl_generic(const KAst *a);

priv void isl_put_module_prefix(Text *t, const KAst *a);

priv bool isl_module_named(const KAst *a, const char *name);

priv bool isl_module_in_base(const KAst *a);

priv bool isl_binder(const KAst *a, keel_slice_char name);

priv void unknown_arguments_of_type(Ctx *c, const KAstNode *n);

priv keel_slice_char isl_modifier_of(const KAst *a);

priv bool isl_is_modifier(const KAst *a, KToken t);

priv bool isl_names_instance(const KAst *a, const KAstNode *fn);

priv size_t isl_params_of(const KAst *a, const KAstNode *fn, Param *out, size_t cap, bool *variadic);

priv Sig isl_find_verb(const KAst *a, keel_slice_char verb, size_t arity);

priv bool isl_put_verb_suffix(const Ctx *c, const KType *k, const Sig *sig, size_t arity, Text *t);

priv const KModule *isl_module_before_member(const KAst *a, size_t member);

priv const KModule *isl_module_alias_at(const KSymbolTable *symbols, const KAst *a, size_t i, size_t *qlen);

priv const KModule *isl_module_alias_at_ex(const KSymbolTable *symbols, const KAst *a, size_t i, size_t *qlen,
                                       bool *indirect);

priv const KModule *isl_module_by_name(const KSymbolTable *symbols, const char *name);

priv bool isl_protocol_decl(const Ctx *c, const KAst *home, keel_slice_char name, KProtocolDecl *out, int depth);

priv bool isl_satisfies(Ctx *c, const KAst *own, keel_slice_char receiver, const KProtocolDecl *pd, Text *missing, KToken at);

priv bool isl_returns_associated(const KAst *home, const KAstNode *fn);

priv const KProtocolVerb *isl_verb_for_return(const KAst *home, const KAstNode *fn, const KProtocolDecl *pd);

priv keel_slice_char isl_range_text(const KAst *a, Range r);

priv void isl_diag3(Ctx *c, KDiagId id, keel_slice_char at, keel_slice_char x, keel_slice_char y, keel_slice_char z);

priv keel_slice_char isl_alias_of(const KSymbolTable *symbols, const KModule *m);

priv KToken isl_enter_text(keel_slice_char text, KLexer *lexer, TKPpKind *pp);

priv Shape isl_container_shape(const KAst *a, Range r);

priv const Local *isl_arg_local(const Ctx *c, Range r);

priv KType *isl_kt(Ctx *c, int t);

priv const char *isl_kt_symbol(const Ctx *c, int t);

priv int isl_kt_new(Ctx *c);

priv void isl_kt_set_symbol(KType *k, const char *s, size_t n);

priv const KAst *isl_ast_of(const Ctx *c, const KModule *m);

priv int isl_kt_from_text(Ctx *c, const KSymbolTable *symbols, keel_slice_char text);

priv size_t isl_binders_of(const KAst *home, keel_slice_char out[8]);

priv int isl_kt_from_home(Ctx *c, const KAst *home, keel_slice_char text, int inst);

priv int isl_ret_type(Ctx *c, const KAst *home, const KAstNode *fn, int inst);

priv int isl_type_of(Ctx *c, Range r);

priv void isl_resolution_begin(Ctx *c);

priv void isl_resolution_end(Ctx *c);

priv bool isl_call_at(Ctx *c, size_t i);

priv bool isl_tag_of_some_set(const KAst *where, keel_slice_char name);

priv void isl_name_island(Ctx *c, size_t i);

priv size_t isl_own_qualified_name(Ctx *c, size_t i);

priv int isl_chain_search(Ctx *c, const KSymbol *via, int it, const char *const *protos, size_t nprotos, Range box, IslChain *out);

priv size_t isl_qualified_name(Ctx *c, size_t i, size_t qlen, const KModule *module_);

priv bool isl_tag_qualified(Ctx *c, size_t i);

priv bool isl_proto_param(Ctx *c, size_t i, size_t *next);

priv bool isl_is_arena(const KAst *a, const KSpecifier *spec);

priv void isl_note_shadow(Ctx *c, KToken name);

priv bool isl_binder_of(const KAst *a, const KAstNode *fn, KToken name);

priv bool isl_c_declares(const KAst *a, size_t i, size_t from);

priv bool isl_c_param_declares(const KAst *a, size_t i, size_t from);

priv size_t isl_declaration(Ctx *c, size_t i, const KSpecifier *spec, KLexer *lexer, KToken next, bool signature,
                   bool declarators);

priv size_t isl_array_decl(Ctx *c, size_t i, bool signature);

priv bool isl_container_verb(const KType *k, const KAst *home, keel_slice_char verb, size_t arity, Text *tx, bool *adapt);

priv bool isl_path_forms(Ctx *c, size_t i);

priv bool path_groups(Ctx *c, size_t i, size_t j);

priv bool isl_signature_of(const KAstNode *n, size_t i);

priv void isl_block_constexpr(Ctx *c, size_t i);

priv bool isl_assignment_op(const KAst *a, size_t i);

priv bool isl_after_operand(const KAst *a, size_t i);

priv void isl_check_uses(Ctx *c, size_t i);

priv void isl_put_range(Text *t, const KAst *a, size_t first, size_t end);

priv size_t isl_enclosing_brace(const KAst *a, size_t from, size_t i);

priv const char *isl_control_before(const KAst *a, size_t from, size_t j);

priv bool isl_tags_decl(const KAst *where, keel_slice_char name, KTagsDecl *out);

priv void isl_extent_island(Ctx *c, const KAstNode *n);

priv bool opens_parameters(const KAst *a, size_t i, size_t name);

priv size_t parameter_type(const KAst *a, size_t i);

priv void isl_struct_fields(Ctx *c, const KAstNode *n);

priv void isl_typedef_specifier(Ctx *c, const KAstNode *n);

priv size_t isl_column_access(Ctx *c, size_t i, size_t open, bool *any);

priv void isl_walk(Ctx *c, const KAstNode *n);

priv Range isl_param_type(const KAst *home, const Param *p);

priv size_t isl_call_args(const KAst *a, size_t open, size_t close, Range *first);

priv bool isl_verb_available(Ctx *c, const KAst *home, const KAstNode *fn, int t, const char **cause);

priv size_t isl_instances_in(Ctx *c, int t, int *out, size_t n, size_t cap, int depth);

priv int isl_kt_deep(Ctx *c, const KType *nodes, int t);

priv int isl_local_of(const Ctx *c, Range r);

priv bool isl_call_probe(Ctx *c, Range r, CallProbe *out);

priv void isl_produce(Ctx *c, int p, const int *parents, int np);

priv void isl_returned_from(Ctx *c, KToken at, const int *srcs, int ns, bool origin_too);

priv void isl_check_return(Ctx *c, size_t i, size_t end);

priv void isl_check_protocol_roles(Ctx *c, const KAstNode *fn);

priv void isl_roles_at_call(Ctx *c, const KAst *home, const Sig *sig, const Range *args, size_t argc, size_t callee,
                   keel_slice_char verb);

priv void isl_record_seed(Ctx *c, int t, const char *symbol, KClosureKind kind, const KModule *module_);

priv void isl_record_protocol_seed_plain(Ctx *c, const char *symbol, const KModule *proto_module,
                                     const KModule *concrete_module, const char *concrete_symbol,
                                     size_t concrete_symbol_len, keel_slice_char fn_name);

priv void isl_instance_decl(Ctx *c, const KAstNode *n);

priv void isl_check_generic(Ctx *c);

priv void isl_check_modifiers(Ctx *c);

priv void isl_check_collisions(Ctx *c);

priv void isl_check_alias_types(Ctx *c);

priv void isl_check_name(Ctx *c, KToken name, bool top, bool function);

priv bool isl_spec_byref(const KAst *a, const KSpecifier *spec);

priv void isl_check_arguments(Ctx *c, const KSpecifier *spec, KToken at);

priv void isl_check_declarations(Ctx *c);

priv void isl_check_constexpr(Ctx *c, size_t kw, size_t end);

priv void isl_check_protocols(Ctx *c);

priv void isl_check_jumps(Ctx *c, const KAstNode *fn);

priv void isl_check_layout(Ctx *c);

priv bool pool(Ctx *c, const char *p, size_t n, size_t *at);

priv const KModule *ast_module(const Ctx *c, const KAst *home);

priv int call_core(Ctx *c, size_t callee, size_t verb, size_t open, const KModule *module_);

priv bool tags_has_item(const KAst *where, keel_slice_char set, keel_slice_char item);

priv size_t inst_arg_end(Ctx *c, size_t i, int depth);

priv void check_type_params(Ctx *c, const KAstNode *fn);

priv void check_protocol_body(Ctx *c, const KAstNode *fn);

/* ---- the functions ---- */

priv KToken isl_tok(const KAst *a, size_t i) { return keel_buffer_KLexeme_ptr(&a->tokens, i)->token; }

priv bool isl_live(const KAst *a, size_t i) {
    return i < a->tokens.len && !keel_buffer_KLexeme_ptr(&a->tokens, i)->directive;
}

priv bool isl_punct(const KAst *a, size_t i, const char *s) {
    if (!isl_live(a, i)) return false;
    /* `..` is the dots of a range with or without the marker of its bound (`..<`, `..=`; spec §4.5) */
    if (s[0] == '.' && s[1] == '.' && !s[2]) return token_is_dots(isl_tok(a, i));
    return token_is_punct(isl_tok(a, i), s);
}

priv bool isl_word(const KAst *a, size_t i, const char *s) { return isl_live(a, i) && token_spelled(isl_tok(a, i), s); }

priv bool isl_ident(const KAst *a, size_t i) { return isl_live(a, i) && token_is_ident(isl_tok(a, i)); }

/* The first token whose spelling starts at or after `ptr`. */
priv size_t isl_index_at(const KAst *a, size_t from, const char *ptr) {
    size_t k = from;
    while (k < a->tokens.len && isl_tok(a, k).ptr < ptr) k++;
    return k;
}

priv KToken isl_enter(const KAst *a, size_t i, KLexer *lexer, TKPpKind *pp) {
    KToken t = isl_tok(a, i);
    lexer_init(lexer, (keel_slice_char){ (size_t)(a->source.ptr + a->source.len - t.ptr), t.ptr }, NULL);
    return lexer_next(lexer, pp);
}

/* the token index of `a`'s lexeme `j` — isl_punct/isl_word look at the live
   spelling and skip a whole directive line; group_depth_feed wants both the
   token and its pp_kind, directive line included, so it can reset depth at
   the group's `#else`/`#endif` (keel-spec §2.4) instead of adding every
   alternative's delimiters on top of each other. */
priv KLexeme lexeme(const KAst *a, size_t i) { return *keel_buffer_KLexeme_ptr(&a->tokens, i); }

/* the index of the ')' that closes the '(' at `open`; SIZE_MAX if none in [open, end) */
priv size_t isl_close_paren(const KAst *a, size_t open, size_t end) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_PAREN);
    for (size_t j = open; j < end; j++) {
        KLexeme l = lexeme(a, j);
        group_depth_feed(&gd, l.token, l.pp_kind);
        if (gd.depth == 0 && isl_punct(a, j, ")")) return j;
    }
    return SIZE_MAX;
}

priv size_t isl_close_bracket(const KAst *a, size_t open, size_t end) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_ANY);
    for (size_t j = open; j < end; j++) {
        KLexeme l = lexeme(a, j);
        group_depth_feed(&gd, l.token, l.pp_kind);
        if (gd.depth == 0 && (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}")))
            return isl_punct(a, j, "]") ? j : SIZE_MAX;
    }
    return SIZE_MAX;
}

/* ---- the detail column ------------------------------------------------- */

priv void isl_put(Text *t, const char *p, size_t n) {
    if (n > sizeof t->s - t->n) { t->ok = false; return; }
    memcpy(t->s + t->n, p, n);
    t->n += n;
}

priv void isl_put_str(Text *t, const char *s) { isl_put(t, s, strlen(s)); }

priv void isl_put_uint(Text *t, size_t v) {
    char d[24]; size_t k = 0;
    do { d[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k) isl_put(t, &d[--k], 1);
}

/* tokens as the dump prints them: one space between, none around `.`, `(`, `)`, `,` */
priv void isl_put_tokens(Text *t, const KAst *a, size_t first, size_t end) {
    for (size_t j = first; j < end; j++) {
        KToken k = isl_tok(a, j);
        if (j > first) {
            KToken p = isl_tok(a, j - 1);
            bool dot = token_is_punct(k, ".") || token_is_punct(p, ".");
            bool bracket = token_is_punct(k, "(") || token_is_punct(k, ")") ||
                           token_is_punct(k, ",") || token_is_punct(p, "(");
            if (!dot && !bracket) isl_put(t, " ", 1);
        }
        isl_put(t, k.ptr, k.len);
    }
}

priv void isl_put_glued(Text *t, const KAst *a, size_t first, size_t end) {
    for (size_t j = first; j < end; j++) isl_put(t, isl_tok(a, j).ptr, isl_tok(a, j).len);
}

/* source text, its white space collapsed to one space and trimmed at both ends */
priv void isl_put_source(Text *t, const char *p, const char *end) {
    bool space = false, any = false;
    for (; p < end; p++) {
        if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') { space = any; continue; }
        if (space) isl_put(t, " ", 1);
        isl_put(t, p, 1);
        space = false;
        any = true;
    }
}

/* islands stay sorted by anchor: a later declarator's island can be found
   before an earlier declarator's initializer is read */
/* A diagnostic argument built here must outlive the function that built it:
   the sink formats the message later. It is kept in the island text, after
   the details, where nothing reads it but the diagnostic. */
priv keel_slice_char isl_keep(Ctx *c, const Text *t) {
    KAst *a = c->ast;
    if (c->draft_checks_only) return (keel_slice_char){0};
    if (!t->ok || t->n > a->island_text.cap - a->island_text.len) return diag_text("its verbs");
    char *at = a->island_text.ptr + a->island_text.len;
    memcpy(at, t->s, t->n);
    a->island_text.len += t->n;
    return (keel_slice_char){ t->n, at };
}

/* the island, in its place by anchor, with its detail; NULL when it does not fit (reported once) */
priv KIsland *put_island(Ctx *c, KIslandKind kind, size_t anchor, const Text *t, size_t extra_text, bool traversal) {
    KAst *a = c->ast;
    if (!t->ok || a->islands.len == a->islands.cap || t->n + extra_text > a->island_text.cap - a->island_text.len ||
        (traversal && a->traversals.len == a->traversals.cap)) {
        if (!c->failed) {
            KToken at = isl_tok(a, anchor);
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

priv bool isl_emit(Ctx *c, KIslandKind kind, size_t anchor, const Text *t) {
    if (c->quiet || c->draft_checks_only) return true;
    return put_island(c, kind, anchor, t, 0, false) != NULL;
}

/* s into island_text, which put_island made room for: its offset */
priv size_t keep_text(KAst *a, keel_slice_char s) {
    size_t at = a->island_text.len;
    if (s.len) memcpy(a->island_text.ptr + at, s.ptr, s.len);
    a->island_text.len += s.len;
    return at;
}

priv bool isl_emit_traversal(Ctx *c, KIslandKind kind, size_t anchor, const Text *t, KTraversal tr, keel_slice_char sym, keel_slice_char verbs) {
    if (c->quiet || c->draft_checks_only) return true;
    KAst *a = c->ast;
    KIsland *is = put_island(c, kind, anchor, t, sym.len + verbs.len, true);
    if (!is) return false;
    tr.sym = keep_text(a, sym); tr.sym_len = sym.len;
    tr.verbs = keep_text(a, verbs); tr.verbs_len = verbs.len;
    is->trav = (uint32_t)a->traversals.len;
    *keel_buffer_storage_KTraversal_push(&a->traversals) = tr;    /* put_island saw room for it */
    return true;
}

/* ---- locals ------------------------------------------------------------ */

priv const Local *isl_find_local(const Ctx *c, keel_slice_char name) {
    for (size_t i = c->local_count; i-- > 0;)
        if (k_symtab_same_name(c->locals[i].name, name)) return &c->locals[i];
    return NULL;
}

/* The value of a decimal literal, or of a name whose initializer is one (spec
   §4.2, item 14): keel does not calculate expressions. */
priv bool isl_digits(keel_slice_char s, long *out) {
    while (s.len && (s.ptr[0] == ' ' || s.ptr[0] == '\t' || s.ptr[0] == '\n')) { s.ptr++; s.len--; }
    while (s.len && (s.ptr[s.len - 1] == ' ' || s.ptr[s.len - 1] == '\t' || s.ptr[s.len - 1] == '\n')) s.len--;
    if (!s.len || s.len > (sizeof(long) >= 8 ? 18 : 9)) return false;   /* what a long holds */
    long v = 0;
    for (size_t i = 0; i < s.len; i++) {
        if (s.ptr[i] < '0' || s.ptr[i] > '9') return false;
        v = v * 10 + (s.ptr[i] - '0');
    }
    *out = v;
    return true;
}

priv bool isl_decimal_of_token(const Ctx *c, KToken t, long *out) {
    if (token_is_number(t)) return isl_digits(t, out);
    if (!token_is_ident(t)) return false;
    const Local *l = isl_find_local(c, t);
    if (l) return l->is_constexpr && isl_digits(l->value, out);
    const KSymbol *sym = names_resolve(c->ast->symbols, t);
    return sym && sym->kind == K_SYM_CONSTANT && isl_digits(sym->value, out);
}

priv bool isl_decimal_of(const Ctx *c, Range r, long *out) {
    return r.end == r.first + 1 && isl_decimal_of_token(c, isl_tok(c->ast, r.first), out);
}

/* The dimensions an `array` declares, in order, from the text `[2,3][4]`; -1 for
   one that is not a known decimal (a binder, an expression). */
priv size_t isl_dims_of(const Ctx *c, keel_slice_char text, long out[8]) {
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
            if (n < 8) out[n++] = tokens == 1 && isl_decimal_of_token(c, only, &v) ? v : -1;
            continue;
        }
        if (depth == 1 && token_is_punct(t, ",")) {
            long v;
            if (n < 8) out[n++] = tokens == 1 && isl_decimal_of_token(c, only, &v) ? v : -1;
            tokens = 0;
            continue;
        }
        if (depth >= 1) { tokens++; only = t; }
    }
    return n;
}

priv void isl_add_local(Ctx *c, Local local) {
    if (c->local_count == K_LOCALS_MAX) {
        if (!c->failed) {
            diag_emit(c->diag, K_DIAG_CAPACITY, local.name, (KDiagArgs){{ diag_text("more than 128 variables visible at once (locals and the file's own): the cgen holds 128; split the function or the module") }});
            c->failed = true;
        }
        return;
    }
    local.depth = c->depth;
    /* a binder a construction produces depends on its container (spec §4.12, rule 15) */
    for (size_t k = 0; k < c->pending_count; k++)
        if (k_symtab_same_name(c->pending[k].name, local.name) && local.decl_at < c->pending[k].until &&
            c->pending[k].parent >= 0 && (size_t)c->pending[k].parent < c->local_count) {
            local.deps[0] = c->pending[k].parent;
            local.ndeps = 1;
            local.local_origin = c->locals[c->pending[k].parent].local_origin;
        }
    c->locals[c->local_count++] = local;
}

/* The dimensions a `[...]` part declares: one per comma inside a group, one
   per group — `[2,3,4]` and `[2][3][4]` are both rank 3. */
priv int isl_rank_of(const char *p, const char *end) {
    int rank = 0, depth = 0;
    for (; p < end; p++) {
        if (*p == '[' || *p == '(' || *p == '{') { if (depth++ == 0 && *p == '[') rank++; }
        else if (*p == ']' || *p == ')' || *p == '}') depth--;
        else if (*p == ',' && depth == 1) rank++;
    }
    return rank;
}

/* ---- the module a call lands in ---------------------------------------- */

priv const KAstNode *isl_node_at(const KAst *a, size_t i) { return keel_buffer_KAstNode_ptr(&a->nodes, i); }

priv const KAstNode *isl_module_node(const KAst *a) { return isl_node_at(a, a->module); }

priv bool isl_generic(const KAst *a) {
    const KAstNode *m = isl_module_node(a);
    return m->dim_first != m->dim_end || m->tags_first != m->tags_end || m->type_first != m->type_end;
}

/* `keel.arena` → keel_arena */
priv void isl_put_module_prefix(Text *t, const KAst *a) {
    const KAstNode *m = isl_module_node(a);
    for (size_t j = m->name_first; j < m->name_end; j++) {
        if (isl_punct(a, j, ".")) isl_put(t, "_", 1);
        else isl_put(t, isl_tok(a, j).ptr, isl_tok(a, j).len);
    }
}

priv bool isl_module_named(const KAst *a, const char *name) {
    const KAstNode *m = isl_module_node(a);
    char buf[64]; size_t n = 0;
    for (size_t j = m->name_first; j < m->name_end; j++) {
        KToken k = isl_tok(a, j);
        if (k.len > sizeof buf - n) return false;
        memcpy(buf + n, k.ptr, k.len); n += k.len;
    }
    return n == strlen(name) && memcmp(buf, name, n) == 0;
}

/* the base owns the keel_/KEEL_ names (spec §2.5): module `keel` and every
   `keel.<name>`, that is, a module whose first component is `keel` (`keelx`
   is not) */
priv bool isl_module_in_base(const KAst *a) {
    const KAstNode *m = isl_module_node(a);
    return m->kind == K_AST_MODULE && m->name_first < m->name_end &&
           token_spelled(isl_tok(a, m->name_first), "keel");
}

priv bool isl_binder(const KAst *a, keel_slice_char name) {
    const KAstNode *m = isl_module_node(a);
    for (size_t j = m->type_first; j < m->type_end; j++)
        if (isl_ident(a, j) && k_symtab_same_name(isl_tok(a, j), name)) return true;
    return false;
}

priv keel_slice_char isl_modifier_of(const KAst *a) {
    for (size_t i = 0; i < a->nodes.len; i++)
        if (isl_node_at(a, i)->kind == K_AST_MODIFIER)
            return isl_tok(a, isl_node_at(a, i)->name_first);
    return (keel_slice_char){0};
}

/* whether `t` names any modifier of the module: a generic module may declare several */
priv bool isl_is_modifier(const KAst *a, KToken t) {
    for (size_t i = 0; i < a->nodes.len; i++)
        if (isl_node_at(a, i)->kind == K_AST_MODIFIER && k_symtab_same_name(isl_tok(a, isl_node_at(a, i)->name_first), t))
            return true;
    return false;
}

/* The parameters of the function node `fn`, in `a`. SIZE_MAX if they do not fit.
   A trailing `, ...` (spec grammar, `params`) is not a parameter: it contributes
   no `Param` and no slot in `n`, and sets `*variadic` when the caller wants it
   (a call may then carry more arguments than `n`, which are not adapted — rule
   5 applies only to a declared parameter). */
priv size_t isl_params_of(const KAst *a, const KAstNode *fn, Param *out, size_t cap, bool *variadic) {
    size_t open = fn->name_end, n = 0, depth = 0, start = open + 1;
    if (variadic) *variadic = false;
    if (!isl_punct(a, open, "(")) return 0;
    for (size_t j = open + 1; j < a->tokens.len; j++) {
        bool closing = false;
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[")) depth++;
        else if (isl_punct(a, j, "]") || isl_punct(a, j, ")")) {
            if (depth) depth--;
            else if (isl_punct(a, j, ")")) closing = true;
        }
        if (!closing && !(depth == 0 && isl_punct(a, j, ","))) continue;
        bool is_ellipsis = j == start + 1 && isl_punct(a, start, "...");
        if (is_ellipsis && variadic) *variadic = true;
        if (j > start && !is_ellipsis && !(j == start + 1 && isl_word(a, start, "void"))) {
            if (n == cap) return SIZE_MAX;
            /* a role leads the parameter, and is not its type (spec §4.12) */
            KRole role = parser_decls_token_role(isl_tok(a, start)), inv = K_ROLE_NONE;
            size_t lead = role != K_ROLE_NONE ? start + 1 : start;
            bool bad = false;
            KRole second = role != K_ROLE_NONE ? parser_decls_token_role(isl_tok(a, lead)) : K_ROLE_NONE;
            if (second != K_ROLE_NONE) {
                /* one role of each axis may share a position, in any order (rule 19) */
                bool first_inv = role == K_ROLE_INVALIDATES || role == K_ROLE_CONSUMES;
                bool second_inv = second == K_ROLE_INVALIDATES || second == K_ROLE_CONSUMES;
                if (first_inv == second_inv) bad = true;
                else if (first_inv) { inv = role; role = second; }
                else inv = second;
                lead++;
            }
            Param p = { .is_type = isl_word(a, lead, "type"), .is_array = isl_word(a, lead, "array"),
                        .role = role, .inv = inv, .bad_roles = bad, .lead = lead, .first = start, .end = j };
            for (size_t k = lead; k < j; k++) {
                if (isl_punct(a, k, "*") || (isl_punct(a, k, "[") && !p.is_array)) p.pointer = true;
                if (isl_punct(a, k, "(") && k + 1 < j && isl_punct(a, k + 1, "*")) p.is_fnptr = true;
                if (!p.base.len && isl_ident(a, k) && !((p.is_type || p.is_array) && k == lead)) p.base = isl_tok(a, k);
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

/* The declaration of `verb` in `a` with `arity` parameters (any arity when
   `arity` is SIZE_MAX), and whether the name is declared in several. */
priv Sig isl_find_verb(const KAst *a, keel_slice_char verb, size_t arity) {
    Sig sig = {0};
    uint64_t seen = 0;
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *fn = isl_node_at(a, i);
        if (fn->kind != K_AST_FUNCTION || !k_symtab_same_name(isl_tok(a, fn->name_first), verb)) continue;
        Param p[K_PARAMS_MAX];
        bool fn_variadic = false;
        size_t n = isl_params_of(a, fn, p, K_PARAMS_MAX, &fn_variadic);
        if (n == SIZE_MAX) continue;
        if (!fn->is_draft) seen |= (uint64_t)1 << n;
        if (!sig.found && (arity == SIZE_MAX || n == arity || (fn_variadic && arity >= n))) {
            memcpy(sig.p, p, n * sizeof *p);
            sig.n = n;
            sig.found = true;
            sig.variadic = fn_variadic;
            sig.fn = fn;
            for (size_t j = fn->first; j < fn->name_first; j++)
                if (isl_ident(a, j) && isl_is_modifier(a, isl_tok(a, j))) sig.producer = true;
        }
    }
    sig.overloaded = (seen & (seen - 1)) != 0;
    sig.rank_binder = -1;
    /* the vector accessor: a second parameter `size_t idx[static N]`, N a `dim` binder */
    if (sig.found && sig.n == 2) {
        const Param *p = &sig.p[1];
        const KAstNode *m = isl_module_node(a);
        for (size_t k = p->first; k + 3 < p->end; k++) {
            if (!isl_punct(a, k, "[") || !isl_word(a, k + 1, "static") || !isl_punct(a, k + 3, "]")) continue;
            int at = 0;
            for (size_t j = m->dim_first; j < m->dim_end; j++) {
                if (!isl_ident(a, j) || isl_word(a, j, "dim")) continue;
                if (k_symtab_same_name(isl_tok(a, j), isl_tok(a, k + 2))) { sig.rank_binder = at; break; }
                at++;
            }
        }
    }
    return sig;
}

priv bool isl_put_verb_suffix(const Ctx *c, const KType *k, const Sig *sig, size_t arity, Text *t) {
    if (sig->rank_binder < 0) {
        if (sig->overloaded && arity > 1) isl_put_uint(t, arity - 1);
        return true;
    }
    /* the instance's dimensions are in its symbol, after the modifier and before
       the type arguments, as decimals: `grids_grid_3_f32` (backend §2.2) */
    if (k->kind != KT_MODIFIER || !*k->symbol || !k->module) return false;
    const KAst *home = isl_ast_of(c, k->module);
    if (!home) return false;
    const KAstNode *m = isl_module_node(home);
    int dims = 0;
    for (size_t j = m->dim_first; j < m->dim_end; j++)
        if (isl_ident(home, j) && !isl_word(home, j, "dim")) dims++;
    const char *s = k->symbol;
    size_t hi = strlen(s);
    for (int g = k->argc; g-- > 0; ) {
        const char *as_ = isl_kt_symbol(c, k->arg[g]);
        size_t al = strlen(as_);
        if (!al || hi < al + 1 || memcmp(s + hi - al, as_, al) != 0 || s[hi - al - 1] != '_') return false;
        hi -= al + 1;
    }
    /* the last `dims` groups are the dimensions; the one wanted is rank_binder */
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
    int g = dims - 1 - sig->rank_binder;      /* collected from the end */
    isl_put_str(t, "_");
    isl_put(t, s + start[g], end[g] - start[g]);
    return true;
}

/* Keep rule 8's legacy transitive lookup after local and published paths. */
priv const KModule *module_alias(const KSymbolTable *symbols, keel_slice_char name, bool *indirect) {
    if (indirect) *indirect = false;
    if (!symbols) return NULL;
    const KModule *direct = names_module_qualifier(symbols, name, false);
    if (direct) return direct;
    /* spec §4.1 regra 8: resolution also reaches the transitive closure of
       this file's own direct imports — flattened the same way
       isl_check_collisions does for rule 9's name-collision check
       (parser/islands.k), but matching the name as the intermediate
       import's own alias wrote it, as soon as a level turns it up, instead
       of first building the whole closure and matching after. `indirect`
       marks the result for the one call site that diagnoses the use
       (`indirect-import`, info — resolution still succeeds). */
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

priv const KModule *isl_module_before_member(const KAst *a, size_t member) {
    if (!a->symbols || member < 2 || !isl_punct(a, member - 1, ".") ||
        !isl_ident(a, member - 2)) return NULL;
    size_t first = member - 2;
    while (first >= 2 && isl_punct(a, first - 1, ".") && isl_ident(a, first - 2))
        first -= 2;
    KToken start = isl_tok(a, first), end = isl_tok(a, member - 2);
    return module_alias(a->symbols,
                              (keel_slice_char){(size_t)(end.ptr + end.len - start.ptr), start.ptr},
                              NULL);
}

/* The qualifier a use at token `i` names: an alias, or — without `as`
 * (spec §4.1 regra 5) — the module's own name in full, written out with its
 * dots, as `module` itself spells it (`import m.t;` then `m.t.BRIDGE`). Tries
 * the longest run of `IDENT ('.' IDENT)*` first, so a module whose own name
 * is a prefix of a longer one written out does not shadow it. `*qlen` gets
 * the token count matched (always odd: 1, 3, 5, ...); untouched when NULL
 * comes back. */
priv const KModule *isl_module_alias_at_ex(const KSymbolTable *symbols, const KAst *a, size_t i, size_t *qlen,
                                       bool *indirect) {
    if (!isl_ident(a, i)) return NULL;
    size_t end = i + 1;
    while (isl_punct(a, end, ".") && isl_ident(a, end + 1)) end += 2;
    /* Leave the last identifier for the member, even if the module has
       also published an alias with that spelling. */
    if (end == i + 1) return NULL;
    for (size_t e = end - 2; e > i; e -= 2) {
        KToken first = isl_tok(a, i), last = isl_tok(a, e - 1);
        keel_slice_char span = { (size_t)((last.ptr + last.len) - first.ptr), first.ptr };
        bool ind = false;
        const KModule *m = module_alias(symbols, span, &ind);
        if (m) {
            if (qlen) *qlen = e - i;
            if (indirect) *indirect = ind;
            return m;
        }
    }
    return NULL;
}

priv const KModule *isl_module_alias_at(const KSymbolTable *symbols, const KAst *a, size_t i, size_t *qlen) {
    return isl_module_alias_at_ex(symbols, a, i, qlen, NULL);
}

/* the module a file imports under its own declared name, whatever the alias */
priv const KModule *isl_module_by_name(const KSymbolTable *symbols, const char *name) {
    for (size_t i = 0; i < symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin && s->origin->name.len == strlen(name) &&
            !memcmp(s->origin->name.ptr, name, s->origin->name.len))
            return s->origin;
    }
    return NULL;
}

/* ---- protocols ---------------------------------------------------------- */

/* The declaration of protocol `name` as `home` sees it — its own, or the one of
   the module its symbol table says the name comes from — with the verbs of its
   components folded in (spec §5.1, rule 7). */
priv bool isl_protocol_decl(const Ctx *c, const KAst *home, keel_slice_char name, KProtocolDecl *out, int depth) {
    if (depth > 4) return false;
    const KAst *where = home;
    const KSymbol *s = home->symbols ? k_symtab_lookup(home->symbols, name) : NULL;
    if (s && s->origin && s->origin->ast) where = s->origin->ast;
    for (size_t i = 0; i < where->nodes.len; i++) {
        const KAstNode *n = isl_node_at(where, i);
        if (n->kind != K_AST_PROTOCOL || !k_symtab_same_name(isl_tok(where, n->name_first), name)) continue;
        size_t kw = n->first;
        while (kw < n->name_first && !isl_word(where, kw, "protocol")) kw++;
        KToken t = isl_tok(where, kw);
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
            if (!isl_protocol_decl(c, where, out->components[k], &part, depth + 1)) return false;
            for (size_t j = 0; j < part.verb_count && out->verb_count < K_PROTOCOL_MAX_ITEMS; j++)
                out->verbs[out->verb_count++] = part.verbs[j];
            for (size_t j = 0; j < part.assoc_count && out->assoc_count < K_PROTOCOL_MAX_ITEMS; j++)
                out->assoc[out->assoc_count++] = part.assoc[j];
        }
        return true;
    }
    return false;
}

/* Whether the module `own` declares every verb of `pd` (spec §5.1, rule 3),
   naming the ones it lacks in `missing`; a verb whose roles differ from the
   prototype's is protocol-role-mismatch (rule 10). */
/* the last name of the type a function returns, without its stars */
priv keel_slice_char return_name(const KAst *home, const KAstNode *fn) {
    size_t e = fn->name_first;
    while (e > fn->first && isl_punct(home, e - 1, "*")) e--;
    return e > fn->first && (isl_ident(home, e - 1) || token_is_c_word(isl_tok(home, e - 1))) ? isl_tok(home, e - 1)
                                                                                       : (keel_slice_char){0};
}

priv bool isl_satisfies(Ctx *c, const KAst *own, keel_slice_char receiver, const KProtocolDecl *pd, Text *missing, KToken at) {
    bool ok = true;
    for (size_t i = 0; i < pd->verb_count; i++) {
        const KProtocolVerb *v = &pd->verbs[i];
        Sig sig = isl_find_verb(own, v->name, v->arity);
        /* the verb must take this type as its receiver, and not another of the module's */
        if (sig.found && receiver.len && v->receiver < sig.n && !sig.p[v->receiver].is_array &&
            !k_symtab_same_name(sig.p[v->receiver].base, receiver))
            sig.found = false;
        if (!sig.found) {
            if (missing->n) isl_put_str(missing, ", ");
            isl_put(missing, v->name.ptr, v->name.len);
            ok = false;
            continue;
        }
        bool written = false, differ = false;
        for (size_t k = 0; k < sig.n && k < K_PROTOCOL_MAX_PARAMS; k++) {
            if (sig.p[k].role != K_ROLE_NONE) written = true;
            if (sig.p[k].role != v->roles[k] || sig.p[k].inv != v->roles_inv[k]) differ = true;
        }
        if (written && differ)
            isl_diag3(c, K_DIAG_PROTOCOL_ROLE_MISMATCH, at, v->name, pd->name, (keel_slice_char){0});
    }
    /* an associated type binds once: every required verb that returns it
       returns the same type in the implementer (spec §5.1, rule 7) */
    for (size_t t = 0; ok && t < pd->assoc_count; t++) {
        bool again = false;                     /* the same name from two components */
        for (size_t u = 0; u < t; u++) if (k_symtab_same_name(pd->assoc[u], pd->assoc[t])) again = true;
        if (again) continue;
        keel_slice_char bound = {0};
        for (size_t i = 0; i < pd->verb_count; i++) {
            const KProtocolVerb *v = &pd->verbs[i];
            if (!k_symtab_same_name(v->returns, pd->assoc[t])) continue;
            Sig sig = isl_find_verb(own, v->name, v->arity);
            if (!sig.found) continue;
            keel_slice_char r = return_name(own, sig.fn);
            if (!r.len) continue;
            if (!bound.len) bound = r;
            else if (!k_symtab_same_name(bound, r)) {
                isl_diag3(c, K_DIAG_ASSOCIATED_TYPE_CONFLICT, at, pd->assoc[t], bound, r);
                break;
            }
        }
    }
    return ok;
}

/* The associated type the function `fn` returns, written `C.name`; empty when
   its return type is not one. */
priv keel_slice_char returned_associated(const KAst *home, const KAstNode *fn) {
    for (size_t j = fn->first; j + 2 < fn->name_first; j++)
        if (isl_ident(home, j) && isl_punct(home, j + 1, ".") && isl_ident(home, j + 2)) return isl_tok(home, j + 2);
    return (keel_slice_char){0};
}

priv bool isl_returns_associated(const KAst *home, const KAstNode *fn) {
    return returned_associated(home, fn).len != 0;
}

/* The verb of `pd` the call is resolved as: the one whose result is the
   associated type the function returns, or else the first that takes the
   receiver. */
priv const KProtocolVerb *isl_verb_for_return(const KAst *home, const KAstNode *fn, const KProtocolDecl *pd) {
    keel_slice_char assoc = returned_associated(home, fn);
    for (size_t i = 0; assoc.len && i < pd->verb_count; i++)
        if (k_symtab_same_name(pd->verbs[i].returns, assoc)) return &pd->verbs[i];
    for (size_t i = 0; i < pd->verb_count; i++)
        if (pd->verbs[i].receiver == 0) return &pd->verbs[i];
    return NULL;
}

/* ---- calls ------------------------------------------------------------- */

priv keel_slice_char isl_range_text(const KAst *a, Range r) {
    if (r.first >= r.end) return (keel_slice_char){0};
    KToken f = isl_tok(a, r.first), l = isl_tok(a, r.end - 1);
    return (keel_slice_char){ (size_t)(l.ptr + l.len - f.ptr), f.ptr };
}

priv void isl_diag3(Ctx *c, KDiagId id, keel_slice_char at, keel_slice_char x, keel_slice_char y,
                  keel_slice_char z) {
    if (c->quiet || (c->draft_checks_only && id != K_DIAG_USE_OF_DRAFT_FUNCTION)) return;
    diag_emit(c->diag, id, at, (KDiagArgs){{ x, y, z }});
}

/* The shortest name a module is imported under: the alias, when there is one. */
priv keel_slice_char isl_alias_of(const KSymbolTable *symbols, const KModule *m) {
    keel_slice_char best = m->name;
    for (size_t i = 0; i < symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin == m && s->name.len < best.len) best = s->name;
    }
    return best;
}

/* the first token of a piece of source text */
priv KToken isl_enter_text(keel_slice_char text, KLexer *lexer, TKPpKind *pp) {
    lexer_init(lexer, text, NULL);
    return lexer_next(lexer, pp);
}

/* What the `container` production (spec §2.2) makes of an argument: one
   identifier, a shape it admits but this pass cannot type (a field, an index,
   a verb over a container), or C — a literal, an operator, a cast, a call of
   anything but a qualified verb — which gives no container identity (§4.4). */
priv Shape isl_container_shape(const KAst *a, Range r) {
    if (r.end == r.first + 1 && isl_ident(a, r.first)) return SHAPE_NAME;
    size_t depth = 0;
    for (size_t j = r.first; j < r.end; j++) {
        if (isl_punct(a, j, "(")) {
            if (depth == 0) {
                size_t k = isl_close_paren(a, j, r.end);
                if (k != SIZE_MAX && k + 1 < r.end &&
                    (isl_ident(a, k + 1) || token_is_number(isl_tok(a, k + 1)))) return SHAPE_C;   /* a cast */
                bool verb = j >= r.first + 3 && isl_ident(a, j - 1) && isl_punct(a, j - 2, ".") && isl_ident(a, j - 3);
                if (j > r.first && isl_ident(a, j - 1) && !verb) return SHAPE_C;                  /* a C call */
            }
            depth++;
        } else if (isl_punct(a, j, "[") || isl_punct(a, j, "{")) depth++;
        else if (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}")) { if (depth) depth--; }
        else if (depth == 0) {
            KToken t = isl_tok(a, j);
            if (token_is_number(t) || token_is_string(t) || token_is_char(t)) return SHAPE_C;
            bool prefix = j == r.first && (isl_punct(a, j, "*") || isl_punct(a, j, "&"));
            if (!(isl_ident(a, j) || isl_punct(a, j, ".") || isl_punct(a, j, "->") || prefix)) return SHAPE_C;
        }
    }
    return SHAPE_CONTAINER;
}

priv const Local *isl_arg_local(const Ctx *c, Range r) {
    return r.end == r.first + 1 && isl_ident(c->ast, r.first) ? isl_find_local(c, isl_tok(c->ast, r.first)) : NULL;
}

/* ---- seeds from calls ---------------------------------------------------- */

/* The instances the calls of the module take without writing them: a verb of
   `keel.array` over an element type, and a function over a protocol for a
   concrete type (spec §4.4, §4.14). Kept as flat type trees, outside the
   pool, until the closure (one translation at a time). */
/* the table is `Ctx.seed` (parser_islands_internal.h): it lives and dies with one collection */

priv int seed_copy(Ctx *c, int t) {
    if (t < 0 || c->seed.node_count == sizeof c->seed.nodes / sizeof *c->seed.nodes) return -1;
    int at = (int)c->seed.node_count++;
    c->seed.nodes[at] = c->types[t];
    if (c->types[t].kind == KT_MODIFIER)
        for (int i = 0; i < c->types[t].argc; i++) c->seed.nodes[at].arg[i] = seed_copy(c, c->types[t].arg[i]);
    if (c->types[t].kind == KT_ARRAY) c->seed.nodes[at].elem = seed_copy(c, c->types[t].elem);
    return at;
}

priv void isl_record_seed(Ctx *c, int t, const char *symbol, KClosureKind kind, const KModule *module_) {
    if (c->quiet || !*symbol) return;
    for (size_t k = 0; k < c->seed.count; k++) if (!strcmp(c->seed.items[k].symbol, symbol)) return;
    if (c->seed.count == K_SEED_MAX) return;
    int root = kind == K_CLOSURE_INSTANCE ? seed_copy(c, t) : -1;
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

/* A function over a protocol (spec §4.14) whose concrete type is not itself a generic
   instance (the common case: an ordinary `typedef`): `isl_record_seed` cannot carry the
   type's module and C symbol forward (its one `module` is the protocol function's own),
   so this keeps them in the seed directly, pooled the same way `isl_record_seed` pools a
   generic instance's arguments. */
priv void isl_record_protocol_seed_plain(Ctx *c, const char *symbol, const KModule *proto_module,
                                     const KModule *concrete_module, const char *concrete_symbol,
                                     size_t concrete_symbol_len, keel_slice_char fn_name) {
    if (c->quiet || !*symbol) return;
    for (size_t k = 0; k < c->seed.count; k++) if (!strcmp(c->seed.items[k].symbol, symbol)) return;
    if (c->seed.count == K_SEED_MAX) return;
    size_t at;
    if (!pool(c, concrete_symbol, concrete_symbol_len, &at)) return;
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

/* a string into the closure's pool */
priv bool pool(Ctx *c, const char *p, size_t n, size_t *at) {
    KAst *a = c->ast;
    if (n > a->closure_text.cap - a->closure_text.len) {
        if (!c->failed) {
            KToken t = isl_tok(a, a->module);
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

/* the instances the fields of modifier `m` of `home` name, read as the instance `inst`: the
   .type.h of the instance includes or declares each one (backend §4.3.2, rule 2) */
priv size_t modifier_instances(Ctx *c, const KAst *home, const KAstNode *m, int inst, int *found, size_t cap) {
    size_t n = 0, open = m->name_end;
    while (open < m->end && !isl_punct(home, open, "{")) open++;
    for (size_t i = open + 1; i < m->end; i++) {
        if (!(isl_punct(home, i - 1, "{") || isl_punct(home, i - 1, ";"))) continue;
        size_t at = isl_word(home, i, "array") ? i + 1 : i, e = at, depth = 0;
        for (; e < m->end; e++) {   /* the first declarator: `buffer_n(2) T *a, b` */
            if (isl_punct(home, e, "(")) depth++;
            else if (isl_punct(home, e, ")") && depth) depth--;
            else if (!depth && (isl_punct(home, e, ";") || isl_punct(home, e, ",") || isl_punct(home, e, "[") || isl_punct(home, e, "}"))) break;
        }
        if (e >= m->end || e < at + 2 || !isl_ident(home, e - 1)) continue;   /* a pointer to a function names no type here */
        for (e--; e > at && isl_punct(home, e - 1, "*"); e--) {}
        if (e > at) n = isl_instances_in(c, isl_kt_from_home(c, home, isl_range_text(home, (Range){ at, e }), inst), found, n, cap, 0);
    }
    for (size_t i = open + 1; i < m->end; i++) {        /* `T (*pick)(slice.slice T v);` */
        if (!opens_parameters(home, i, SIZE_MAX)) continue;
        size_t close = isl_close_paren(home, i, m->end), depth = 0, from = i + 1;
        if (close == SIZE_MAX) break;
        for (size_t j = i + 1; j <= close; j++) {
            if (isl_punct(home, j, "(") || isl_punct(home, j, "[")) { depth++; continue; }
            if (depth && (isl_punct(home, j, ")") || isl_punct(home, j, "]"))) { depth--; continue; }
            if (depth || (j < close && !isl_punct(home, j, ","))) continue;
            size_t at = parameter_type(home, from), e = j;
            from = j + 1;
            int t = -1;
            if (e > at + 1 && isl_ident(home, e - 1) && !isl_punct(home, e - 2, ".")) {   /* the parameter's name */
                size_t w = e - 1;
                while (w > at && isl_punct(home, w - 1, "*")) w--;
                if (w > at) t = isl_kt_from_home(c, home, isl_range_text(home, (Range){ at, w }), inst);
            }
            if (t < 0 || isl_kt(c, t)->kind == KT_NONE) {
                while (e > at && isl_punct(home, e - 1, "*")) e--;
                t = e > at ? isl_kt_from_home(c, home, isl_range_text(home, (Range){ at, e }), inst) : -1;
            }
            n = isl_instances_in(c, t, found, n, cap, 0);
        }
    }
    return n;
}

/* whether C can name the type of the declaration `n` before defining it (backend §4.3.2, rule 2): a struct
   or union, by a declaration ahead, or the `typedef` of a scalar, by repeating it; not an enum, an array, a
   pointer to a function or a type of C (the rule of emit/use_paths.k, declared_ahead) */
priv bool named_ahead(const KAst *a, const KAstNode *n, int depth) {
    size_t k = n->first;
    if (n->kind != K_AST_TYPE || n->name_first >= n->name_end || depth == 0) return false;
    if (isl_word(a, k, "pub") || isl_word(a, k, "priv")) k++;
    if (!isl_word(a, k, "typedef")) return true;     /* `struct Ok { … };`, used as `struct Ok`: the tag is enough */
    k++;
    if (!isl_punct(a, n->name_first + 1, ";") && !isl_punct(a, n->name_first + 1, ",")) return false;   /* `four[4]` */
    if (isl_word(a, k, "struct") || isl_word(a, k, "union"))
        return isl_punct(a, n->name_first - 1, "}") || isl_punct(a, n->name_first - 1, ",") || n->name_first == k + 2;
    if (!isl_punct(a, n->name_first + 1, ";")) return false;
    static const char *const PLAIN[] = { "const", "volatile", "signed", "unsigned", "short", "int", "long", "float", "double" };
    for (size_t j = k; j < n->name_first; j++) {
        KToken t = isl_tok(a, j);
        bool plain = isl_punct(a, j, "*") || names_primitive((keel_slice_char){ t.len, (char *)t.ptr });
        for (size_t q = 0; q < sizeof PLAIN / sizeof *PLAIN && !plain; q++) plain = isl_word(a, j, PLAIN[q]);
        if (plain) continue;
        for (size_t q = 0; n->name_first == k + 1 && q < a->nodes.len; q++) {   /* `typedef Id Key;` */
            const KAstNode *d = isl_node_at(a, q);
            if (d != n && d->kind == K_AST_TYPE && d->name_first < d->name_end && k_symtab_same_name(isl_tok(a, d->name_first), t))
                return named_ahead(a, d, depth - 1);
        }
        return false;
    }
    return true;
}

/* the declaration of this module whose C symbol is `sym`, past the qualifiers a symbol carries as prefixes */
priv const KAstNode *own_type(const KAst *a, const char *sym, size_t len) {
    static const char *const QUAL[] = { "const_", "volatile_", "atomic_" };
    for (size_t q = 0; q < sizeof QUAL / sizeof *QUAL; ) {
        size_t w = strlen(QUAL[q]);
        if (len > w && memcmp(sym, QUAL[q], w) == 0) { sym += w; len -= w; q = 0; }
        else q++;
    }
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if ((n->kind != K_AST_TYPE && n->kind != K_AST_TAGS) || n->name_first >= n->name_end) continue;
        const KSymbol *s = names_resolve(a->symbols, isl_tok(a, n->name_first));
        char buf[K_SYMBOL_MAX];
        size_t w = s ? names_mangle(s, (keel_slice_char){ sizeof buf, buf }) : 0;
        if (w == len && w <= sizeof buf && memcmp(buf, sym, w) == 0) return n;
    }
    return NULL;
}

/* how the fields of modifier `mod` of `home` hold the argument `k`, counted over the `tags` binders and
   then the `type` ones: 0 not at all, 1 only by pointer, 2 by value (emit/instances.k, binder_use) */
priv int argument_held(const KAst *home, keel_slice_char mod, size_t k) {
    const KAstNode *m = isl_module_node(home);
    KToken name = {0};
    size_t q = 0;
    for (size_t j = m->tags_first; j < m->tags_end && !name.len; j++)
        if (isl_ident(home, j) && !isl_word(home, j, "tags") && q++ == k) name = isl_tok(home, j);
    for (size_t j = m->type_first; j < m->type_end && !name.len; j++)
        if (isl_ident(home, j) && !isl_word(home, j, "type") && q++ == k) name = isl_tok(home, j);
    int held = 0;
    for (size_t i = 0; name.len && i < home->nodes.len; i++) {
        const KAstNode *n = isl_node_at(home, i);
        if (n->kind != K_AST_MODIFIER || n->name_first >= n->name_end || !k_symtab_same_name(isl_tok(home, n->name_first), mod)) continue;
        for (size_t j = n->name_first + 1; j < n->end; j++)
            if (isl_ident(home, j) && k_symtab_same_name(isl_tok(home, j), name)) {
                if (!isl_punct(home, j + 1, "*")) return 2;
                held = 1;
            }
    }
    return held;
}

/* the type of this module whose definition the .type.h of the closure entry `at` needs, or NULL */
priv const KAstNode *needs_own_type(const KAst *a, size_t at, int depth) {
    const KClosure *e = keel_buffer_KClosure_ptr(&a->closure, at);
    if (e->kind != K_CLOSURE_INSTANCE || !e->module || !e->module->ast || depth == 0) return NULL;
    for (size_t k = 0; k < e->argc; k++) {
        int held = argument_held(e->module->ast, e->modifier, k);
        if (e->arg_instance[k] >= 0) {
            const KAstNode *n = held == 2 ? needs_own_type(a, (size_t)e->arg_instance[k], depth - 1) : NULL;
            if (n) return n;
            continue;
        }
        const KAstNode *n = held ? own_type(a, a->closure_text.ptr + e->arg_text[k], e->arg_len[k]) : NULL;
        if (n && (held == 2 || !named_ahead(a, n, 8))) return n;
    }
    return NULL;
}

/* A type of the module that holds an instance by value includes its .type.h; when that one needs a type of
   this module defined, the two headers would include each other, and the C compiler would not know the type. */
priv void check_own_type_instances(Ctx *c) {
    static const char ARROW[] = " \xE2\x86\x92 ";
    KAst *a = c->ast;
    for (size_t i = 0; i < a->islands.len; i++) {   /* the types of the fields: `slice.slice kind → keel_slice_m_kind` */
        const KIsland *is = keel_buffer_KIsland_ptr(&a->islands, i);
        if (is->kind != K_ISLAND_TYPE) continue;
        const KAstNode *holder = NULL;
        for (size_t k = 0; k < a->nodes.len && !holder; k++) {
            const KAstNode *n = isl_node_at(a, k);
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
        for (size_t seen = 0; seen < left - blanks && end < a->tokens.len; end++) seen += isl_tok(a, end).len;
        if (isl_punct(a, end, "*")) continue;
        size_t parens = 0;                              /* a parameter needs no definition */
        for (size_t k = holder->first; k < is->anchor; k++) parens += isl_punct(a, k, "(") ? 1 : isl_punct(a, k, ")") ? (size_t)-1 : 0;
        if (parens) continue;
        for (size_t k = 0; k < a->closure.len; k++) {
            const KClosure *e = keel_buffer_KClosure_ptr(&a->closure, k);
            if (e->symbol_len != len || memcmp(e->symbol, sym, len) != 0) continue;
            const KAstNode *n = needs_own_type(a, k, 8);
            if (n && n->first != holder->first)     /* a type that holds itself is a layout-cycle */
                isl_diag3(c, K_DIAG_INSTANCE_OF_OWN_TYPE, isl_tok(a, is->anchor), isl_range_text(a, (Range){ is->anchor, end }),
                          isl_tok(a, n->name_first), isl_tok(a, n->name_first));
            break;
        }
    }
}

/* the C keyword the type `k` takes when its module declares only the tag (`pub struct Val { … };`, with no
   `typedef`): C does not know the bare name (backend §4.3.2, rule 9). NULL for any other type */
priv const char *bare_tag(const Ctx *c, const KType *k) {
    static const char *const words[] = { "struct", "union", "enum" };
    const char *tag = NULL;
    if (k->kind != KT_NAMED || !k->name.len) return NULL;
    const KAst *home = isl_ast_of(c, k->module);
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *n = isl_node_at(home, i);
        if (n->kind != K_AST_TYPE || n->name_first >= n->name_end || !k_symtab_same_name(isl_tok(home, n->name_first), k->name)) continue;
        size_t at = n->first;
        while (isl_word(home, at, "pub") || isl_word(home, at, "priv")) at++;
        if (isl_word(home, at, "typedef")) return NULL;
        for (size_t w = 0; w < sizeof words / sizeof *words; w++) if (isl_word(home, at, words[w])) tag = words[w];
    }
    return tag;
}

/* Parser §5, codegen §7.3: an instance comes out whole, so the instances its
   fields and its available verbs mention come with it, until nothing new appears. The seeds
   are the instances the module writes (`inst`) and the ones its calls take;
   the result is KAst.closure, with the verbs each instance loses in
   KAst.unavailable (cgen-tool §5.2 prints them). */
priv void close_instances(Ctx *c) {
    KAst *a = c->ast;
    c->type_count = 0;
    c->nest = 1;                            /* no resolution resets the pool under the closure */
    int inst[K_CLOSURE_MAX];
    int from[K_CLOSURE_MAX];
    KClosureOrigin origin[K_CLOSURE_MAX];
    keel_slice_char verb[K_CLOSURE_MAX];
    size_t arity[K_CLOSURE_MAX];
    size_t count = 0;
    for (size_t i = 0; i < a->instances.len && count < K_CLOSURE_MAX; i++) {
        const KInstanceUse *u = keel_buffer_KInstanceUse_ptr(&a->instances, i);
        int t = isl_kt_from_text(c, a->symbols, isl_range_text(a, (Range){ u->first, u->end }));
        if (t < 0 || isl_kt(c, t)->kind != KT_MODIFIER || !*isl_kt(c, t)->symbol) continue;
        inst[count] = t;
        origin[count] = K_CLOSURE_WRITTEN;
        from[count++] = -1;
    }
    for (size_t k = 0; k < c->seed.count && count < K_CLOSURE_MAX; k++) {
        if (c->seed.items[k].kind != K_CLOSURE_INSTANCE) continue;
        bool known = false;
        for (size_t e = 0; e < count; e++) if (!strcmp(isl_kt(c, inst[e])->symbol, c->seed.items[k].symbol)) known = true;
        if (known) continue;
        int t = isl_kt_deep(c, c->seed.nodes, c->seed.items[k].root);
        if (t < 0) break;
        isl_kt_set_symbol(isl_kt(c, t), c->seed.items[k].symbol, strlen(c->seed.items[k].symbol));
        inst[count] = t;
        origin[count] = K_CLOSURE_CALL;
        from[count++] = -1;
    }
    for (size_t q = 0; q < count && !c->failed; q++) {
        const KType *k = isl_kt(c, inst[q]);
        const KAst *home = k->module ? isl_ast_of(c, k->module) : NULL;
        if (!home || home == a) continue;
        for (size_t i = 0; i < home->nodes.len; i++) {
            const KAstNode *fn = isl_node_at(home, i);
            bool fields = fn->kind == K_AST_MODIFIER && fn->name_first < fn->name_end && k_symtab_same_name(isl_tok(home, fn->name_first), k->name);
            if (fn->kind != K_AST_FUNCTION && !fields) continue;
            Param p[K_PARAMS_MAX];
            size_t np = fields ? 0 : isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
            if (np == SIZE_MAX || (np && p[0].is_protocol)) continue;     /* of the module, not of an instance */
            const char *cause = NULL;
            if (!fields && !isl_verb_available(c, home, fn, inst[q], &cause)) continue;
            int pinned = c->type_count;
            int found[16];
            size_t nf = fields ? modifier_instances(c, home, fn, inst[q], found, 16)
                               : isl_instances_in(c, isl_ret_type(c, home, fn, inst[q]), found, 0, 16, 0);
            for (size_t m = 0; m < np; m++) {
                if (p[m].is_type || p[m].is_array) continue;
                Range r = isl_param_type(home, &p[m]);
                if (r.end > r.first) nf = isl_instances_in(c, isl_kt_from_home(c, home, isl_range_text(home, r), inst[q]), found, nf, 16, 0);
            }
            KType scratch[64];
            int roots[16];
            size_t ns = 0, nr = 0;
            for (size_t f = 0; f < nf; f++) {
                bool known = false;
                for (size_t e = 0; e < count; e++) if (!strcmp(isl_kt(c, inst[e])->symbol, isl_kt(c, found[f])->symbol)) known = true;
                for (size_t e = 0; e < nr; e++) if (!strcmp(scratch[roots[e]].symbol, isl_kt(c, found[f])->symbol)) known = true;
                if (known || count + nr >= K_CLOSURE_MAX) continue;
                /* flatten the tree into scratch, re-indexed */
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
                int t = isl_kt_deep(c, scratch, roots[e]);
                if (t < 0) break;
                origin[count] = K_CLOSURE_VERB;
                from[count] = (int)q;
                verb[count] = isl_tok(home, fn->name_first);
                arity[count] = fields ? SIZE_MAX : np;
                inst[count++] = t;
            }
        }
    }
    /* the entries: the written ones in their order, then the others by symbol */
    size_t order[K_CLOSURE_MAX], n = 0, written = 0;
    for (size_t q = 0; q < count; q++) if (origin[q] == K_CLOSURE_WRITTEN) order[n++] = q;
    written = n;
    for (size_t q = 0; q < count; q++) if (origin[q] != K_CLOSURE_WRITTEN) order[n++] = q;
    for (size_t x = written + 1; x < n; x++)
        for (size_t y = x; y > written && strcmp(isl_kt(c, inst[order[y - 1]])->symbol, isl_kt(c, inst[order[y]])->symbol) > 0; y--) {
            size_t tmp = order[y]; order[y] = order[y - 1]; order[y - 1] = tmp;
        }
    int slot[K_CLOSURE_MAX];
    for (size_t x = 0; x < n; x++) slot[order[x]] = (int)x;
    a->closure.len = 0;
    a->unavailable.len = 0;
    for (size_t x = 0; x < n && !c->failed; x++) {
        size_t q = order[x];
        const KType *k = isl_kt(c, inst[q]);
        if (a->closure.len == a->closure.cap) {
            KToken t = isl_tok(a, a->module);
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
            const char *sym = isl_kt_symbol(c, k->arg[g]);
            e.arg_instance[e.argc] = -1;
            for (size_t o = 0; o < count; o++) if (!strcmp(isl_kt(c, inst[o])->symbol, sym) && *sym) e.arg_instance[e.argc] = slot[o];
            if (!pool(c, sym, strlen(sym), &e.arg_text[e.argc])) break;
            /* the C spelling of a type that is no module's (`const char`); else the symbol */
            const KType *ka = isl_kt(c, k->arg[g]);
            keel_slice_char sp = ka->kind == KT_PRIM && ka->spell.len ? isl_kt_spell(ka) : (keel_slice_char){ strlen(sym), (char *)sym };
            /* a qualified named type or instance (`const t_use_record`): its symbol carries the qualifiers as the
               prefixes `const_`, `volatile_`, `atomic_` (instances.k, type_name), which C does not know */
            char qspell[K_SYMBOL_MAX];
            const char *tag = ka->tag ? ka->tag : bare_tag(c, ka);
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
                size_t kw = tag ? strlen(tag) + 1 : 0;              /* `struct ` before the symbol */
                if ((skip || kw) && sym[skip] && qn + kw + rest < sizeof qspell) {
                    if (kw) { memcpy(qspell + qn, tag, kw - 1); qspell[qn + kw - 1] = ' '; }
                    memcpy(qspell + qn + kw, sym + skip, rest);
                    sp = (keel_slice_char){ qn + kw + rest, qspell };
                }
            }
            if (!pool(c, sp.ptr, sp.len, &e.arg_spell[e.argc])) break;
            e.arg_spell_len[e.argc] = sp.len;
            e.arg_len[e.argc++] = strlen(sym);
        }
        /* the verbs the instance loses */
        e.unavailable_first = a->unavailable.len;
        const KAst *home = k->module ? isl_ast_of(c, k->module) : NULL;
        for (size_t i = 0; home && home != a && i < home->nodes.len; i++) {
            const KAstNode *fn = isl_node_at(home, i);
            if (fn->kind != K_AST_FUNCTION) continue;
            Param p[K_PARAMS_MAX];
            size_t np = isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
            if (np == SIZE_MAX || (np && p[0].is_protocol)) continue;
            const char *cause = NULL;
            if (isl_verb_available(c, home, fn, inst[q], &cause)) continue;
            if (a->unavailable.len == a->unavailable.cap) break;
            KUnavailable u = { .verb = isl_tok(home, fn->name_first), .arity = np };
            if (!pool(c, cause ? cause : "", cause ? strlen(cause) : 0, &u.cause_text)) break;
            u.cause_len = cause ? strlen(cause) : 0;
            keel_buffer_storage_KUnavailable_push1(&a->unavailable, u);
        }
        e.unavailable_count = a->unavailable.len - e.unavailable_first;
        keel_buffer_storage_KClosure_push1(&a->closure, e);
    }
    /* the functions over a protocol the calls take, one per concrete type,
       by symbol (codegen §9) */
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

/* ---- extern_c and main (spec §4.1) ------------------------------------ */

/* `priv extern_c [type_h]` asks for the interface and the implementation at
   once (type-layer-on-priv-extern-c), and `main` is not defined inside one
   (main-in-extern-c): it is a function of the module, which takes its prefix. */
priv void check_extern_c(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t kw = n->first;
    while (kw < n->end && !isl_word(a, kw, "extern_c")) kw++;
    if (!n->is_public)
        for (size_t j = kw; j < n->end && j < n->body_first; j++)
            if (isl_word(a, j, "type_h")) { isl_diag3(c, K_DIAG_TYPE_LAYER_ON_PRIV_EXTERN_C, isl_tok(a, kw), none, none, none); break; }
    if (n->body_first == SIZE_MAX) return;
    size_t depth = 0, top = isl_punct(a, n->body_first, "{") ? 1 : 0;   /* the body's span may hold its braces */
    for (size_t j = n->body_first; j < n->body_end; j++) {
        if (isl_punct(a, j, "{") || isl_punct(a, j, "(")) depth++;
        else if (isl_punct(a, j, "}") || isl_punct(a, j, ")")) depth--;
        else if (depth == top && isl_word(a, j, "main") && isl_punct(a, j + 1, "(")) {
            size_t cp = isl_close_paren(a, j + 1, n->body_end);
            if (cp != SIZE_MAX && isl_punct(a, cp + 1, "{")) isl_diag3(c, K_DIAG_MAIN_IN_EXTERN_C, isl_tok(a, j), none, none, none);
        }
    }
}

/* `main` is public (private-main) and has one of the two forms of C:
   `int main(void)` or `int main(int argc, char *argv[])` (invalid-main-signature) */
priv void check_main(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    KToken name = isl_tok(a, fn->name_first);
    if (!token_spelled(name, "main")) return;
    if (!fn->is_public) isl_diag3(c, K_DIAG_PRIVATE_MAIN, name, none, none, none);
    size_t s = fn->first;
    while (s < fn->name_first && (isl_word(a, s, "pub") || isl_word(a, s, "priv"))) s++;
    bool ok = s + 1 == fn->name_first && isl_word(a, s, "int") && isl_punct(a, fn->name_first + 1, "(");
    size_t open = fn->name_first + 1, close = ok ? isl_close_paren(a, open, fn->end) : SIZE_MAX;
    if (close == SIZE_MAX) ok = false;
    else if (close == open + 1 || (close == open + 2 && isl_word(a, open + 1, "void"))) { /* () and (void) */ }
    else {
        /* int NAME , char * NAME [ ]   or   int NAME , char * * NAME */
        size_t j = open + 1;
        ok = isl_word(a, j, "int") && isl_ident(a, j + 1) && isl_punct(a, j + 2, ",") && isl_word(a, j + 3, "char") && isl_punct(a, j + 4, "*");
        if (ok && isl_punct(a, j + 5, "*")) ok = isl_ident(a, j + 6) && j + 7 == close;
        else if (ok) ok = isl_ident(a, j + 5) && isl_punct(a, j + 6, "[") && isl_punct(a, j + 7, "]") && j + 8 == close;
    }
    if (!ok) isl_diag3(c, K_DIAG_INVALID_MAIN_SIGNATURE, name, none, none, none);
}

/* What the v0 grammar recognizes in a signature only to refuse or place it:
   `keel_code` and the mold's `dim` parameter are v1 (spec §4.13), and a role
   stands before a parameter's type, or `child` before the return type
   (spec §4.12). */
priv void check_signature(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    for (size_t j = fn->first; j < fn->name_first; j++) {
        if (isl_word(a, j, "keel_code")) isl_diag3(c, K_DIAG_NOT_IN_V0, isl_tok(a, j), isl_tok(a, j), none, none);
        KRole r = parser_decls_token_role(isl_tok(a, j));
        if (r != K_ROLE_NONE && r != K_ROLE_CHILD) isl_diag3(c, K_DIAG_ROLE_POSITION, isl_tok(a, j), isl_tok(a, j), none, none);
    }
    Param p[K_PARAMS_MAX];
    size_t n = isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    for (size_t k = 0; n != SIZE_MAX && k < n; k++) {
        size_t lead = p[k].lead;
        if (p[k].bad_roles)
            isl_diag3(c, K_DIAG_ROLE_POSITION, isl_tok(a, p[k].first + 1), isl_tok(a, p[k].first + 1), none, none);
        if (isl_word(a, lead, "keel_code") || (isl_word(a, lead, "dim") && lead + 2 == p[k].end && isl_ident(a, lead + 1)))
            isl_diag3(c, K_DIAG_NOT_IN_V0, isl_tok(a, lead), isl_tok(a, lead), none, none);
        if (p[k].role != K_ROLE_NONE && p[k].is_type)
            isl_diag3(c, K_DIAG_ROLE_POSITION, isl_tok(a, p[k].first), isl_tok(a, p[k].first), none, none);
    }
}

/* The names an initializer of a module `constexpr` uses (`pub constexpr size_t B = A * A;`):
   each one is a name of the module, as a use in a function body is (spec §4.2), and gets its
   name island. The initializer has no locals, and a member after `.` or `->` is not a name. */
priv void constexpr_names(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    for (size_t i = n->name_first + 2; i + 1 < n->end; i++) {
        if (!isl_ident(a, i) || isl_punct(a, i - 1, ".") || isl_punct(a, i - 1, "->")) continue;
        if (isl_punct(a, i + 1, "(")) continue;     /* a C function: not ours */
        isl_name_island(c, i);
    }
}

/* A declaration is paired by the same name and arity that identify a
   module verb. The C compiler still checks compatible declarations. */
priv void mark_drafts(KAst *a, KDiagnosticSink *diag) {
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
        while (isl_word(a, first, "pub") || isl_word(a, first, "priv") || isl_word(a, first, "inline"))
            first++;
        /* The fallback declarator reader can see `defer f();` as a
           declaration. It is a file-scope defer and gets its own error. */
        if (isl_word(a, first, "defer")) continue;
        KToken name = isl_tok(a, n->name_first);
        Param params[K_PARAMS_MAX];
        size_t arity = isl_params_of(a, n, params, K_PARAMS_MAX, NULL);
        n->is_draft = true;
        for (size_t j = 0; arity != SIZE_MAX && j < a->nodes.len; j++) {
            const KAstNode *other = isl_node_at(a, j);
            if (other->kind != K_AST_FUNCTION || other->body_first == SIZE_MAX ||
                !k_symtab_same_name(name, isl_tok(a, other->name_first))) continue;
            if (isl_params_of(a, other, params, K_PARAMS_MAX, NULL) == arity) {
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

/* Pass 3 (parser-design §3), stages 4a to 4h: the islands of the file's own
   declarations, in signatures and bodies, and of its `extent` structs. The caller supplies ast->islands and ast->island_text;
   this fills them, sorted by anchor. A generic module is a template: it has
   no concrete islands, as it has no concrete instances. When for_generation
   is set, a reference to a draft function is an error. */

pub bool collect(KAst *a, KDiagnosticSink *diag, bool for_generation) {
    a->islands.len = 0;
    a->island_text.len = 0;
    a->traversals.len = 0;
    a->closure_text.len = 0;
    a->closure.len = 0;
    a->unavailable.len = 0;
    if (!a->symbols) return true;
    static Surface surface[K_SURFACE_MAX];
    mark_drafts(a, diag);
    Ctx ctx = { .ast = a, .diag = diag, .surface = surface,
                .check_draft_uses = for_generation && a->imports_or_declares_drafts };
    isl_check_modifiers(&ctx);
    isl_check_declarations(&ctx);
    isl_check_protocols(&ctx);
    if (isl_generic(a)) {
        isl_check_generic(&ctx);
        if (ctx.check_draft_uses) {
            /* Binder-dependent bodies are checked when instantiated. Fixed
               inline bodies go into the shared header even without an instance. */
            ctx.draft_checks_only = true;
            for (size_t i = 0; i < a->nodes.len; i++) {
                const KAstNode *fn = isl_node_at(a, i);
                if (fn->kind == K_AST_FUNCTION && fn->body_first != SIZE_MAX && !isl_names_instance(a, fn))
                    isl_walk(&ctx, fn);
            }
        }
        return true;
    }
    isl_check_collisions(&ctx);
    isl_check_alias_types(&ctx);
    isl_check_layout(&ctx);
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind == K_AST_INSTANCE) isl_instance_decl(&ctx, n);
        if (n->kind == K_AST_EXTERN_C) check_extern_c(&ctx, n);
        if (n->kind == K_AST_FUNCTION && n->name_first != n->name_end) check_main(&ctx, n);
        if (n->kind == K_AST_FUNCTION) isl_check_jumps(&ctx, n);
        {
            size_t f = n->first;
            while (f < n->end && (isl_word(a, f, "pub") || isl_word(a, f, "priv") || isl_word(a, f, "inline"))) f++;
            if (n->kind != K_AST_MODULE && isl_word(a, f, "defer"))
                isl_diag3(&ctx, K_DIAG_DEFER_AT_FILE_SCOPE, isl_tok(a, f), (keel_slice_char){0}, (keel_slice_char){0},
                      (keel_slice_char){0});
        }
        if (n->kind == K_AST_CONSTEXPR) {
            size_t kw = n->first;
            while (kw < n->end && !isl_word(a, kw, "constexpr")) kw++;
            isl_check_constexpr(&ctx, kw, n->end);
        }
    }
    /* what the file declares at file scope is known to every function, wherever
       it stands in the file: read those declarations first, printing nothing */
    ctx.quiet = true;
    size_t seen = 0;
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_VARIABLE || n->first < seen) continue;
        seen = n->end;
        isl_walk(&ctx, n);
        for (size_t k = ctx.global_count; k < ctx.local_count && ctx.global_count < K_LOCALS_MAX; k++)
            if (ctx.locals[k].depth == 0) {
                ctx.globals[ctx.global_count] = ctx.locals[k];
                ctx.globals[ctx.global_count++].global = true;
            }
    }
    ctx.quiet = false;
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        bool shared = i > 0 && isl_node_at(a, i - 1)->first == n->first;   /* the declarators of one declaration */
        if ((n->kind == K_AST_TYPE || n->kind == K_AST_MODIFIER) && !shared) unknown_arguments_of_type(&ctx, n);
    }
    for (size_t i = 0; i < a->nodes.len; i++)
        if (isl_node_at(a, i)->kind == K_AST_FUNCTION) { check_signature(&ctx, isl_node_at(a, i)); isl_check_protocol_roles(&ctx, isl_node_at(a, i)); }
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++)
        if (isl_node_at(a, i)->kind == K_AST_TYPE) {
            ctx.local_count = ctx.global_count;
            memcpy(ctx.locals, ctx.globals, ctx.global_count * sizeof *ctx.globals);
            isl_extent_island(&ctx, isl_node_at(a, i));
            isl_struct_fields(&ctx, isl_node_at(a, i));
            isl_typedef_specifier(&ctx, isl_node_at(a, i));
        }
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_CONSTEXPR) continue;
        ctx.local_count = ctx.global_count;         /* the module's scope: its variables only */
        memcpy(ctx.locals, ctx.globals, ctx.global_count * sizeof *ctx.globals);
        constexpr_names(&ctx, n);
    }
    size_t covered = 0;
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if ((n->kind != K_AST_FUNCTION && n->kind != K_AST_VARIABLE) ||
            (for_generation && n->is_draft)) continue;
        if (n->first < covered) continue;       /* declarators of one declaration share its span */
        covered = n->end;
        isl_walk(&ctx, n);
    }
    if (!ctx.failed) close_instances(&ctx);
    if (!ctx.failed) check_own_type_instances(&ctx);
    return !ctx.failed;
}

/* whether `fn` names one of the module's binders or its modifier: the share of
   an instance (the rule of emit_generic_generic_out, codegen design §7) */
priv bool isl_names_instance(const KAst *a, const KAstNode *fn) {
    for (size_t i = fn->first; i < fn->end; i++) {
        if (!isl_ident(a, i)) continue;
        KToken t = isl_tok(a, i);
        if (isl_is_modifier(a, t)) return true;
        const KAstNode *m = isl_module_node(a);
        size_t first[3] = { m->dim_first, m->tags_first, m->type_first }, end[3] = { m->dim_end, m->tags_end, m->type_end };
        for (int r = 0; r < 3; r++)
            for (size_t j = first[r]; j < end[r]; j++)
                if (isl_ident(a, j) && k_symtab_same_name(isl_tok(a, j), t)) return true;
    }
    return false;
}

/* The islands of one instance of the generic module `generic` (codegen design §7):
   the functions that name a binder or the module's modifier, walked as the
   instance reads them — a binder is its argument, the modifier written bare is
   the instance. `self` is the generic's module; `symbol` the instance's C symbol;
   `arg` the C symbols of the type arguments, in the order of the `module` line.
   Fills ast->islands and ast->island_text as parser_islands_collect does; the caller
   empties them before the next instance. Diagnostics go to `diag`, which the
   caller may drop: the generic was checked as a template. */

pub bool collect_instance(KAst *a, const KIslandInstance *inst, KDiagnosticSink *diag,
                                bool for_generation) {
    /* a function over a protocol in a module that is not generic is read too: its body's
       verbs of the protocol are the concrete type's (spec §4.14, rule 5). That module is
       emitted from its own islands and closure, so they are kept and this walk appends to
       them; the caller restores the lengths (stop_gen.k, emit_protocol_functions) */
    bool keep = a->symbols && inst->proto_fn.len && !isl_generic(a);
    if (!keep) {
        a->islands.len = 0;
        a->island_text.len = 0;
        a->traversals.len = 0;
    }
    if (!a->symbols || (!isl_generic(a) && !keep) || inst->argc > K_SPEC_MAX_ARGS) return false;
    static Surface surface[K_SURFACE_MAX];
    static Ctx ctx;
    bool has_drafts = a->imports_or_declares_drafts ||
        (inst->self && inst->self->ast && inst->self->ast->imports_or_declares_drafts);
    ctx = (Ctx){ .ast = a, .diag = diag, .surface = surface, .inst_mode = true,
                 .keep_islands = keep, .check_draft_uses = for_generation && has_drafts };
    /* the instance's type, index 0, over its arguments, 1..argc */
    KType *k = &ctx.inst_types[0];
    *k = (KType){ .kind = KT_MODIFIER, .module = inst->self, .name = inst->modifier, .elem = -1 };
    isl_kt_set_symbol(k, inst->symbol.ptr, inst->symbol.len);
    for (size_t i = 0; i < inst->argc; i++) {
        KType *x = &ctx.inst_types[i + 1];
        *x = (KType){ .kind = names_primitive(inst->arg[i]) ? KT_PRIM : KT_NAMED, .name = inst->arg[i], .elem = -1 };
        isl_kt_set_symbol(x, inst->arg[i].ptr, inst->arg[i].len);
        k->arg[k->argc++] = (int)i + 1;
    }
    ctx.inst_n = (int)inst->argc + 1;
    if (inst->proto_fn.len) {
        /* the concrete type of a function over a protocol */
        const KAst *own = inst->self ? inst->self->ast : NULL;
        if (!own) return false;
        ctx.proto_mode = true;
        ctx.proto_own = own;
        ctx.proto_array = isl_module_named(own, "keel.array");
        for (size_t i = 0; i < own->nodes.len; i++) {
            const KAstNode *m = isl_node_at(own, i);
            if (m->kind != K_AST_MODIFIER) continue;
            for (size_t j = m->name_first; j < m->end; j++) if (isl_word(own, j, "byref")) ctx.proto_byref = true;
        }
    }
    memcpy(ctx.types, ctx.inst_types, (size_t)ctx.inst_n * sizeof *ctx.types);
    ctx.type_count = ctx.inst_n;
    /* the declarations of the instance that are types: the modifier's fields and the
       typedefs that name a binder or the modifier hold types of other modules */
    for (size_t i = 0; i < a->nodes.len && !ctx.failed && !inst->proto_fn.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_MODIFIER && !(n->kind == K_AST_TYPE && isl_names_instance(a, n))) continue;
        isl_struct_fields(&ctx, n);
        if (n->kind == K_AST_TYPE) isl_typedef_specifier(&ctx, n);
    }
    size_t covered = 0;
    for (size_t i = 0; i < a->nodes.len && !ctx.failed; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_FUNCTION || n->first < covered || (for_generation && n->is_draft)) continue;
        if (inst->proto_fn.len) {
            Param p[K_PARAMS_MAX];
            size_t np = isl_params_of(a, n, p, K_PARAMS_MAX, NULL);
            if (np == SIZE_MAX || !np || !p[0].is_protocol || !k_symtab_same_name(isl_tok(a, n->name_first), inst->proto_fn)) continue;
        } else if (!isl_names_instance(a, n)) continue;
        covered = n->end;
        isl_walk(&ctx, n);
    }
    /* the instances the bodies use, and their own closure: the headers they need */
    if (!keep) {
        a->closure.len = 0;
        a->closure_text.len = 0;
    }
    ctx.inst_mode = false;
    if (!ctx.failed) close_instances(&ctx);
    return !ctx.failed;
}

/* ---- container types ---------------------------------------------------- */

priv KType *isl_kt(Ctx *c, int t) { return &c->types[t]; }

/* the symbol of a type in the pool; empty for one that could not be made */
priv const char *isl_kt_symbol(const Ctx *c, int t) { return t >= 0 ? c->types[t].symbol : ""; }

priv int isl_kt_new(Ctx *c) {
    if (c->type_count == K_TYPES_MAX) return -1;
    c->types[c->type_count] = (KType){ .elem = -1 };
    return c->type_count++;
}

priv int kt_copy(Ctx *c, int t) {
    if (t < 0) return -1;
    int n = isl_kt_new(c);
    if (n >= 0) c->types[n] = c->types[t];
    return n;
}

priv void isl_kt_set_symbol(KType *k, const char *s, size_t n) {
    if (n < K_SYMBOL_MAX) { memcpy(k->symbol, s, n); k->symbol[n] = 0; }
}

/* A primitive argument may come from a synthetic specifier. Keep its spelling
 * inside the type so ordinary copies into closure seeds retain it. */
priv void kt_own_spell(KType *type_) {
    if (!type_->spell.len || type_->spell.len > sizeof type_->qspell) return;
    memcpy(type_->qspell, type_->spell.ptr, type_->spell.len);
    type_->spell.ptr = NULL;
}

/* the module's own AST; the file being read has no KModule yet */
priv const KAst *isl_ast_of(const Ctx *c, const KModule *m) { return m && m->ast ? m->ast : c->ast; }

/* the module whose retained tree is `home`, through the file's table */
priv const KModule *ast_module(const Ctx *c, const KAst *home) {
    for (size_t i = 0; i < c->ast->symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(c->ast->symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin && s->origin->ast == home) return s->origin;
    }
    return NULL;
}

/* the C symbol of a modifier's instance: the modifier's name and its arguments' */
priv void kt_compose(Ctx *c, int t, const KSymbol *modifier_) {
    KType *k = isl_kt(c, t);
    char buf[K_SYMBOL_MAX];
    size_t n = names_mangle(modifier_, (keel_slice_char){ sizeof buf, buf });
    if (n > sizeof buf) return;
    for (int i = 0; i < k->argc; i++) {
        const char *s = isl_kt_symbol(c, k->arg[i]);
        size_t len = strlen(s);
        if (!len || n + 1 + len >= sizeof buf) return;
        buf[n++] = '_';
        memcpy(buf + n, s, len);
        n += len;
    }
    isl_kt_set_symbol(k, buf, n);
}

/* A type written in `symbols`' scope. */
/* A target written as a `typedef` of an instance (`typedef buffer u8 text;`, then `text t = buffer.of(...)`)
 * is that instance: the table keeps the aliased specifier (spec §4.2, `known-type`). The instance stays the
 * original one (`keel_buffer_u8`); the alias only names it. */
priv bool target_is_instance(const KAst *a, const KSpecifier *spec) {
    if (spec->kind == K_SPEC_MODIFIER) return true;
    if (spec->kind != K_SPEC_NAMED_TYPE) return false;
    const KSymbol *s = names_resolve(a->symbols, spec->type_name);
    return s && s->kind == K_SYM_TYPE && s->alias.len;
}

priv int isl_kt_from_text_depth(Ctx *c, const KSymbolTable *symbols, keel_slice_char text, int depth) {
    int t = isl_kt_new(c);
    if (t < 0) return -1;
    char sym[K_SYMBOL_MAX];
    size_t n = instances_spec_symbol(text, symbols, sym, sizeof sym);
    if (n != SIZE_MAX) isl_kt_set_symbol(isl_kt(c, t), sym, n);
    isl_kt(c, t)->spell = text;
    KLexer lexer;
    TKPpKind pp;
    KToken first = isl_enter_text(text, &lexer, &pp);
    while (first.len && (token_spelled(first, "const") || token_spelled(first, "volatile") ||
                         token_spelled(first, "_Atomic")))
        first = lexer_next(&lexer, &pp);
    KSpecifier spec;
    KToken next = {0};
    /* `unsigned char` is the keel type `u8` (spec §4.2, rule 3): C writes it as the symbol says, not as written */
    if (n != SIZE_MAX && first.len) {
        KLexer peek = lexer;
        TKPpKind peek_pp = pp;
        KToken after = lexer_next(&peek, &peek_pp);
        if (names_c_arith_word(first) || (token_is_c_word_named(first, "char") && names_c_arith_word(after)))
            isl_kt(c, t)->spell = (keel_slice_char){0};
        /* a `struct` the module declares has its tag renamed (`struct recs_Person`): the instance spells it by its symbol */
        const char *kw = token_is_c_word_named(first, "struct") ? "struct" : token_is_c_word_named(first, "union") ? "union"
                       : token_is_c_word_named(first, "enum") ? "enum" : NULL;
        if (kw) { isl_kt(c, t)->spell = (keel_slice_char){0}; isl_kt(c, t)->tag = kw; }
    }
    if (!first.len || !token_is_ident(first) ||
        !parser_declarator_known_type(&lexer, first, symbols, &spec, &next, &pp) || spec.kind == K_SPEC_NONE) {
        isl_kt(c, t)->kind = n != SIZE_MAX ? KT_PRIM : KT_NONE;       /* `char`, `struct S`, ... */
        if (n != SIZE_MAX) kt_own_spell(isl_kt(c, t));
        return t;
    }
    if (spec.kind == K_SPEC_NAMED_TYPE) {
        const KSymbol *s = names_resolve(symbols, spec.type_name);
        /* `typedef buffer u8 text;`: the name stands for that instance, written in the module that declares it.
         * A typedef is transparent all the way down (`typedef slice.cursor cursor;` over `pub typedef struct
         * {...} cursor;`, neither a modifier): any recognized kind the chase reaches is the real type, not just
         * a modifier instance — only an unresolved link (KT_NONE) falls back to this alias's own named identity. */
        if (s && s->kind == K_SYM_TYPE && s->alias.len && depth < K_SPEC_MAX_DEPTH) {
            const KSymbolTable *home = s->origin && s->origin->ast ? s->origin->ast->symbols : symbols;
            int al = isl_kt_from_text_depth(c, home, s->alias, depth + 1);
            if (al >= 0 && isl_kt(c, al)->kind != KT_NONE) {
                isl_kt(c, al)->via = s;
                if (n != SIZE_MAX) isl_kt_set_symbol(isl_kt(c, al), sym, n);
                return al;
            }
        }
        isl_kt(c, t)->kind = names_primitive(spec.type_name) ? KT_PRIM : KT_NAMED;
        if (isl_kt(c, t)->kind == KT_PRIM) kt_own_spell(isl_kt(c, t));
        if (s) { isl_kt(c, t)->module = s->origin; isl_kt(c, t)->name = s->name; }
        return t;
    }
    const KSymbol *m = names_resolve(symbols, spec.modifier_name);
    isl_kt(c, t)->kind = KT_MODIFIER;
    if (m) { isl_kt(c, t)->module = m->origin; isl_kt(c, t)->name = m->name; }
    for (size_t i = 0; i < spec.arg_count; i++) {
        int arg = isl_kt_from_text_depth(c, symbols, spec.args[i], 0);
        if (isl_kt(c, t)->argc < K_SPEC_MAX_ARGS) isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
    }
    return t;
}

priv int isl_kt_from_text(Ctx *c, const KSymbolTable *symbols, keel_slice_char text) {
    return isl_kt_from_text_depth(c, symbols, text, 0);
}

/* the type `text` the file writes; in a generic read as an instance, its binders are the arguments */
priv int isl_kt_written(Ctx *c, keel_slice_char text) {
    return c->inst_mode ? isl_kt_from_home(c, c->ast, text, 0) : isl_kt_from_text(c, c->ast->symbols, text);
}

/* whether the declaration whose declarator's name is token `at` starts with `const` */
priv bool declared_const(const KAst *a, size_t at) {
    size_t first = at, depth = 0;
    while (first > 0) {
        if (isl_punct(a, first - 1, ")") || isl_punct(a, first - 1, "]")) depth++;
        else if (isl_punct(a, first - 1, "(") || isl_punct(a, first - 1, "[")) { if (!depth) break; depth--; }
        else if (!depth && (isl_punct(a, first - 1, ";") || isl_punct(a, first - 1, "{") || isl_punct(a, first - 1, "}") ||
                            isl_punct(a, first - 1, ",") || isl_punct(a, first - 1, ":"))) break;
        first--;
    }
    while (first < at && (isl_word(a, first, "volatile") || isl_word(a, first, "static") || isl_word(a, first, "register") ||
                          isl_word(a, first, "priv") || isl_word(a, first, "pub") || isl_word(a, first, "parent") || isl_word(a, first, "child"))) first++;
    return first < at && isl_word(a, first, "const");
}

priv int kt_of_local(Ctx *c, const Local *l) {
    int t;
    if (l->rank > 0) {
        t = isl_kt_new(c);
        if (t < 0) return -1;
        /* the element of the `array` a protocol function reads is the concrete type's
           argument, a C symbol (`keel_routine_slot_ag2_Ag`), not a type written in a module */
        int element = c->proto_mode && c->proto_array ? kt_copy(c, 1)
                    : c->inst_mode ? isl_kt_from_home(c, c->ast, l->element, 0)
                                   : isl_kt_from_text(c, c->ast->symbols, l->element);
        isl_kt(c, t)->kind = KT_ARRAY;
        isl_kt(c, t)->rank = l->rank;
        isl_kt(c, t)->dims = l->dims;
        isl_kt(c, t)->elem = element;
    } else if (l->proto_param) {
        t = c->proto_mode ? kt_copy(c, 0) : isl_kt_new(c);   /* the protocol parameter: the concrete type */
    } else if (l->spec.kind == K_SPEC_NONE) {
        t = isl_kt_new(c);
    } else if (c->proto_mode && !names_resolve(c->ast->symbols, l->spec.text)) {
        t = kt_copy(c, 0);                            /* the protocol parameter: the concrete type */
    } else if (c->inst_mode) {
        t = isl_kt_from_home(c, c->ast, l->spec.text, 0);
    } else {
        t = isl_kt_from_text(c, c->ast->symbols, l->spec.text);
    }
    if (t >= 0) {
        isl_kt(c, t)->pointers = l->rank > 0 ? 0 : l->pointers;
        isl_kt(c, t)->c_rank = l->rank > 0 ? 0 : l->c_rank;
        isl_kt(c, t)->lvalue = true;
        isl_kt(c, t)->is_const = declared_const(c->ast, l->decl_at);
    }
    return t;
}

/* the type parameters of a generic module, in the order of its `module` line */
priv size_t isl_binders_of(const KAst *home, keel_slice_char out[8]) {
    const KAstNode *m = isl_module_node(home);
    size_t n = 0;
    for (size_t j = m->tags_first; j < m->tags_end; j++) if (isl_ident(home, j) && n < 8) out[n++] = isl_tok(home, j);
    for (size_t j = m->type_first; j < m->type_end; j++) if (isl_ident(home, j) && n < 8) out[n++] = isl_tok(home, j);
    return n;
}

/* The dimensions of a modifier written in a generic module (`mat(C,R)`), seen from
   an instance of it: a `dim` binder of `home` is the instance's value, a number is
   itself. The values are the `_<N>` groups of the instance's symbol that come before
   its type arguments. The symbol of `t` gains them between the modifier and the
   arguments (backend §2.1.1). False when a dimension is neither (an expression, a
   constant): the type then has no symbol, and is no concrete instance. */
priv bool kt_apply_dims(Ctx *c, const KAst *home, int inst, int t, const KSymbol *modifier_, const KSpecifier *spec) {
    keel_slice_char val[K_SPEC_MAX_DIMS];
    size_t nd = 0;
    const KAstNode *mod = isl_module_node(home);
    for (size_t j = mod->dim_first; j < mod->dim_end; j++) if (isl_ident(home, j)) nd++;
    if (nd > K_SPEC_MAX_DIMS) return false;
    if (inst >= 0 && nd) {
        const KType *it = isl_kt(c, inst);
        size_t end = strlen(it->symbol);
        for (int g = it->argc; g-- > 0; ) {
            size_t al = strlen(isl_kt_symbol(c, it->arg[g]));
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
            if (!isl_ident(home, j)) continue;
            KToken b = isl_tok(home, j);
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
    KType *k = isl_kt(c, t);
    for (int i = 0; i < k->argc; i++) {
        const char *s = isl_kt_symbol(c, k->arg[i]);
        size_t len = strlen(s);
        if (!len || n + 1 + len >= sizeof buf) return false;
        buf[n++] = '_';
        memcpy(buf + n, s, len);
        n += len;
    }
    isl_kt_set_symbol(k, buf, n);
    return true;
}

/* The instance of `module` for a `parent` receiver whose declared type writes
   the module's own `dim` binders in parens, in some order (`parent mat(C,R) T
   source`, same module or another's): the argument `arg` is a concrete
   instance of `module`, and its dimensions, read in the order the parameter
   writes them, are the binders they stand for. Inverting that correspondence
   gives the self instance's own dimensions, in the module's declared order —
   the one `call_core`'s `recv` must bind to, not `arg` itself (achados 2026-
   11-30, matrix/swapped_source). False when a written dimension is not one
   of the module's own binders, their count does not match its arity, or
   `arg` names no concrete instance. */
priv int kt_invert_dims(Ctx *c, const KAst *home, const KModule *module_, const KSymbol *modifier_,
                           const KType *arg, size_t open, size_t close) {
    const KAstNode *mod = isl_module_node(home);
    keel_slice_char val[K_SPEC_MAX_DIMS];
    size_t nd = 0;
    for (size_t j = mod->dim_first; j < mod->dim_end; j++) if (isl_ident(home, j)) nd++;
    if (!nd || nd > K_SPEC_MAX_DIMS || arg->argc > K_SPEC_MAX_ARGS || !*arg->symbol) return -1;
    size_t end = strlen(arg->symbol);
    for (int g = arg->argc; g-- > 0; ) {
        size_t al = strlen(isl_kt_symbol(c, arg->arg[g]));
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
        if (isl_punct(home, j, ",")) continue;
        if (pos >= nd || !isl_ident(home, j)) return -1;
        size_t p = 0, found = SIZE_MAX;
        for (size_t k = mod->dim_first; k < mod->dim_end; k++) {
            if (!isl_ident(home, k)) continue;
            if (k_symtab_same_name(isl_tok(home, k), isl_tok(home, j))) { found = p; break; }
            p++;
        }
        if (found == SIZE_MAX) return -1;    /* a fixed number, not a binder: not invertible here */
        val[found] = aval[pos++];
    }
    if (pos != nd) return -1;
    int t = isl_kt_new(c);
    if (t < 0) return -1;
    KType *k = isl_kt(c, t);
    k->kind = KT_MODIFIER;
    k->module = module_;
    k->name = modifier_->name;
    for (int i = 0; i < arg->argc; i++) k->arg[k->argc++] = kt_copy(c, arg->arg[i]);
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
        const char *s = isl_kt_symbol(c, k->arg[i]);
        size_t len = strlen(s);
        if (!len || n + 1 + len >= sizeof buf) return -1;
        buf[n++] = '_';
        memcpy(buf + n, s, len);
        n += len;
    }
    isl_kt_set_symbol(k, buf, n);
    return t;
}

/* Whether `p`'s written type is its base identifier immediately followed by
   `(`: the parens of an explicit, possibly permuted, dimension list (as
   opposed to the bare modifier name). `*open` is the `(` token's index. */
priv bool kt_param_dims_paren(const KAst *home, const Param *p, size_t *open) {
    for (size_t j = p->first; j < p->end; j++) {
        if (!isl_ident(home, j) || !k_symtab_same_name(isl_tok(home, j), p->base)) continue;
        if (j + 1 < p->end && isl_punct(home, j + 1, "(")) { *open = j + 1; return true; }
        return false;
    }
    return false;
}

/* The module's own modifier `name`, seen from instance `inst` of it: the same
   dimensions and type arguments, so a bare `index` written in `box` is
   `index` of the instance's arguments and not `box` itself (spec §4.3, a module
   may declare several modifiers). Only the modifier's part of the symbol differs. */
priv int kt_sibling(Ctx *c, const KAst *home, int inst, KToken name) {
    int t = kt_copy(c, inst);
    if (t < 0) return -1;
    KType *k = isl_kt(c, t);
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
    isl_kt_set_symbol(k, buf, nn + (len - on));
    k->name = name;
    return t;
}

/* A local typedef keeps its C name when emitted directly. As a type
 * argument it contributes the identity of the type it aliases. */
priv int kt_argument_from_home(Ctx *c, const KAst *home, keel_slice_char text, int inst) {
    int arg = isl_kt_from_home(c, home, text, inst);
    if (arg >= 0 && isl_kt(c, arg)->kind == KT_NAMED) {
        const KSymbol *s = names_resolve(home->symbols, isl_kt(c, arg)->name);
        if (s && s->kind == K_SYM_TYPE && s->alias.len)
            return isl_kt_from_text(c, home->symbols, text);
    }
    return arg;
}

/* A type written in a generic module `home`, seen from an instance of it: the
   type parameters are the instance's arguments, and the module's own modifier,
   or an imported one written without arguments, takes them as they stand. */
priv int isl_kt_from_home_inner(Ctx *c, const KAst *home, keel_slice_char text, int inst) {
    KLexer lexer;
    TKPpKind pp;
    KToken first = isl_enter_text(text, &lexer, &pp);
    while (first.len && (token_spelled(first, "const") || token_spelled(first, "volatile") ||
                         token_spelled(first, "_Atomic")))
        first = lexer_next(&lexer, &pp);
    if (!first.len) return -1;
    keel_slice_char body = { (size_t)(text.ptr + text.len - first.ptr), first.ptr };
    KToken after = lexer_next(&lexer, &pp);
    keel_slice_char binders[8];
    size_t nb = isl_binders_of(home, binders);

    /* `slice.slice`, an imported modifier written qualified and without
       arguments, takes them as they stand, like the bare `slice` (spec §4.3) */
    if (token_is_punct(after, ".")) {
        KLexer look;
        KToken rest;
        TKPpKind lpp;
        KToken head = isl_enter_text(body, &look, &lpp);
        keel_slice_char qualified = parser_scan_qualified_name(&look, head, &rest, &lpp);
        const KSymbol *s = rest.len ? NULL : names_resolve(home->symbols, qualified);
        if (s && s->kind == K_SYM_MODIFIER && s->origin) {
            int t = isl_kt_new(c);
            if (t < 0) return -1;
            isl_kt(c, t)->kind = KT_MODIFIER;
            isl_kt(c, t)->module = s->origin;
            isl_kt(c, t)->name = s->name;
            for (int i = 0; i < s->arity - s->dim_arity && i < K_SPEC_MAX_ARGS; i++) {
                int arg = inst >= 0 && i < isl_kt(c, inst)->argc ? kt_copy(c, isl_kt(c, inst)->arg[i]) : -1;
                if (arg < 0) return -1;
                isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
            }
            kt_compose(c, t, s);
            return t;
        }
    }

    if (!after.len) {                                   /* one name */
        for (size_t p = 0; p < nb; p++)
            if (k_symtab_same_name(binders[p], first)) {
                if (inst < 0 || p >= (size_t)isl_kt(c, inst)->argc) return -1;
                return kt_copy(c, isl_kt(c, inst)->arg[p]);
            }
        if (isl_is_modifier(home, first)) return kt_sibling(c, home, inst, first);
        /* the module's own type wins over one `types` injected (spec §4.1):
           `cursor` in keel.buffer is keel.buffer's, not keel.slice's */
        for (size_t i = 0; i < home->nodes.len; i++) {
            const KAstNode *d = isl_node_at(home, i);
            if (d->kind != K_AST_TYPE || !k_symtab_same_name(isl_tok(home, d->name_first), first)) continue;
            int t = isl_kt_new(c);
            if (t < 0) return -1;
            isl_kt(c, t)->kind = KT_NAMED;
            isl_kt(c, t)->name = first;
            for (size_t k = 0; home->symbols && k < home->symbols->len; k++) {
                const KSymbol *q = keel_buffer_KSymbol_ptr(home->symbols, k);
                if (q->kind == K_SYM_TYPE && k_symtab_same_name(q->name, first) && q->origin &&
                    q->origin->ast == home) {
                    char buf[K_SYMBOL_MAX];
                    size_t n = names_mangle(q, (keel_slice_char){ sizeof buf, buf });
                    if (n < sizeof buf) isl_kt_set_symbol(isl_kt(c, t), buf, n);
                    isl_kt(c, t)->module = q->origin;
                }
            }
            return t;
        }
        const KSymbol *s = names_resolve(home->symbols, first);
        if (s && s->kind == K_SYM_MODIFIER && s->origin) {
            int t = isl_kt_new(c);
            if (t < 0) return -1;
            isl_kt(c, t)->kind = KT_MODIFIER;
            isl_kt(c, t)->module = s->origin;
            isl_kt(c, t)->name = s->name;
            for (int i = 0; i < s->arity - s->dim_arity && i < K_SPEC_MAX_ARGS; i++) {
                int arg = inst >= 0 && i < isl_kt(c, inst)->argc ? kt_copy(c, isl_kt(c, inst)->arg[i]) : -1;
                if (arg < 0) return -1;
                isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
            }
            kt_compose(c, t, s);
            return t;
        }
        return isl_kt_from_text(c, home->symbols, text);
    }

    KLexer again;
    KSpecifier spec;
    KToken next = {0};
    KToken head = isl_enter_text(body, &again, &pp);
    if (!token_is_ident(head) || !parser_declarator_known_type(&again, head, home->symbols, &spec, &next, &pp) ||
        spec.kind != K_SPEC_MODIFIER) {
        /* `outcome buffer` in keel.buffer: a one-argument modifier over the
           module's own modifier, written bare, which the scanner does not take */
        const KSymbol *m = token_is_ident(head) ? names_resolve(home->symbols, head) : NULL;
        if (m && m->kind == K_SYM_MODIFIER && m->origin && m->arity - m->dim_arity == 1) {
            keel_slice_char rest = { (size_t)(body.ptr + body.len - after.ptr), after.ptr };
            int arg = kt_argument_from_home(c, home, rest, inst);
            int t = arg >= 0 ? isl_kt_new(c) : -1;
            if (t >= 0 && *isl_kt(c, arg)->symbol) {
                isl_kt(c, t)->kind = KT_MODIFIER;
                isl_kt(c, t)->module = m->origin;
                isl_kt(c, t)->name = m->name;
                isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
                kt_compose(c, t, m);
                return t;
            }
        }
        return isl_kt_from_text(c, home->symbols, text);
    }
    const KSymbol *m = names_resolve(home->symbols, spec.modifier_name);
    if (!m || !m->origin) return -1;
    int t = isl_kt_new(c);
    if (t < 0) return -1;
    isl_kt(c, t)->kind = KT_MODIFIER;
    isl_kt(c, t)->module = m->origin;
    isl_kt(c, t)->name = m->name;
    for (size_t i = 0; i < spec.arg_count; i++) {
        int arg = kt_argument_from_home(c, home, spec.args[i], inst);
        if (arg < 0 || isl_kt(c, t)->argc == K_SPEC_MAX_ARGS) return -1;
        isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
    }
    kt_compose(c, t, m);
    if (spec.dim_count && !kt_apply_dims(c, home, inst, t, m, &spec)) isl_kt(c, t)->symbol[0] = 0;
    return t;
}

/* isl_kt_from_home_inner strips a leading `const`/`volatile`/`_Atomic` to find
   the binder or modifier underneath (same as scan_known_type always does),
   but — unlike instances.k's type_name, on the direct/literal path — has
   nowhere to put the qualifier back: a generic module's own type parameter
   only becomes a name once the module is instantiated, so a copy of the
   instance's argument is all there is to return. This wrapper puts it back
   on the way out, on every return path at once, including the recursive
   ones (spec.args[i] above, and `rest` for a bare one-argument modifier):
   both call `isl_kt_from_home`, which is this wrapper, not the inner
   function, so qualifiers at any nesting depth are covered alike. */
priv int isl_kt_from_home(Ctx *c, const KAst *home, keel_slice_char text, int inst) {
    int quals = 0;
    KLexer lexer;
    TKPpKind pp;
    KToken first = isl_enter_text(text, &lexer, &pp);
    for (;;) {
        if (token_spelled(first, "const")) quals |= 1;
        else if (token_spelled(first, "volatile")) quals |= 2;
        else if (token_spelled(first, "_Atomic")) quals |= 4;
        else break;
        first = lexer_next(&lexer, &pp);
    }
    /* A qualifier belongs to this wrapper's restoration only when what
       follows is a BARE type-parameter name of `home` — spec §4.4 regra
       12, the same case the direct/literal path (instances.k) already
       covers for a module instantiated from outside. `const slot`,
       `home`'s own modifier named by itself (keel.routine, home ==
       the module that declares `slot`), is a const POINTER to the
       instance already in hand (an ordinary C `const struct *`), not a
       second, separately-mangled instance — restoring the qualifier
       there would invent a type the emitter never built (and the
       mangled name would come from a `kt_copy` of `inst`, whose slot the
       closure/availability checks of parser/islands.k resolve
       and roll back around a scratch instance, so a stale copy could
       also be read back already prefixed; the point is moot once this
       stays off the self-reference entirely). */
    if (quals) {
        KToken after = lexer_next(&lexer, &pp);
        if (after.len) quals = 0;
        else {
            keel_slice_char binders[8];
            size_t nb = isl_binders_of(home, binders);
            bool is_binder = false;
            for (size_t p = 0; p < nb; p++) if (k_symtab_same_name(binders[p], first)) { is_binder = true; break; }
            if (!is_binder) quals = 0;
        }
    }
    int t = isl_kt_from_home_inner(c, home, text, inst);
    if (t < 0 || !quals) return t;
    KType *k = isl_kt(c, t);
    char buf[K_SYMBOL_MAX];
    size_t n = 0;
    if (quals & 1) { memcpy(buf + n, "const_", 6); n += 6; }
    if (quals & 2) { memcpy(buf + n, "volatile_", 9); n += 9; }
    if (quals & 4) { memcpy(buf + n, "atomic_", 7); n += 7; }
    size_t slen = strlen(k->symbol);
    /* Idempotent on purpose: `kt_copy(c, inst)` (the bare-modifier-name
       branch above) can return a slot that a prior, since-discarded
       resolution already qualified — the closure checks of
       parser/islands.k resolve-and-roll-back `c->type_count`
       around a scratch instance, which un-counts a slot without clearing
       it, so the next fresh resolve of the same `const slot`-shaped text
       can inherit an already-prefixed symbol instead of the plain one.
       Without this guard the prefix piles up once per stale reuse. */
    if (slen < n || memcmp(k->symbol, buf, n) != 0) {
        if (slen && n + slen < sizeof buf) {
            memcpy(buf + n, k->symbol, slen);
            isl_kt_set_symbol(k, buf, n + slen);
        }
    }
    /* KT_PRIM alone is spelled from `spell`, not `symbol` (line ~842 of
       parser/islands.k): `const_i32` is a mangled identifier, not the C text
       `const i32`. Rebuild it into `qspell`, which — unlike a slice into
       source text — this KType owns for as long as it lives. */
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

/* the declared return type of `fn`, for an instance `inst` of the module that declares it */
priv int isl_ret_type(Ctx *c, const KAst *home, const KAstNode *fn, int inst) {
    size_t s = fn->first;
    while (s < fn->name_first && (isl_word(home, s, "pub") || isl_word(home, s, "priv") || isl_word(home, s, "inline") ||
                                  isl_word(home, s, "static") || isl_word(home, s, "extern") ||
                                  parser_decls_token_role(isl_tok(home, s)) == K_ROLE_CHILD))
        s++;
    size_t e = fn->name_first;
    int pointers = 0;
    while (e > s && isl_punct(home, e - 1, "*")) { pointers++; e--; }
    if (e <= s) return -1;
    int t = isl_kt_from_home(c, home, isl_range_text(home, (Range){ s, e }), inst);
    if (t >= 0) {
        isl_kt(c, t)->pointers = pointers;
        isl_kt(c, t)->lvalue = false;
        isl_kt(c, t)->is_const = isl_word(home, s, "const");
    }
    return t;
}

/* the instance of module `m` inside a type, found where a parameter that is not
   the module's own modifier still mentions it (`slice slot s`) */
priv int kt_find(Ctx *c, int t, const KModule *m, int depth) {
    if (t < 0 || depth > 8) return -1;
    KType *k = isl_kt(c, t);
    if (k->kind == KT_MODIFIER && k->module == m) return t;
    if (k->kind == KT_MODIFIER)
        for (int i = 0; i < k->argc; i++) {
            int found = kt_find(c, k->arg[i], m, depth + 1);
            if (found >= 0) return found;
        }
    if (k->kind == KT_ARRAY) return kt_find(c, k->elem, m, depth + 1);
    return -1;
}

/* The type argument of instance `inst` that a `get` returns, or a `set` stores, by
   value when that argument is an instance of a modifier; -1 when there is none
   (spec §5.3, `element-copy-in-get-set`). The value is the declared return type of
   `get` and the last parameter of `set`, and it counts only when it IS one of the
   instance's type arguments: `buffer T` and `slice T` return `T`, while `map K V`
   returns `outcome V` and takes `K` as a plain key, neither of which is copied as
   an element. */
priv int isl_copied_modifier_arg(Ctx *c, const KAst *home, const Sig *sig, bool is_get, int inst) {
    int v = -1;
    if (is_get) {
        v = isl_ret_type(c, home, sig->fn, inst);
        if (v >= 0 && isl_kt(c, v)->pointers) return -1;
    } else if (sig->n) {
        v = isl_kt_from_home(c, home, isl_range_text(home, isl_param_type(home, &sig->p[sig->n - 1])), inst);
        if (v >= 0 && (sig->p[sig->n - 1].pointer || isl_kt(c, v)->pointers)) return -1;
    }
    if (v < 0 || isl_kt(c, v)->kind != KT_MODIFIER) return -1;
    const KType *ik = isl_kt(c, inst);
    for (int i = 0; i < ik->argc; i++) {
        int arg = ik->arg[i];
        if (arg >= 0 && isl_kt(c, arg)->kind == KT_MODIFIER && strcmp(isl_kt_symbol(c, arg), isl_kt_symbol(c, v)) == 0)
            return arg;
    }
    return -1;
}

/* A field of a struct the file or an import declares: the keel ones are
   registered with their types, the C ones are opaque (spec §4.2). `inst` is the instance
   whose modifier declares them, or -1: its binders are the instance's arguments. */
priv int scan_fields(Ctx *c, const KAst *ast, size_t first, size_t last, keel_slice_char field, int inst) {
    for (size_t j = first; j < last; ) {
        size_t e = j, depth = 0;
        while (e < last && !(depth == 0 && isl_punct(ast, e, ";"))) {
            if (isl_punct(ast, e, "(") || isl_punct(ast, e, "[") || isl_punct(ast, e, "{")) depth++;
            else if (isl_punct(ast, e, ")") || isl_punct(ast, e, "]") || isl_punct(ast, e, "}")) depth--;
            e++;
        }
        size_t k = j;
        if (isl_word(ast, k, "alignas") && isl_punct(ast, k + 1, "(")) {
            size_t cp = isl_close_paren(ast, k + 1, e);
            if (cp != SIZE_MAX) k = cp + 1;
        }
        bool is_const = false;
        for (; k < e && (isl_word(ast, k, "const") || isl_word(ast, k, "volatile")); k++) if (isl_word(ast, k, "const")) is_const = true;
        KLexer lexer;
        TKPpKind pp;
        if (k < e && isl_word(ast, k, "array")) {
            KToken next = {0}, head = isl_enter(ast, k + 1, &lexer, &pp);
            keel_slice_char element;
            if (parser_declarator_argument(&lexer, head, ast->symbols, &element, &next, &pp))
                for (KToken d = next; d.len; ) {
                    KDeclarator decl;
                    KToken after;
                    if (!(token_is_punct(d, "*") || token_is_ident(d))) break;
                    if (!parser_declarator_scan(&lexer, d, &decl, &after, &pp) || !decl.name.len || !decl.has_array_suffix) break;
                    if (k_symtab_same_name(decl.name, field)) {
                        const char *dims = decl.name.ptr + decl.name.len, *end = after.len ? after.ptr : dims;
                        int t = isl_kt_new(c);
                        if (t < 0) return -1;
                        isl_kt(c, t)->kind = KT_ARRAY;
                        isl_kt(c, t)->rank = isl_rank_of(dims, end);
                        isl_kt(c, t)->dims = (keel_slice_char){ (size_t)(end - dims), (char *)dims };
                        int elem = inst >= 0 ? isl_kt_from_home(c, ast, element, inst) : isl_kt_from_text(c, ast->symbols, element);
                        isl_kt(c, t)->elem = elem;
                        isl_kt(c, t)->lvalue = true;
                        isl_kt(c, t)->is_const = is_const;
                        return t;
                    }
                    if (!token_is_punct(after, ",")) break;
                    d = lexer_next(&lexer, &pp);
                }
        } else if (k < e && isl_ident(ast, k)) {
            KSpecifier spec;
            KToken next = {0}, head = isl_enter(ast, k, &lexer, &pp);
            if (parser_declarator_known_type(&lexer, head, ast->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE)
                for (KToken d = next; d.len; ) {
                    KDeclarator decl;
                    KToken after;
                    if (!(token_is_punct(d, "*") || token_is_ident(d))) break;
                    if (!parser_declarator_scan(&lexer, d, &decl, &after, &pp) || !decl.name.len) break;
                    if (k_symtab_same_name(decl.name, field)) {
                        int t = inst >= 0 ? isl_kt_from_home(c, ast, spec.text, inst) : isl_kt_from_text(c, ast->symbols, spec.text);
                        if (t >= 0) {
                            isl_kt(c, t)->pointers = decl.pointer_depth;
                            isl_kt(c, t)->lvalue = true;
                            isl_kt(c, t)->is_const = is_const;
                            /* a C array member (`Sp dim[4];`) decays to a pointer at a call: it is no lvalue
                               whose address is taken (achados 2026-12-11, E) */
                            if (decl.has_array_suffix) {
                                const char *dims = decl.name.ptr + decl.name.len;
                                isl_kt(c, t)->pointers++;
                                isl_kt(c, t)->lvalue = false;
                                if (!decl.parenthesized) isl_kt(c, t)->c_rank = isl_rank_of(dims, after.len ? after.ptr : dims);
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

priv int field_type(Ctx *c, int t, keel_slice_char field) {
    if (t < 0) return -1;
    KType *k = isl_kt(c, t);
    if ((k->kind != KT_NAMED && k->kind != KT_MODIFIER) || !k->name.len) return -1;
    const KAst *ast = isl_ast_of(c, k->module);
    if (!ast || !ast->symbols) return -1;
    /* the fields of a modifier are its own module's to read (spec §4.4, instance-field-access) */
    bool modifier_ = k->kind == KT_MODIFIER;
    if (modifier_ && ast != c->ast) return -1;
    keel_slice_char owner = k->name;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = isl_node_at(ast, i);
        if (n->kind != (modifier_ ? K_AST_MODIFIER : K_AST_TYPE) || !k_symtab_same_name(isl_tok(ast, n->name_first), owner)) continue;
        size_t open = n->first;
        while (open < n->end && !isl_punct(ast, open, "{")) open++;
        if (open == n->end) return -1;
        size_t depth = 0, close = open;
        for (; close < n->end; close++) {
            if (isl_punct(ast, close, "{")) depth++;
            else if (isl_punct(ast, close, "}") && --depth == 0) break;
        }
        return scan_fields(c, ast, open + 1, close, field, modifier_ ? t : -1);
    }
    return -1;
}

/* one step into a C array: its element, or a row of it */
priv int c_element(Ctx *c, int t) {
    KType *k = isl_kt(c, t);
    if (--k->c_rank == 0) { k->pointers--; k->lvalue = true; }
    return t;
}

/* `x[i]` with `count` indices: the element of an array, or what `ptr` points to */
priv int index_type(Ctx *c, int t, size_t count) {
    if (t < 0) return -1;
    if (isl_kt(c, t)->c_rank > 0) return count == 1 ? c_element(c, t) : -1;
    KType *k = isl_kt(c, t);
    if (k->kind == KT_ARRAY) {
        if (count > (size_t)k->rank) return -1;
        if (count == (size_t)k->rank) {
            bool is_const = k->is_const;
            int e = kt_copy(c, k->elem);
            if (e >= 0) { isl_kt(c, e)->lvalue = true; isl_kt(c, e)->is_const = is_const; }
            return e;
        }
        int rest = kt_copy(c, t);
        if (rest >= 0) isl_kt(c, rest)->rank -= (int)count;
        return rest;
    }
    if (k->kind == KT_MODIFIER && k->module) {
        const KAst *home = isl_ast_of(c, k->module);
        Sig sig = isl_find_verb(home, diag_text("ptr"), count + 1);
        if (!sig.found) return -1;
        int p = isl_ret_type(c, home, sig.fn, t);
        if (p < 0 || isl_kt(c, p)->pointers < 1) return -1;
        isl_kt(c, p)->pointers--;
        isl_kt(c, p)->lvalue = true;
        return p;
    }
    return -1;
}

/* `x[a..b]`: what the `as_slice` of the container's module returns (spec §4.5, rules 5 and 7) */
priv int view_type(Ctx *c, int t) {
    if (t < 0 || isl_kt(c, t)->c_rank > 0) return -1;
    KTypeKind kind = isl_kt(c, t)->kind;
    const KModule *m = isl_kt(c, t)->module;
    if (kind == KT_ARRAY) {
        int elem = isl_kt(c, t)->elem;
        m = isl_module_by_name(c->ast->symbols, "keel.array");
        if (isl_kt(c, t)->rank != 1 || elem < 0 || !m) return -1;
        t = isl_kt_new(c);
        if (t < 0) return -1;
        isl_kt(c, t)->kind = KT_MODIFIER;
        isl_kt(c, t)->module = m;
        isl_kt(c, t)->argc = 1;
        isl_kt(c, t)->arg[0] = elem;
    } else if (kind != KT_MODIFIER || !m) return -1;
    const KAst *home = isl_ast_of(c, m);
    Sig sig = isl_find_verb(home, diag_text("as_slice"), 3);
    return sig.found ? isl_ret_type(c, home, sig.fn, t) : -1;
}

priv bool first_arg(const KAst *a, size_t open, Range *out) {
    size_t depth = 0, j = open + 1;
    for (; j < a->tokens.len; j++) {
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{")) depth++;
        else if (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}")) { if (depth == 0) break; depth--; }
        else if (depth == 0 && isl_punct(a, j, ",")) break;
    }
    if (j == open + 1) return false;
    *out = (Range){ open + 1, j };
    return true;
}

priv bool callee_at(Ctx *c, size_t i, Callee *out) {
    const KAst *a = c->ast;
    KToken name = isl_tok(a, i);
    if (!isl_ident(a, i)) return false;
    /* `alias.verb(`, or `M.N...verb(` — the module's own dotted name written
       out in full, without `as` (spec §4.1 regra 5): a local of the same
       name does not hide the qualifier, which is read where it stands as
       one (spec §2.3) */
    if (isl_punct(a, i + 1, ".") && isl_ident(a, i + 2)) {
        size_t qlen = 0;
        bool indirect = false;
        const KModule *m = isl_module_alias_at_ex(a->symbols, a, i, &qlen, &indirect);
        if (m && isl_punct(a, i + qlen, ".") && isl_ident(a, i + qlen + 1) && isl_punct(a, i + qlen + 2, "(")) {
            if (indirect) {
                KToken last = isl_tok(a, i + qlen - 1);
                keel_slice_char full = { (size_t)((last.ptr + last.len) - name.ptr), name.ptr };
                isl_diag3(c, K_DIAG_INDIRECT_IMPORT, name, full, (keel_slice_char){0}, (keel_slice_char){0});
            }
            *out = (Callee){ i + qlen + 1, i + qlen + 2, m };
            return true;
        }
        if (isl_punct(a, i + 3, "(")) return false;   /* `X.Y(`, X not a module: handled elsewhere */
    }
    if (isl_find_local(c, name)) return false;
    if (!isl_punct(a, i + 1, "(")) return false;
    Range first;
    if (first_arg(a, i + 1, &first)) {
        int t = isl_type_of(c, first);
        if (t >= 0 && isl_kt(c, t)->kind == KT_MODIFIER && isl_kt(c, t)->module) {
            const KAst *home = isl_ast_of(c, isl_kt(c, t)->module);
            if (isl_find_verb(home, name, SIZE_MAX).found) {
                *out = (Callee){ i, i + 1, isl_kt(c, t)->module };
                return true;
            }
        }
    }
    for (size_t k = 0; k < a->nodes.len; k++)
        if (isl_node_at(a, k)->kind == K_AST_FUNCTION && k_symtab_same_name(isl_tok(a, isl_node_at(a, k)->name_first), name)) {
            /* read as an instance, a verb of the generic is the instance's (parser_islands_collect_instance) */
            *out = (Callee){ i, i + 1, c->inst_mode ? c->inst_types[0].module : NULL };
            return true;
        }
    return false;
}

/* the type of a call's result, without printing or refusing anything */
priv int call_result(Ctx *c, size_t callee, size_t verb, size_t open, const KModule *module_) {
    bool quiet = c->quiet;
    CallProbe *probe = c->probe;
    c->quiet = true;
    c->probe = NULL;                    /* a type asked in passing is not the probed call */
    int t = call_core(c, callee, verb, open, module_);
    c->quiet = quiet;
    c->probe = probe;
    return t;
}

/* An expression that is exactly one recognized call, read without effects: its
   roles at the call, for an outer call that takes it as an argument (spec §4.12,
   rule 18). False when `r` is anything else, or the call is not resolved. */
priv bool isl_call_probe(Ctx *c, Range r, CallProbe *out) {
    const KAst *a = c->ast;
    while (r.end > r.first + 1 && isl_punct(a, r.first, "(") && isl_close_paren(a, r.first, r.end) == r.end - 1) {
        r.first++;
        r.end--;
    }
    Callee ce;
    if (r.first >= r.end || !isl_ident(a, r.first) || !callee_at(c, r.first, &ce)) return false;
    size_t close = isl_close_paren(a, ce.open, r.end);
    if (close == SIZE_MAX || close + 1 != r.end) return false;
    CallProbe *saved = c->probe;
    bool quiet = c->quiet;
    *out = (CallProbe){0};
    c->probe = out;
    c->quiet = true;
    call_core(c, r.first, ce.verb, ce.open, ce.module);
    c->probe = saved;
    c->quiet = quiet;
    return out->seen;
}

/* The type of an expression in container position (spec §2.2, `container`):
   a name, `*x`, `&x`, `(x)`, `x[i]`, `x[a..b]`, `x.f`, `x->f`, and a verb over a container.
   -1 when it is none of these, or names something this pass has not seen declared. */
priv int isl_type_of(Ctx *c, Range r) {
    const KAst *a = c->ast;
    while (r.end > r.first + 1 && isl_punct(a, r.first, "(") && isl_close_paren(a, r.first, r.end) == r.end - 1) {
        r.first++;
        r.end--;
    }
    if (r.first >= r.end) return -1;
    if (isl_punct(a, r.first, "*") || isl_punct(a, r.first, "&")) {
        bool star = isl_punct(a, r.first, "*");
        int t = isl_type_of(c, (Range){ r.first + 1, r.end });
        if (t < 0) return -1;
        if (star) {
            if (isl_kt(c, t)->pointers < 1) return -1;
            if (isl_kt(c, t)->c_rank > 0) return c_element(c, t);
            isl_kt(c, t)->pointers--;
            isl_kt(c, t)->lvalue = true;
        } else {
            isl_kt(c, t)->pointers++;
            isl_kt(c, t)->lvalue = false;
        }
        return t;
    }
    if (!isl_ident(a, r.first)) return -1;
    size_t j = r.first;
    int t = -1;
    Callee ce;
    if (callee_at(c, j, &ce)) {
        size_t close = isl_close_paren(a, ce.open, r.end);
        if (close == SIZE_MAX) return -1;
        t = call_result(c, j, ce.verb, ce.open, ce.module);
        j = close + 1;
    } else {
        const Local *l = isl_find_local(c, isl_tok(a, j));
        if (!l) return -1;
        t = kt_of_local(c, l);
        j++;
    }
    while (t >= 0 && j < r.end) {
        if (isl_punct(a, j, "[")) {
            size_t close = isl_close_bracket(a, j, r.end);
            if (close == SIZE_MAX) return -1;
            size_t count = 1;
            bool view = false;
            for (size_t k = j + 1, d = 0; k < close; k++) {
                if (isl_punct(a, k, "(") || isl_punct(a, k, "[") || isl_punct(a, k, "{")) d++;
                else if (isl_punct(a, k, ")") || isl_punct(a, k, "]") || isl_punct(a, k, "}")) d--;
                else if (d == 0 && isl_punct(a, k, ",")) count++;
                else if (d == 0 && isl_punct(a, k, "..")) view = true;
            }
            t = view ? view_type(c, t) : index_type(c, t, count);
            j = close + 1;
        } else if ((isl_punct(a, j, ".") || isl_punct(a, j, "->")) && isl_ident(a, j + 1)) {
            bool base_const = isl_kt(c, t)->is_const;
            t = field_type(c, t, isl_tok(a, j + 1));
            if (t >= 0 && base_const && !isl_kt(c, t)->pointers) isl_kt(c, t)->is_const = true;
            j += 2;
        } else {
            return -1;
        }
    }
    return j == r.end ? t : -1;
}

priv void isl_resolution_begin(Ctx *c) {
    if (c->nest++ != 0) return;
    c->type_count = 0;
    if (c->inst_mode) {   /* the instance and its arguments stay at the bottom of the pool */
        memcpy(c->types, c->inst_types, (size_t)c->inst_n * sizeof *c->types);
        c->type_count = c->inst_n;
    }
}

priv void isl_resolution_end(Ctx *c) { c->nest--; }

/* The instance a call's verb belongs to is named by the module and the
   arguments: `keel_routine_ag2_Ag` for `seq`, where the receiver is a table of
   slots and the modifier is not the first parameter. A verb whose object is the
   modifier itself takes the type's own symbol instead: `keel_routine_slot_ag2_Ag_code`. */
priv bool module_instance_prefix(Ctx *c, const KAst *home, int inst, Text *t) {
    isl_put_module_prefix(t, home);
    for (int i = 0; inst >= 0 && i < isl_kt(c, inst)->argc; i++) {
        const char *s = isl_kt_symbol(c, isl_kt(c, inst)->arg[i]);
        if (!*s) return false;
        isl_put_str(t, "_");
        isl_put_str(t, s);
    }
    return t->ok;
}

priv bool mentions_own(const KAst *home, const Param *p) {
    for (size_t k = p->first; k < p->end; k++)
        if (isl_ident(home, k) && isl_is_modifier(home, isl_tok(home, k))) return true;
    return false;
}

/* whether an erased `type` argument (spec §4.4, rule 13) is from another module: a
   qualified name (`pt.point`), or an unqualified one that is neither a primitive nor
   declared in this very file — it can only have arrived through an import. `type-arg-foreign`
   (rule 20): the instance's own module (`home`) is irrelevant here, only the caller's (`a`) is. */
priv bool erased_type_arg_foreign(const Ctx *c, Range r) {
    const KAst *a = c->ast;
    for (size_t j = r.first; j < r.end; j++) if (isl_punct(a, j, ".")) return true;
    if (r.end != r.first + 1 || !isl_ident(a, r.first)) return false;
    KToken t = isl_tok(a, r.first);
    if (names_primitive((keel_slice_char){ t.len, (char *)t.ptr })) return false;
    if (isl_binder(a, (keel_slice_char){ t.len, (char *)t.ptr })) return false;   /* this file's own `module` line */
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *n = isl_node_at(a, k);
        if (n->name_first < n->name_end && k_symtab_same_name(isl_tok(a, n->name_first), t)) return false;
    }
    return true;
}

priv int prim_type(Ctx *c, const char *name) {
    int t = isl_kt_new(c);
    if (t < 0) return -1;
    isl_kt(c, t)->kind = KT_PRIM;
    isl_kt_set_symbol(isl_kt(c, t), name, strlen(name));
    return t;
}

/* One call: `callee` is the first token of the written callee, `verb` its
   last, `open` the '(' — `module` is the qualifier's module, NULL for a call
   to the file's own function. The island is always printed, resolved or not:
   what the module does not declare goes on as the qualified call, for the C
   compiler to validate (spec §4.4, item 3). It is not printed only where this
   pass cannot name the instance: the object is a shape it does not type yet.
   Returns the type of the result, or -1. */
/* Spec §4.2, rules 12 and 22: the argument of an `array` parameter with a
   binder is an `array` symbol or field (binder-argument-not-array), and an
   `array` argument has the parameter's rank, the same dimensions from index 1
   on, and a dimension 0 no smaller than the declared one
   (array-argument-wrong-dimension). */
priv void check_array_argument(Ctx *c, const KAst *home, const Param *p, Range arg, const KType *ak) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t open = SIZE_MAX;
    for (size_t j = p->first; j < p->end; j++) if (isl_punct(home, j, "[")) { open = j; break; }
    if (open == SIZE_MAX) return;
    bool binder = isl_word(home, open + 1, "size_t") && isl_ident(home, open + 2);
    if (!ak || ak->kind != KT_ARRAY) {
        if (binder && arg.end > arg.first)
            isl_diag3(c, K_DIAG_BINDER_ARGUMENT_NOT_ARRAY, isl_tok(a, arg.first), isl_range_text(a, arg), none, none);
        return;
    }
    keel_slice_char dims = isl_range_text(home, (Range){ open, p->end });
    int rank = isl_rank_of(dims.ptr, dims.ptr + dims.len);
    long want[8], got[8];
    size_t nw = isl_dims_of(c, dims, want), ng = isl_dims_of(c, ak->dims, got);
    bool wrong = rank != ak->rank;
    for (size_t d = 1; !wrong && d < nw && d < ng && d < 8; d++)
        if (want[d] >= 0 && got[d] >= 0 && want[d] != got[d]) wrong = true;
    if (!wrong && !binder && nw && ng && want[0] >= 0 && got[0] >= 0 && got[0] < want[0]) wrong = true;
    if (wrong) isl_diag3(c, K_DIAG_ARRAY_ARGUMENT_WRONG_DIMENSION, isl_tok(a, arg.first), isl_range_text(a, arg), ak->dims, dims);
}

/* A function name without call arguments cannot select an arity. It
   depends on a draft when no visible definition of that name exists. */
priv bool draft_only_name(const KAst *home, KToken name, bool public_only) {
    bool draft = false;
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *fn = isl_node_at(home, i);
        if (fn->kind != K_AST_FUNCTION || (public_only && !fn->is_public) ||
            !k_symtab_same_name(isl_tok(home, fn->name_first), name)) continue;
        if (!fn->is_draft) return false;
        draft = true;
    }
    return draft;
}

priv void draft_use(Ctx *c, KToken at, keel_slice_char name) {
    isl_diag3(c, K_DIAG_USE_OF_DRAFT_FUNCTION, at, name, (keel_slice_char){0}, (keel_slice_char){0});
}

priv int call_core(Ctx *c, size_t callee, size_t verb, size_t open, const KModule *module_) {
    KAst *a = c->ast;
    size_t close = isl_close_paren(a, open, a->tokens.len);
    if (close == SIZE_MAX) return -1;

    Range args[K_PARAMS_MAX];
    size_t argc = 0, start = open + 1, depth = 0;
    for (size_t j = open + 1; j <= close; j++) {
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{")) depth++;
        else if (j < close && (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}"))) depth--;
        else if (j == close || (depth == 0 && isl_punct(a, j, ","))) {
            if (j > start || argc > 0) {
                if (argc == K_PARAMS_MAX) return -1;
                args[argc++] = (Range){ start, j };
            }
            start = j + 1;
        }
    }

    const KAst *home = module_ ? isl_ast_of(c, module_) : a;
    if (!home) return -1;
    KToken name = isl_tok(a, verb);
    keel_slice_char written = isl_range_text(a, (Range){ callee, verb + 1 });
    int t0 = argc ? isl_type_of(c, args[0]) : -1;
    const KType *k0 = t0 >= 0 ? isl_kt(c, t0) : NULL;
    keel_slice_char none = {0};

    /* the core's `length`, `capacity` and `dim` lower to no function (backend §5.2):
       the island says `core`, and the dimension of the array comes from the table */
    if (module_ && isl_module_named(home, "keel")) {
        bool length = token_spelled(name, "length"), capacity = token_spelled(name, "capacity"),
             dim = token_spelled(name, "dim");
        if (!(length || capacity || dim) || !argc) return -1;
        if (!k0 || k0->kind != KT_ARRAY) {
            if ((k0 && k0->kind != KT_NONE) || isl_container_shape(a, args[0]) == SHAPE_C)
                isl_diag3(c, K_DIAG_NOT_A_CONTAINER_EXPRESSION, isl_tok(a, args[0].first), written, isl_range_text(a, args[0]), none);
            return -1;
        }
        long known;
        if (dim && argc == 2 && !isl_decimal_of(c, args[1], &known))
            isl_diag3(c, K_DIAG_NONCONSTANT_DIM_INDEX, isl_tok(a, args[1].first), isl_range_text(a, args[1]), none, none);
        Text t = { .ok = true };
        isl_put(&t, written.ptr, written.len);
        isl_put_str(&t, "/");
        isl_put_uint(&t, argc);
        isl_put_str(&t, " \xe2\x86\x92 core dim:1");
        isl_emit(c, K_ISLAND_CALL, callee, &t);
        return prim_type(c, "size_t");
    }

    const KAst *original_home = home;
    Sig original = isl_find_verb(home, name, argc);
    /* Leave an explicitly qualified private verb unresolved, including
       when its C definition lives in a generic module's shared header. */
    if (module_ && callee != verb && original.found && !original.fn->is_public) return -1;
    if (c->check_draft_uses && !c->quiet &&
        (original.found ? original.fn->is_draft : draft_only_name(home, name, module_ && callee != verb))) {
        draft_use(c, isl_tok(a, callee), written);
        return -1;
    }

    keel_slice_char redirected = {0};
    /* A function over a protocol (spec §4.14, backend §5.19): the instance is
       named by the concrete type of the argument, `<prefix>_<name><arity>_<type>`.
       The island resolves the call as the concrete type's own verb — the one
       whose result is the function's associated return type, or the first verb
       that takes the receiver — to find the instance, the adaptation and the
       type of the result. Only the first parameter may be the protocol one. */
    bool proto_of = false;
    size_t redirect_arity = argc;
    const KAst *proto_home = NULL;
    Sig fsig = {0};
    if (argc) {
        Sig f = original;
        if (f.found && f.n && f.p[0].is_protocol) {
            KProtocolDecl pd;
            if (!isl_protocol_decl(c, home, f.p[0].base, &pd, 0)) return -1;
            const KModule *own_module = NULL;
            if (k0 && k0->kind == KT_ARRAY) {
                if (k0->rank > 1) {
                    isl_diag3(c, K_DIAG_FLAT_VIEW_OF_N_DIM_ARRAY, isl_tok(a, callee), written, isl_range_text(a, args[0]), k0->dims);
                    return -1;
                }
                own_module = isl_module_by_name(a->symbols, "keel.array");
            } else if (k0 && (k0->kind == KT_MODIFIER || k0->kind == KT_NAMED)) {
                own_module = k0->module;
            } else {
                return -1;
            }
            const KAst *own = own_module && own_module->ast ? own_module->ast
                            : k0->kind == KT_ARRAY ? NULL : a;   /* a type of this very file */
            Text missing = { .ok = true };
            if (!own || !isl_satisfies(c, own, k0->kind == KT_ARRAY ? (keel_slice_char){0} : k0->name, &pd, &missing, isl_tok(a, callee))) {
                isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, isl_tok(a, callee), isl_range_text(a, args[0]), f.p[0].base,
                      own ? isl_keep(c, &missing) : diag_text("its verbs"));
                return -1;
            }
            const KProtocolVerb *v = isl_verb_for_return(home, f.fn, &pd);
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
    /* a verb of the protocol called on the protocol parameter of a function over a protocol
       (spec §4.14, rule 5; backend §5.19, rule 3): the verb is the concrete type's, found in the
       type's module as a qualified call would find it, so the instance and the adaptation are
       the type's. `length(items)` over `IndexPtr items`, a type of `app.ibox`, is
       `app_ibox_box_i32_length(&items)`. */
    const Local *recv_param = !proto_of && !module_ && argc ? isl_arg_local(c, args[0]) : NULL;
    if (recv_param && recv_param->proto_param && k0 && (k0->kind == KT_MODIFIER || k0->kind == KT_NAMED) && k0->module) {
        module_ = k0->module;
        home = isl_ast_of(c, module_);
        if (!home) return -1;
    }

    Sig sig = !redirected.len && home == original_home
        ? original : isl_find_verb(home, redirected.len ? redirected : name, redirected.len ? redirect_arity : argc);
    if (c->check_draft_uses && !c->quiet && sig.found && sig.fn->is_draft) {
        draft_use(c, isl_tok(a, callee), written);
        return -1;
    }
    keel_slice_char declared = redirected.len ? redirected : name;
    bool gen = module_ && isl_generic(home);
    /* a function of a generic module that names no binder and no modifier belongs to the module,
       not to an instance (spec §4.3, rule 20): it is called like the verb of a plain module */
    if (gen && sig.found && sig.fn && !isl_names_instance(home, sig.fn)) gen = false;
    keel_slice_char modifier_ = gen ? isl_modifier_of(home) : none;

    /* which parameter takes the container, which one mentions the module's modifier
       inside another type, which takes an `array`, and whether a `type` parameter
       selects the instance (spec §4.4, item 4) */
    size_t recv = SIZE_MAX, nested = SIZE_MAX, arr = SIZE_MAX;
    bool selection = false;
    for (size_t k = 0; sig.found && k < sig.n; k++) {
        if (sig.p[k].is_type) selection = selection || isl_binder(home, sig.p[k].base);
        else if (sig.p[k].is_array) {
            if (arr == SIZE_MAX && isl_binder(home, sig.p[k].base)) arr = k;
        }
        else if (gen && recv == SIZE_MAX && isl_is_modifier(home, sig.p[k].base)) recv = k;
        else if (gen && nested == SIZE_MAX && mentions_own(home, &sig.p[k])) nested = k;
    }
    if (!sig.found && gen && argc) recv = 0;        /* the module declares no such verb: the object is first */

    /* slice.from over a `ref` would take a pointer keel does not vouch for (spec §5.3) */
    if (module_ && isl_module_named(home, "keel.slice") && token_spelled(name, "from") && argc >= 2) {
        const Local *p = isl_arg_local(c, args[1]);
        if (p && p->is_ref)
            isl_diag3(c, K_DIAG_SLICE_FROM_REF, isl_tok(a, args[1].first), isl_range_text(a, args[1]), none, none);
    }

    Text t = { .ok = true };
    isl_put(&t, written.ptr, written.len);
    isl_put_str(&t, "/");
    isl_put_uint(&t, argc);
    isl_put_str(&t, " \xe2\x86\x92 ");

    /* buffer.of(x) needs an `array` of one dimension, to read the extent from (spec §5.3) */
    if (module_ && !redirected.len && isl_module_named(home, "keel.buffer") && token_spelled(name, "of") &&
        argc == 1 && k0 && k0->kind != KT_ARRAY && k0->kind != KT_NONE) {
        isl_diag3(c, K_DIAG_BUFFER_OF_UNKNOWN_SIZE, isl_tok(a, callee), written, isl_range_text(a, args[0]), none);
        return -1;
    }

    /* arena.from_array(a, v) takes an `array u8` by its binder (spec §5.2); the
       element type is the C compiler's to check */
    if (module_ && isl_module_named(home, "keel.arena") && token_spelled(name, "from_array") && argc == 2) {
        int t1 = isl_type_of(c, args[1]);
        if (t1 < 0 || isl_kt(c, t1)->kind != KT_ARRAY) return -1;
        Text array_form = { .ok = true };
        isl_put(&array_form, written.ptr, written.len);
        isl_put_str(&array_form, "/2 \xe2\x86\x92 ");
        isl_put_module_prefix(&array_form, home);
        isl_put_str(&array_form, "_from_array");
        if (k0 && k0->pointers == 0 && k0->lvalue) isl_put_str(&array_form, " &1");
        isl_put_str(&array_form, " dim:2");
        isl_emit(c, K_ISLAND_CALL, callee, &array_form);
        isl_roles_at_call(c, home, &sig, args, argc, callee, name);
        return prim_type(c, "bool");
    }

    /* `buffer.of(v)` over an `array` lowers to the buffer's `of`, with dimension 0
       from the table (backend §5.2) */
    if (gen && !redirected.len && k0 && k0->kind == KT_ARRAY && token_spelled(name, "of") &&
        isl_module_named(home, "keel.buffer")) {
        const char *elem = isl_kt_symbol(c, k0->elem);
        if (!*elem) return -1;
        if (k0->rank > 1) {
            isl_diag3(c, K_DIAG_FLAT_VIEW_OF_N_DIM_ARRAY, isl_tok(a, callee), written, isl_range_text(a, args[0]), k0->dims);
            return -1;
        }
        if (argc == 1 && !strncmp(elem, "const_", 6))
            isl_diag3(c, K_DIAG_BUFFER_OVER_CONST, isl_tok(a, callee), written, (keel_slice_char){ strlen(elem), (char *)elem }, none);
        if (argc != 1) return -1;                   /* buffer.of(p, n) is the ordinary verb */
        isl_put_module_prefix(&t, home);
        isl_put_str(&t, "_");
        isl_put_str(&t, elem);
        isl_put_str(&t, "_of dim:1");
        isl_emit(c, K_ISLAND_CALL, callee, &t);
        /* the result is a buffer over the element */
        int view = isl_kt_new(c);
        if (view < 0) return -1;
        isl_kt(c, view)->kind = KT_MODIFIER;
        isl_kt(c, view)->module = module_;
        isl_kt(c, view)->argc = 1;
        isl_kt(c, view)->arg[0] = kt_copy(c, k0->elem);
        char symbol[K_SYMBOL_MAX];
        Text sy = { .ok = true };
        isl_put_module_prefix(&sy, home);
        isl_put_str(&sy, "_");
        isl_put_str(&sy, elem);
        if (sy.ok) { memcpy(symbol, sy.s, sy.n); isl_kt_set_symbol(isl_kt(c, view), symbol, sy.n); }
        return view;
    }

    int inst = -1;                                  /* the instance of the module the verb belongs to */
    bool direct = false;                            /* the object is the modifier itself */
    bool named = false;                             /* inst came from isl_kt_from_text: its own symbol (instances_spec_symbol,
                                                         dims included, spec §4.9) names it, not module_instance_prefix's
                                                         module+type-args reconstruction — kt_find's (the `nested` case)
                                                         does not: its `symbol` is not the whole instance's */
    if (gen) {
        if (recv != SIZE_MAX || nested != SIZE_MAX || arr != SIZE_MAX) {
            size_t k = recv != SIZE_MAX ? recv : nested != SIZE_MAX ? nested : arr;
            if (k >= argc) return -1;
            Range r = args[k];
            if (isl_punct(a, r.first, "&") && recv != SIZE_MAX) {
                isl_diag3(c, K_DIAG_ADDRESS_IN_OBJECT_POSITION, isl_tok(a, r.first), written, isl_range_text(a, r), none);
                return -1;
            }
            int tk = k == 0 ? t0 : isl_type_of(c, r);
            const KType *ok = tk >= 0 ? isl_kt(c, tk) : NULL;
            bool wanted = ok && (arr != SIZE_MAX && recv == SIZE_MAX && nested == SIZE_MAX ? ok->kind == KT_ARRAY
                                                                                            : ok->kind == KT_MODIFIER);
            if (!wanted) {
                /* only what is certainly not a container is refused: a name seen
                   declared as something else, or a shape that is C. A name this pass
                   could not have seen declared is not refused. */
                if ((ok && ok->kind != KT_NONE) || isl_container_shape(a, r) == SHAPE_C)
                    isl_diag3(c, K_DIAG_NOT_A_CONTAINER_EXPRESSION, isl_tok(a, r.first), written, isl_range_text(a, r), none);
                return -1;
            }
            if (recv != SIZE_MAX) {
                if (ok->module != module_) {
                    if (ok->module && !sig.producer)
                        isl_diag3(c, K_DIAG_WRONG_QUALIFIER, isl_tok(a, callee), written, isl_alias_of(a->symbols, ok->module),
                              isl_range_text(a, r));
                    return -1;
                }
                inst = tk;
                direct = true;
                /* the receiver's declared type may write the module's own binders
                   explicitly, in a permuted order (spec §4.3): the self instance is
                   not `ok` itself then, but the one these binders solve to */
                size_t dims_open;
                if (kt_param_dims_paren(home, &sig.p[recv], &dims_open)) {
                    size_t dims_close = isl_close_paren(home, dims_open, home->tokens.len);
                    const KSymbol *rm = dims_close == SIZE_MAX ? NULL
                        : names_resolve(home->symbols, isl_tok(home, dims_open - 1));
                    int solved = rm ? kt_invert_dims(c, home, module_, rm, ok, dims_open, dims_close) : -1;
                    if (solved >= 0) inst = solved;
                }
                /* get and set copy an element: an instance of a modifier is not copied by value */
                bool is_get = token_spelled(name, "get");
                if ((is_get || token_spelled(name, "set")) && sig.found && sig.fn) {
                    int copied = isl_copied_modifier_arg(c, home, &sig, is_get, inst);
                    if (copied >= 0) {
                        /* the sink formats later: the symbol lives in a type slot that is reused */
                        Text sym = { .ok = true };
                        isl_put_str(&sym, isl_kt_symbol(c, copied));
                        isl_diag3(c, K_DIAG_ELEMENT_COPY_IN_GET_SET, isl_tok(a, callee), written, isl_keep(c, &sym), none);
                    }
                }
            } else if (nested != SIZE_MAX) {
                inst = kt_find(c, tk, module_, 0);
                if (inst < 0) return -1;
            } else {
                /* the verbs of `keel.array` are the family of one element type */
                inst = isl_kt_new(c);
                if (inst < 0) return -1;
                isl_kt(c, inst)->kind = KT_MODIFIER;
                isl_kt(c, inst)->module = module_;
                isl_kt(c, inst)->argc = 1;
                isl_kt(c, inst)->arg[0] = kt_copy(c, ok->elem);
            }
        } else if (selection) {
            /* the written types are the instance's arguments, in parameter order */
            Text spelled = { .ok = true };
            keel_slice_char alias = isl_alias_of(a->symbols, module_);    /* qualified: `types` may be absent */
            isl_put(&spelled, alias.ptr, alias.len);
            isl_put_str(&spelled, ".");
            isl_put(&spelled, modifier_.ptr, modifier_.len);
            for (size_t k = 0; k < sig.n && k < argc; k++) {
                if (!sig.p[k].is_type || !isl_binder(home, sig.p[k].base)) continue;
                isl_put_str(&spelled, " ");
                isl_put_tokens(&spelled, a, args[k].first, args[k].end);
            }
            if (!spelled.ok) return -1;
            keel_slice_char text = { spelled.n, spelled.s };   /* in a generic's instance, written with its binders */
            inst = isl_kt_written(c, text);
            named = true;
        } else if (sig.found && c->has_target && target_is_instance(a, &c->target)) {
            /* in a generic's instance the target is written with its binders (`pair.pair K V`) */
            inst = isl_kt_written(c, c->target.text);
            if (inst < 0 || isl_kt(c, inst)->module != module_) return -1;
            named = true;
        } else {
            /* a verb that takes its instance from the target (spec §4.4, item 4):
               an assignment to a known symbol, or a return, gives one */
            KSpecifier spec;
            bool target = false;
            if (callee >= 2 && isl_punct(a, callee - 1, "=") && isl_ident(a, callee - 2)) {
                const Local *l = isl_find_local(c, isl_tok(a, callee - 2));
                if (l && target_is_instance(a, &l->spec)) { spec = l->spec; target = true; }
            } else if (callee >= 1 && isl_word(a, callee - 1, "return") && c->fn) {
                size_t s0 = c->fn->first;
                while (s0 < c->fn->name_first && (isl_word(a, s0, "pub") || isl_word(a, s0, "priv") || isl_word(a, s0, "inline") ||
                                                   isl_word(a, s0, "static") || parser_decls_token_role(isl_tok(a, s0)) != K_ROLE_NONE))
                    s0++;
                KLexer lexer;
                TKPpKind pp;
                KToken next = {0};
                KToken first = isl_enter(a, s0, &lexer, &pp);
                target = s0 < c->fn->name_first && parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) &&
                         target_is_instance(a, &spec);
            }
            if (!target) {
                if (sig.found) {
                    Text spelled = { .ok = true };
                    isl_put(&spelled, isl_tok(a, callee).ptr, (size_t)(isl_tok(a, verb).ptr + isl_tok(a, verb).len - isl_tok(a, callee).ptr));
                    isl_diag3(c, K_DIAG_FROM_WITHOUT_TARGET, isl_tok(a, callee), isl_keep(c, &spelled), (keel_slice_char){0},
                          (keel_slice_char){0});
                }
                return -1;
            }
            inst = isl_kt_written(c, spec.text);
            if (inst < 0 || isl_kt(c, inst)->module != module_) return -1;
            named = true;
        }
        if (inst < 0 || isl_kt(c, inst)->kind != KT_MODIFIER) return -1;
        {
            /* the instance the call takes, for the closure */
            Text own = { .ok = true };
            if (*isl_kt(c, inst)->symbol) isl_put_str(&own, isl_kt(c, inst)->symbol);
            else module_instance_prefix(c, home, inst, &own);
            if (own.ok && own.n < K_SYMBOL_MAX) {
                own.s[own.n] = 0;
                isl_record_seed(c, inst, own.s, K_CLOSURE_INSTANCE, module_);
                if (proto_of) {
                    Text fn = { .ok = true };
                    isl_put_module_prefix(&fn, proto_home);
                    isl_put_str(&fn, "_");
                    isl_put(&fn, name.ptr, name.len);
                    isl_put_str(&fn, "_");
                    isl_put(&fn, own.s, own.n);
                    if (fn.ok && fn.n < K_SYMBOL_MAX) {
                        fn.s[fn.n] = 0;
                        /* the function's module, as the ordinary-type branch below finds it: a
                           function of this very file is not its own import (ast_module is null).
                           The concrete type is this instance, in its own module: the closure
                           needs both to resolve the function's body over it (backend §5.19) */
                        const KSymbol *fs = names_resolve(a->symbols, name);
                        const KModule *proto_module = fs && fs->origin ? fs->origin : ast_module(c, proto_home);
                        if (module_ && proto_module)
                            isl_record_protocol_seed_plain(c, fn.s, proto_module, module_, own.s, own.n, name);
                    }
                }
            }
        }
        if (proto_of) {
            /* keel_slice_of<arity>_<concrete type> (backend §5.19): the concrete
               type's canonical name is the prefix its own verbs carry */
            Text own = { .ok = true };
            if (direct ? (isl_put_str(&own, isl_kt(c, inst)->symbol), !*isl_kt(c, inst)->symbol)
                       : !module_instance_prefix(c, home, inst, &own)) return -1;
            isl_put_module_prefix(&t, proto_home);
            isl_put_str(&t, "_");
            isl_put(&t, name.ptr, name.len);
            if (fsig.overloaded && argc > 1) isl_put_uint(&t, argc - 1);
            isl_put_str(&t, "_");
            isl_put(&t, own.s, own.n);
        } else if (direct) {
            if (!*isl_kt(c, inst)->symbol) return -1;
            isl_put_str(&t, isl_kt(c, inst)->symbol);
        } else if (named && *isl_kt(c, inst)->symbol) {
            /* already named (instances_spec_symbol, isl_kt_from_text): a dim binder's value is not
               one of KType.arg (module_instance_prefix only knows those), so an instance
               found by selection or by the call's target — not `direct`, a container of the
               instance itself — would lose it (spec §4.9) */
            isl_put_str(&t, isl_kt(c, inst)->symbol);
        } else if (!module_instance_prefix(c, home, inst, &t)) {
            return -1;
        }
        /* a verb the instance does not keep (spec §4.3, rule 13) */
        const char *cause = NULL;
        if (!proto_of && sig.found && !c->quiet && !isl_verb_available(c, home, sig.fn, inst, &cause)) {
            Text spelled = { .ok = true };
            isl_put(&spelled, isl_tok(a, callee).ptr, (size_t)(isl_tok(a, verb).ptr + isl_tok(a, verb).len - isl_tok(a, callee).ptr));
            Text where = { .ok = true }, why = { .ok = true };
            isl_put_str(&where, isl_kt(c, inst)->symbol);
            isl_put_str(&why, cause);
            isl_diag3(c, K_DIAG_VERB_NOT_IN_INSTANCE, isl_tok(a, callee), isl_keep(c, &spelled), isl_keep(c, &where), isl_keep(c, &why));
        }
    } else if (proto_of) {
        /* a type of a module that is not generic: its canonical name is its symbol */
        if (!k0 || !*k0->symbol) return -1;
        isl_put_module_prefix(&t, proto_home);
        isl_put_str(&t, "_");
        isl_put(&t, name.ptr, name.len);
        if (fsig.overloaded && argc > 1) isl_put_uint(&t, argc - 1);
        isl_put_str(&t, "_");
        isl_put_str(&t, k0->symbol);
        /* the instance of the function over this concrete type, for the closure (spec §4.14):
           `k0` is not itself a generic instance (the common case: an ordinary `typedef`), so
           `isl_record_seed` cannot carry its module forward through the one `module` field it
           keeps for the protocol function's own */
        {
            const KModule *concrete_module = module_ ? module_ : ast_module(c, home);
            /* `proto_home` is the file itself when the function over the protocol is
               this file's own: `ast_module` cannot find it (it is not its own import),
               but the function's own symbol already carries the right module (the
               same way a locally declared type's does, isl_kt_from_text above) */
            const KSymbol *fs = names_resolve(a->symbols, name);
            const KModule *proto_module = fs && fs->origin ? fs->origin : ast_module(c, proto_home);
            if (concrete_module && proto_module) {
                Text fn = { .ok = true };
                isl_put_module_prefix(&fn, proto_home);
                isl_put_str(&fn, "_");
                isl_put(&fn, name.ptr, name.len);
                if (fsig.overloaded && argc > 1) isl_put_uint(&fn, argc - 1);
                isl_put_str(&fn, "_");
                isl_put_str(&fn, k0->symbol);
                if (fn.ok && fn.n < K_SYMBOL_MAX) {
                    fn.s[fn.n] = 0;
                    isl_record_protocol_seed_plain(c, fn.s, proto_module, concrete_module,
                                                    k0->symbol, strlen(k0->symbol), name);
                }
            }
        }
    } else {
        isl_put_module_prefix(&t, home);
    }
    if (!proto_of) {
        isl_put_str(&t, "_");
        isl_put(&t, declared.ptr, declared.len);
        if (sig.found) {
            const KType *ki = inst >= 0 ? isl_kt(c, inst) : NULL;
            if (sig.rank_binder >= 0 && (!ki || !isl_put_verb_suffix(c, ki, &sig, argc, &t))) return -1;
            if (sig.rank_binder < 0 && sig.overloaded && argc > 1) isl_put_uint(&t, argc - 1);
        }
    }

    /* a function over a protocol has its own roles, not those of the verb it
       resolves through */
    if (proto_of) isl_roles_at_call(c, proto_home, &fsig, args, argc, callee, name);
    else isl_roles_at_call(c, home, &sig, args, argc, callee, name);

    /* a value of a set where the verb's parameter is the module's `tags`
       binder belongs to the instance's set (spec §4.3, rule 6) */
    if (inst >= 0 && sig.found && !proto_of && isl_kt(c, inst)->kind == KT_MODIFIER) {
        const KAstNode *mn = isl_module_node(home);
        size_t bi = 0;
        for (size_t j = mn->tags_first; j < mn->tags_end; j++) {
            if (!isl_ident(home, j)) continue;
            for (size_t k = 0; k < argc && k < sig.n; k++) {
                if (!k_symtab_same_name(sig.p[k].base, isl_tok(home, j)) || sig.p[k].pointer) continue;
                if (args[k].end != args[k].first + 1 || !isl_ident(a, args[k].first) || (int)bi >= isl_kt(c, inst)->argc) continue;
                const KType *set = isl_kt(c, isl_kt(c, inst)->arg[bi]);
                const KAst *where = set->module && isl_ast_of(c, set->module) ? isl_ast_of(c, set->module) : a;
                KTagsDecl tags_;
                if (!isl_tags_decl(where, set->name, &tags_)) continue;
                bool in = false;
                for (size_t m = 0; m < tags_.item_count; m++) if (k_symtab_same_name(tags_.items[m], isl_tok(a, args[k].first))) in = true;
                if (!in && isl_tag_of_some_set(a, isl_tok(a, args[k].first)))
                    isl_diag3(c, K_DIAG_TAG_FROM_OTHER_SET, isl_tok(a, args[k].first), isl_tok(a, args[k].first), set->name,
                          (keel_slice_char){0});
            }
            bi++;
        }
    }

    /* adaptation marks, from the declared parameter (spec §4.4, item 5) */
    for (size_t k = 0; sig.found && k < argc && k < sig.n; k++) {
        if (sig.p[k].is_type) {
            if (!isl_binder(home, sig.p[k].base)) {
                if (erased_type_arg_foreign(c, args[k])) {
                    isl_diag3(c, K_DIAG_TYPE_ARG_FOREIGN, isl_tok(a, args[k].first), isl_range_text(a, args[k]), none, none);
                    return -1;
                }
                isl_put_str(&t, " type:"); isl_put_uint(&t, k + 1);
            }
            continue;
        }
        int tk = k == 0 ? t0 : isl_type_of(c, args[k]);
        const KType *ak = tk >= 0 ? isl_kt(c, tk) : NULL;
        if (sig.p[k].is_array) {
            if (ak && ak->kind == KT_ARRAY) { isl_put_str(&t, " dim:"); isl_put_uint(&t, k + 1); }
            check_array_argument(c, home, &sig.p[k], args[k], ak);
            continue;
        }
        /* a function-pointer parameter takes the pointer as it is: a variable `h` of that type is
           passed as `h`, never as `&h` (rule 5 adapts data pointers only) */
        if (sig.p[k].is_fnptr) continue;
        /* a function over a protocol (spec §4.14, rule 7): the instance takes the concrete type
           by value or by pointer according to its own `byref`, not the redirected verb's (`sig`
           is `first`/`limit` or whichever verb matches the return type, found above to resolve
           the instance — its own pointer-ness is unrelated to the instance's signature) */
        bool wants_pointer = sig.p[k].pointer;
        if (proto_of && k == 0 && k0 && *k0->symbol && k0->kind != KT_ARRAY) {
            KSpecifier cs = { .kind = K_SPEC_NAMED_TYPE, .type_name = k0->name };
            wants_pointer = isl_spec_byref(a, &cs);
        }
        if (wants_pointer && ak && ak->pointers == 0 && ak->lvalue) { isl_put_str(&t, " &"); isl_put_uint(&t, k + 1); }
        /* a value parameter takes a pointer symbol `x` as `*x` (rule 5); only a bare name, not an
           expression, and not an array, whose record counts its dimension as a pointer */
        else if (!wants_pointer && ak && ak->pointers > 0 && ak->kind != KT_ARRAY &&
                 args[k].end == args[k].first + 1 && isl_ident(a, args[k].first)) { isl_put_str(&t, " *"); isl_put_uint(&t, k + 1); }
    }
    isl_emit(c, K_ISLAND_CALL, callee, &t);
    if (proto_of && !isl_returns_associated(proto_home, fsig.fn))
        return isl_ret_type(c, proto_home, fsig.fn, -1);
    return sig.found && sig.fn ? isl_ret_type(c, home, sig.fn, inst) : -1;
}

/* a call at token `i`, if it is one */
priv bool isl_call_at(Ctx *c, size_t i) {
    Callee ce;
    isl_resolution_begin(c);
    bool is = callee_at(c, i, &ce);
    if (is) call_core(c, i, ce.verb, ce.open, ce.module);
    isl_resolution_end(c);
    /* `f(x)[i]`, `f(x)->v[i]`: the result is the container (spec §2.2) */
    size_t close = is ? isl_close_paren(c->ast, ce.open, c->ast->tokens.len) : SIZE_MAX;
    if (close != SIZE_MAX) path_groups(c, i, close + 1);
    return is;
}

/* the tags item `name`, if some `tags` declaration of the file lists it: its symbol */
priv bool tag_value(const KAst *a, keel_slice_char name, Text *t) {
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_TAGS) continue;
        size_t j = n->name_end;
        if (!isl_punct(a, j, "[")) continue;
        for (bool item = true; j < n->end && !isl_punct(a, j, "]"); j++) {
            if (isl_punct(a, j, "[") || isl_punct(a, j, ",")) item = true;
            else if (item && isl_ident(a, j)) {
                item = false;
                if (!k_symtab_same_name(isl_tok(a, j), name)) continue;
                isl_put_module_prefix(t, a);
                isl_put_str(t, "_");
                isl_put_glued(t, a, n->name_first, n->name_end);
                isl_put_str(t, "_");
                isl_put(t, name.ptr, name.len);
                return true;
            }
        }
    }
    return false;
}

/* whether `name` is a value of a set declared in `where` */
priv bool isl_tag_of_some_set(const KAst *where, keel_slice_char name) {
    Text scratch = { .ok = true };
    return tag_value(where, name, &scratch);
}

/* `Set.VALUE` where `Set` is a `tags` of this file and VALUE one of its items
   (spec §4.9): the item's symbol replaces the three tokens. Also `Set.VALUE`
   where `Set` is a tags set `types` injected from another module (spec §4.1
   regra 6, since 0.3.0): the item's symbol, same as a qualified use would
   write it. False for any other. */
priv bool isl_tag_qualified(Ctx *c, size_t i) {
    KAst *a = c->ast;
    KToken set = isl_tok(a, i), item = isl_tok(a, i + 2);
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *n = isl_node_at(a, k);
        if (n->kind != K_AST_TAGS || n->name_first + 1 != n->name_end || !k_symtab_same_name(isl_tok(a, n->name_first), set)) continue;
        Text t = { .ok = true };
        isl_put_glued(&t, a, i, i + 3);
        isl_put_str(&t, " \xe2\x86\x92 ");
        if (!tag_value(a, item, &t)) return false;
        isl_emit(c, K_ISLAND_NAME, i, &t);
        return true;
    }
    const KSymbol *s = a->symbols ? names_resolve(a->symbols, set) : NULL;
    if (s && s->kind == K_SYM_TAGS && s->origin && s->origin->ast && tags_has_item(s->origin->ast, set, item)) {
        char sym[K_DETAIL_MAX];
        size_t n = names_mangle(s, (keel_slice_char){ sizeof sym, sym });
        if (n > sizeof sym) return false;
        Text t = { .ok = true };
        isl_put_glued(&t, a, i, i + 3);
        isl_put_str(&t, " \xe2\x86\x92 ");
        isl_put(&t, sym, n);
        isl_put_str(&t, "_");
        isl_put(&t, item.ptr, item.len);
        isl_emit(c, K_ISLAND_NAME, i, &t);
        return true;
    }
    return false;
}

priv void isl_name_island(Ctx *c, size_t i) {
    KAst *a = c->ast;
    KToken name = isl_tok(a, i);
    const Local *l = isl_find_local(c, name);
    if (l && !l->global) return;                    /* a local, or a parameter: not a name of the module */
    Text t = { .ok = true };
    isl_put(&t, name.ptr, name.len);
    isl_put_str(&t, " \xe2\x86\x92 ");
    const KSymbol *s = names_resolve(a->symbols, name);
    if (s && (s->kind == K_SYM_CONSTANT || s->kind == K_SYM_VARIABLE || s->kind == K_SYM_FUNCTION) && s->origin) {
        if (c->check_draft_uses && !c->quiet && s->kind == K_SYM_FUNCTION &&
            draft_only_name(s->origin->ast ? s->origin->ast : a, name, false)) {
            draft_use(c, name, name);
            return;
        }
        char sym[K_DETAIL_MAX];
        size_t n = names_mangle(s, (keel_slice_char){ sizeof sym, sym });
        if (n > sizeof sym) return;
        isl_put(&t, sym, n);
    } else if (!tag_value(a, name, &t)) {
        return;
    }
    isl_emit(c, K_ISLAND_NAME, i, &t);
}

/* whether `item` is listed by the `tags` declaration of `set` in `where` */
priv bool tags_has_item(const KAst *where, keel_slice_char set, keel_slice_char item) {
    for (size_t i = 0; i < where->nodes.len; i++) {
        const KAstNode *n = isl_node_at(where, i);
        if (n->kind != K_AST_TAGS || n->name_first + 1 != n->name_end || !k_symtab_same_name(isl_tok(where, n->name_first), set)) continue;
        size_t j = n->name_end;
        if (!isl_punct(where, j, "[")) continue;
        for (bool first = true; j < n->end && !isl_punct(where, j, "]"); j++) {
            if (isl_punct(where, j, "[") || isl_punct(where, j, ",")) first = true;
            else if (first && isl_ident(where, j)) {
                first = false;
                if (k_symtab_same_name(isl_tok(where, j), item)) return true;
            }
        }
    }
    return false;
}

/* The module's own name written out in full before `.IDENT` (spec §2.5): `foo.helper(2)` inside
   `module foo;`, and `main.helper(2)` inside `module main;` even though `main` is also a function.
   A function, variable or constant the module declares gets the island `foo.helper -> foo_helper`;
   returns the tokens after the first that it covers (the qualifier and the member), or 0 when
   the use is not one: a local of that name wins, and so does a member access (`x.foo.helper`). */
priv size_t isl_own_qualified_name(Ctx *c, size_t i) {
    KAst *a = c->ast;
    const KAstNode *mod = isl_module_node(a);
    if (!mod || mod->name_first >= mod->name_end || !isl_ident(a, i)) return 0;
    if (i > 0 && (isl_punct(a, i - 1, ".") || isl_punct(a, i - 1, "->"))) return 0;
    size_t q = mod->name_end - mod->name_first;
    for (size_t k = 0; k < q; k++)
        if (!k_symtab_same_name(isl_tok(a, i + k), isl_tok(a, mod->name_first + k))) return 0;
    if (!isl_punct(a, i + q, ".") || !isl_ident(a, i + q + 1)) return 0;
    const Local *l = isl_find_local(c, isl_tok(a, i));
    if (l && !l->global) return 0;
    KToken member = isl_tok(a, i + q + 1);
    bool declared = false;
    for (size_t k = 0; k < a->nodes.len && !declared; k++) {
        const KAstNode *d = isl_node_at(a, k);
        declared = (d->kind == K_AST_FUNCTION || d->kind == K_AST_VARIABLE || d->kind == K_AST_CONSTEXPR) &&
                   d->name_first < d->name_end && k_symtab_same_name(isl_tok(a, d->name_first), member);
    }
    const KSymbol *s = declared ? names_resolve(a->symbols, member) : NULL;
    if (!s || !s->origin || (s->kind != K_SYM_FUNCTION && s->kind != K_SYM_VARIABLE && s->kind != K_SYM_CONSTANT)) return 0;
    char sym[K_DETAIL_MAX];
    size_t n = names_mangle(s, (keel_slice_char){ sizeof sym, sym });
    if (n > sizeof sym) return 0;
    Text t = { .ok = true };
    isl_put_glued(&t, a, i, i + q + 2);
    isl_put_str(&t, " \xe2\x86\x92 ");
    isl_put(&t, sym, n);
    isl_emit(c, K_ISLAND_NAME, i, &t);
    return q + 1;
}

/* `Q.IDENT` that is not a call: a constant, a variable or a function of the
   module the qualifier names. `Q` is `qlen` tokens — an alias (1), or the
   module's own dotted name written out without `as` (spec §4.1 regra 5; `*qlen`
   of isl_module_alias_at). What the module does not export goes on as the
   qualified name, for the C compiler to validate (spec §4.4, item 3).
   Returns the tokens after `Q` that the island covers: `qlen + 1`, or
   `qlen + 3` for `Q.Set.VALUE`. */
priv size_t isl_qualified_name(Ctx *c, size_t i, size_t qlen, const KModule *module_) {
    KAst *a = c->ast;
    size_t dot = i + qlen;   /* the '.' right after the qualifier */
    KToken member = isl_tok(a, dot + 1);
    Text t = { .ok = true };
    size_t end = dot + 2;    /* one past the member: what the island covers so far */
    const KSymbol *found = NULL;
    for (size_t k = 0; k < module_->symbol_count && !found; k++)
        if (k_symtab_same_name(module_->symbols[k].name, member)) found = &module_->symbols[k];
    /* `Q.Set.VALUE`: the value of a set of the module, written with its level (spec §4.9) */
    if (found && found->kind == K_SYM_TAGS && module_->ast && isl_punct(a, end, ".") && isl_ident(a, end + 1) &&
        tags_has_item(module_->ast, member, isl_tok(a, end + 1)))
        end += 2;
    isl_put_glued(&t, a, i, end);
    isl_put_str(&t, " \xe2\x86\x92 ");
    if (found) {
        if (c->check_draft_uses && !c->quiet && found->kind == K_SYM_FUNCTION && module_->ast &&
            draft_only_name(module_->ast, member, true)) {
            draft_use(c, isl_tok(a, i), isl_range_text(a, (Range){i, end}));
            return qlen + 1;
        }
        char sym[K_DETAIL_MAX];
        size_t n = names_mangle(found, (keel_slice_char){ sizeof sym, sym });
        if (n > sizeof sym) return qlen + 1;
        isl_put(&t, sym, n);
        if (end == dot + 4) {
            isl_put_str(&t, "_");
            KToken item = isl_tok(a, dot + 3);
            isl_put(&t, item.ptr, item.len);
        }
    } else if (module_->ast) {
        for (size_t k = 0; k < module_->ast->nodes.len; k++) {
            const KAstNode *decl = isl_node_at(module_->ast, k);
            if (!decl->is_public && decl->kind != K_AST_IMPORT && decl->name_first < decl->name_end &&
                k_symtab_same_name(isl_tok(module_->ast, decl->name_first), member))
                return qlen + 1;
        }
        /* a value of a set of the module, written without the level of the set:
           from outside, `M.Set.VALUE` (spec §4.2, item 9) */
        if (isl_tag_of_some_set(module_->ast, member)) {
            Text written = { .ok = true };
            isl_put_glued(&written, a, i, dot + 2);
            isl_diag3(c, K_DIAG_ENUM_CONSTANT_WITHOUT_TYPE, isl_tok(a, i), isl_keep(c, &written), member, (keel_slice_char){0});
            return qlen + 1;
        }
        isl_put_module_prefix(&t, module_->ast);
        isl_put_str(&t, "_");
        isl_put(&t, member.ptr, member.len);
    } else {
        return qlen + 1;
    }
    isl_emit(c, K_ISLAND_NAME, i, &t);
    return end - i - 1;
}

/* ---- declarations ------------------------------------------------------ */

priv bool isl_is_arena(const KAst *a, const KSpecifier *spec) {
    if (spec->kind != K_SPEC_NAMED_TYPE) return false;
    const KSymbol *s = names_resolve(a->symbols, spec->type_name);
    return s && s->kind == K_SYM_TYPE && s->origin &&
           k_symtab_same_name(s->origin->name, diag_text("keel.arena")) &&
           k_symtab_same_name(s->name, diag_text("arena"));
}

/* A keel type at token `i`: its `type` island, then what it declares. Returns
   the index of the last token of the specifier. */

/* a name the body of a `later` defer reads, declared again inside: the
   cleanup at an exit from here would read this one (defer-later-shadowed) */
priv void isl_note_shadow(Ctx *c, KToken name) {
    KAst *a = c->ast;
    for (size_t k = 0; k < c->later_count; k++) {
        if (c->depth <= c->later[k].depth || c->later[k].shadow.len) continue;
        for (size_t j = c->later[k].body_first; j < c->later[k].body_end; j++)
            if (isl_ident(a, j) && k_symtab_same_name(isl_tok(a, j), name)) {
                c->later[k].shadow = name;
                c->later[k].shadow_depth = c->depth;
                break;
            }
    }
}

/* whether `name` is the binder of an `array` parameter of `fn`: `[size_t name]` */
priv bool isl_binder_of(const KAst *a, const KAstNode *fn, KToken name) {
    size_t end = fn->body_first != SIZE_MAX ? fn->body_first : fn->end;
    for (size_t j = fn->name_end; j + 3 < end; j++)
        if (isl_punct(a, j, "[") && isl_word(a, j + 1, "size_t") && k_symtab_same_name(isl_tok(a, j + 2), name) && isl_punct(a, j + 3, "]"))
            return true;
    return false;
}

/* `int fd = 3;`, `struct S *p;`: a C declaration opening a statement, read
   only far enough to find the name it declares */
priv bool isl_c_declares(const KAst *a, size_t i, size_t from) {
    if (!(isl_punct(a, i + 1, "=") || isl_punct(a, i + 1, ";") || isl_punct(a, i + 1, ",") || isl_punct(a, i + 1, "["))) return false;
    size_t j = i, types = 0;
    while (j > from && j + 6 > i) {
        size_t p = j - 1;
        if (isl_punct(a, p, ";") || isl_punct(a, p, "{") || isl_punct(a, p, "}")) return types > 0;
        if (isl_punct(a, p, "*")) { j = p; continue; }
        if (isl_word(a, p, "return") || isl_word(a, p, "goto") || isl_word(a, p, "case") || isl_word(a, p, "else") ||
            isl_word(a, p, "do") || isl_word(a, p, "sizeof") || isl_word(a, p, "defer"))
            return false;                                   /* a statement, not a declaration */
        if (isl_ident(a, p) || token_is_c_word(isl_tok(a, p))) { types++; j = p; continue; }
        return false;
    }
    return false;
}

/* As isl_c_declares, for a parameter: token i is the declarator of a parameter
   whose type keel does not read. The walk back over `*` and type words ends at
   the `(` that opens the list or at the `,` of the previous parameter. */
priv bool isl_c_param_declares(const KAst *a, size_t i, size_t from) {
    if (!isl_ident(a, i)) return false;
    if (!(isl_punct(a, i + 1, ",") || isl_punct(a, i + 1, ")") || isl_punct(a, i + 1, "["))) return false;
    size_t j = i, types = 0;
    while (j > from && j + 6 > i) {
        size_t p = j - 1;
        if (isl_punct(a, p, "(") || isl_punct(a, p, ",")) return types > 0;
        if (isl_punct(a, p, "*")) { j = p; continue; }
        if (isl_ident(a, p) || token_is_c_word(isl_tok(a, p))) { types++; j = p; continue; }
        return false;
    }
    return false;
}

priv size_t isl_declaration(Ctx *c, size_t i, const KSpecifier *spec, KLexer *lexer, KToken next,
                          bool signature, bool declarators) {
    KAst *a = c->ast;
    isl_check_arguments(c, spec, isl_tok(a, i));
    size_t end = isl_index_at(a, i, spec->text.ptr + spec->text.len);

    bool primitive = spec->kind == K_SPEC_NAMED_TYPE && names_primitive(spec->type_name);
    if (!primitive) {
        char sym[K_DETAIL_MAX];
        size_t n = SIZE_MAX;
        if (c->inst_mode) {
            /* the type as the instance reads it: the binders are its arguments */
            isl_resolution_begin(c);
            int t = isl_kt_from_home(c, a, spec->text, 0);
            const char *ks = isl_kt_symbol(c, t);
            size_t kl = strlen(ks);
            /* a C type the instance takes (`i32`, `const char`) has no island: the
               binder is written in its place by the emitter */
            bool c_type = t >= 0 && (isl_kt(c, t)->kind == KT_PRIM || (!isl_kt(c, t)->module && isl_kt(c, t)->kind != KT_MODIFIER));
            if (kl && kl < sizeof sym && !c_type) { memcpy(sym, ks, kl); n = kl; }
            isl_resolution_end(c);
        } else if (spec->kind == K_SPEC_MODIFIER) n = instances_spec_symbol(spec->text, a->symbols, sym, sizeof sym);
        else {
            const KSymbol *s = names_resolve(a->symbols, spec->type_name);
            if (s && s->origin) n = names_mangle(s, (keel_slice_char){ sizeof sym, sym });
        }
        if (n <= sizeof sym) {
            Text t = { .ok = true };
            isl_put_tokens(&t, a, i, end);
            isl_put_str(&t, " \xe2\x86\x92 ");
            isl_put(&t, sym, n);
            isl_emit(c, K_ISLAND_TYPE, i, &t);
        }
    }

    if (!declarators) return end - 1;

    bool external = i > 0 && isl_word(a, i - 1, "extern");
    TKPpKind pp;
    for (KToken d = next; d.len; ) {
        KDeclarator decl;
        KToken after;
        if (!(token_is_punct(d, "*") || token_is_punct(d, "(") || token_is_ident(d))) break;
        if (!parser_declarator_scan(lexer, d, &decl, &after, &pp) || !decl.name.len) break;
        if (decl.has_function_suffix && !decl.parenthesized) break;   /* a prototype */
        size_t at = isl_index_at(a, i, decl.name.ptr);
        if (!signature && c->depth > 0) isl_check_name(c, decl.name, false, false);
        if (!signature) isl_note_shadow(c, decl.name);
        isl_add_local(c, (Local){ .name = decl.name, .spec = *spec, .decl_at = at,
                              .pointers = decl.pointer_depth + (decl.has_array_suffix ? 1 : 0),
                              .c_rank = decl.has_array_suffix && !decl.parenthesized
                                  ? isl_rank_of(decl.name.ptr + decl.name.len, after.len ? after.ptr : decl.name.ptr + decl.name.len) : 0 });

        bool initialized = token_is_punct(after, "=");
        if (!signature && !external && !initialized && decl.pointer_depth == 0 &&
            !decl.parenthesized && isl_is_arena(a, spec) &&
            (token_is_punct(after, ",") || token_is_punct(after, ";"))) {
            Text t = { .ok = true };
            isl_put(&t, decl.name.ptr, decl.name.len);
            isl_emit(c, K_ISLAND_IMPLICIT_INIT, at, &t);
        }
        if (initialized) {
            static const char *const stops[] = { ",", ";" };
            size_t which;
            if (!c->has_target) { c->has_target = true; c->target = *spec; }
            KToken value = lexer_next(lexer, &pp);
            parser_scan_opaque_until(lexer, value, stops, 2, &which, &after, &pp);
        }
        /* in `(T *e, M.cursor c : x)` the comma separates binders, not declarators */
        size_t before = i;     /* past the qualifiers: `(const T *e, M.cursor c : x)` */
        while (before > 0 && (isl_word(a, before - 1, "const") || isl_word(a, before - 1, "volatile"))) before--;
        bool binder = before > 0 && (isl_punct(a, before - 1, "(") || isl_punct(a, before - 1, ","));
        if (signature || binder || !token_is_punct(after, ",")) break;
        d = lexer_next(lexer, &pp);
    }
    return end - 1;
}

/* Protocol mode (parser_islands_collect_instance with proto_fn): at token i, the
   protocol parameter `Proto C x` of the function being read, or its type's
   associated name `C.assoc`. The parameter becomes a local of the concrete type;
   `C.assoc` gets the type island of what the concrete type's verb returns — the
   verb the protocol declares with that result (backend §5.19, rules 2 and 3).
   *next is the token after what was read. */
priv bool isl_proto_param(Ctx *c, size_t i, size_t *next) {
    KAst *a = c->ast;
    const KAstNode *fn = c->fn;
    if (!fn || fn->kind != K_AST_FUNCTION) return false;
    Param p[K_PARAMS_MAX];
    size_t np = isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX || !np || !p[0].is_protocol) return false;
    size_t base = p[0].lead;
    /* the alias is optional (spec §4.14): `Proto C x`, or `Proto x`, whose type is the
       concrete one with no name for it (`IndexPtr items`, spec §4.14 example) */
    bool alias = base + 3 == p[0].end && isl_ident(a, base + 1) && isl_ident(a, base + 2);
    bool bare = base + 2 == p[0].end && isl_ident(a, base + 1);
    if (!alias && !bare) return false;
    size_t name_at = alias ? base + 2 : base + 1;
    KToken binder = alias ? isl_tok(a, base + 1) : (KToken){0};
    if (i == base) {
        Local l = { .name = isl_tok(a, name_at), .decl_at = name_at, .depth = c->depth };
        if (c->proto_array) {
            /* an `array` of one dimension, its extent by the binder (backend §5.18) */
            l.rank = 1;
            l.pointers = 1;
            l.element = (keel_slice_char){ strlen(c->inst_types[1].symbol), c->inst_types[1].symbol };
            l.dims = diag_text("[size_t N]");
            Text d = { .ok = true };
            isl_put(&d, l.name.ptr, l.name.len);
            isl_put_str(&d, " [size_t N]");
            isl_emit(c, K_ISLAND_ARRAY, name_at, &d);
        } else {
            if (alias) l.spec = (KSpecifier){ .kind = K_SPEC_MODIFIER, .modifier_name = binder, .text = binder };
            l.proto_param = true;
            l.pointers = c->proto_byref ? 1 : 0;
        }
        isl_add_local(c, l);
        *next = name_at + 1;
        return true;
    }
    if (alias && i < fn->name_first && k_symtab_same_name(isl_tok(a, i), binder) && isl_punct(a, i + 1, ".") && isl_ident(a, i + 2)) {
        KProtocolDecl pd;
        if (!isl_protocol_decl(c, a, p[0].base, &pd, 0)) return false;
        const KProtocolVerb *v = isl_verb_for_return(a, fn, &pd);
        if (!v) return false;
        Sig vs = isl_find_verb(c->proto_own, v->name, v->arity);
        if (!vs.found) return false;
        isl_resolution_begin(c);
        int t = isl_ret_type(c, c->proto_own, vs.fn, 0);
        const char *sym = isl_kt_symbol(c, t);
        Text d = { .ok = true };
        isl_put_glued(&d, a, i, i + 3);
        isl_put_str(&d, " \xe2\x86\x92 ");
        isl_put_str(&d, sym);
        if (*sym) isl_emit(c, K_ISLAND_TYPE, i, &d);
        isl_resolution_end(c);
        *next = i + 3;
        return true;
    }
    return false;
}

priv KLexeme isl_lexeme_at(const KAst *a, size_t i) { return *keel_buffer_KLexeme_ptr(&a->tokens, i); }

/* ---- defer, foreach, walk, match (stages 4c, 4d, 4f) ----------------- */

priv void isl_put_range(Text *t, const KAst *a, size_t first, size_t end) {
    for (size_t j = first; j < end; j++) {
        if (j > first) {
            bool tight = isl_punct(a, j, ".") || isl_punct(a, j - 1, ".") || isl_punct(a, j, "..") || isl_punct(a, j - 1, "..") ||
                         isl_punct(a, j, "->") || isl_punct(a, j - 1, "->") || isl_punct(a, j, ",") || isl_punct(a, j - 1, "(") ||
                         isl_punct(a, j, ")") || isl_punct(a, j, "[") || isl_punct(a, j - 1, "[") || isl_punct(a, j, "]") ||
                         isl_punct(a, j - 1, "*") || isl_punct(a, j - 1, "&");
            if (!tight) isl_put_str(t, " ");
            else if (isl_punct(a, j - 1, ",")) isl_put_str(t, " ");
        }
        isl_put(t, isl_tok(a, j).ptr, isl_tok(a, j).len);
    }
}

/* the '{' that opens the block holding token `i`, or SIZE_MAX. `from` is a
   position already known to be outside any conditional group open at `i`
   (every caller passes a function's own body_first, itself the token right
   after the function's own '{' — a scanner with no group to resolve). A
   stack of the '{' seen, built going FORWARD with KGroupDepth so the groups
   of keel-spec §2.4 between `from` and `i` collapse to one opening apiece
   instead of adding every alternative's on top of each other, answers the
   question a backward scan cannot: which of those openings is still open
   right before `i`, and not already closed by its own '}' earlier in the
   same forward walk. */
priv size_t isl_enclosing_brace(const KAst *a, size_t from, size_t i) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_BRACE);
    size_t stack[K_BRACE_STACK_MAX];
    int top = 0;      /* stack[0..top) are the '{' indices still open */
    for (size_t j = from; j < i; j++) {
        KLexeme l = isl_lexeme_at(a, j);
        int before = gd.depth;
        group_depth_feed(&gd, l.token, l.pp_kind);
        /* ordinary push/pop moves one at a time; crossing a group's `#else`
           or `#endif` can jump by more, unwinding (or, going into the next
           alternative, never re-growing past) what the alternative just left
           pushed — all of it still below `i`, by construction (above) */
        while (gd.depth > before && top < K_BRACE_STACK_MAX) { stack[top++] = j; before++; }
        while (gd.depth < before && top > 0) { top--; before--; }
    }
    return top > 0 ? stack[top - 1] : SIZE_MAX;
}

/* the control word whose statement token `j` is the body of — `if`, `while`,
   `for`, `switch` before a ')', or `else` and `do' themselves — or NULL */
priv const char *isl_control_before(const KAst *a, size_t from, size_t j) {
    if (j <= from) return NULL;
    if (isl_word(a, j - 1, "else")) return "else";
    if (isl_word(a, j - 1, "do")) return "do";
    if (!isl_punct(a, j - 1, ")")) return NULL;
    size_t depth = 0;
    for (size_t k = j - 1; k-- > from; ) {
        if (isl_punct(a, k, ")")) depth++;
        else if (isl_punct(a, k, "(")) {
            if (depth) { depth--; continue; }
            static const char *const words[] = { "if", "while", "for", "switch" };
            for (size_t w = 0; w < 4; w++) if (k > from && isl_word(a, k - 1, words[w])) return words[w];
            return NULL;
        }
    }
    return NULL;
}

/* defer [capture] body (spec §4.6, cgen-tool §5.2: the capture as written, or
   `later` when none is written) */

/* The indirection of a C declarator the walk registers: its leading `*`, and one
   more for an array, as the Local of a keel declaration counts it. */
priv int c_pointers(const KAst *a, size_t i) {
    int n = isl_punct(a, i + 1, "[") ? 1 : 0;
    for (size_t p = i; p > 0 && isl_punct(a, p - 1, "*"); p--) n++;
    return n;
}

priv void defer_island(Ctx *c, const KAstNode *n, size_t at) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    const char *ctl = isl_control_before(a, n->first, at);
    if (ctl) isl_diag3(c, K_DIAG_DEFER_WITHOUT_BRACES, isl_tok(a, at), diag_text(ctl), none, none);
    size_t brace = isl_enclosing_brace(a, n->first, at);
    const char *block = brace != SIZE_MAX ? isl_control_before(a, n->first, brace) : NULL;
    if (block && (!strcmp(block, "if") || !strcmp(block, "else") || !strcmp(block, "switch")))
        isl_diag3(c, K_DIAG_DEFER_IN_CONTROL_BLOCK, isl_tok(a, at), diag_text(block), none, none);
    Text d = { .ok = true };
    if (isl_punct(a, at + 1, "[")) {
        size_t close = isl_close_bracket(a, at + 1, n->end);
        if (close == SIZE_MAX) return;
        if (isl_word(a, at + 2, "later") && close > at + 3)
            isl_diag3(c, K_DIAG_LATER_WITH_CAPTURE, isl_tok(a, at + 3), isl_range_text(a, (Range){ at + 3, close }), none, none);
        /* each entry of `[now ...]` ends in its name: keel rebuilds the copy
           from the tokens before it (spec §4.6, hidden-declarator) */
        if (isl_word(a, at + 2, "now"))
            for (size_t j = at + 3, st = at + 3, depth = 0; j <= close; j++) {
                if (j < close && (isl_punct(a, j, "(") || isl_punct(a, j, "["))) depth++;
                else if (j < close && (isl_punct(a, j, ")") || isl_punct(a, j, "]"))) depth--;
                else if (j == close || (!depth && isl_punct(a, j, ","))) {
                    if (j > st && !isl_ident(a, j - 1)) {
                        size_t nm = j - 1;
                        while (nm > st && !isl_ident(a, nm)) nm--;
                        isl_diag3(c, K_DIAG_HIDDEN_DECLARATOR, isl_tok(a, nm), isl_tok(a, nm), none, none);
                    }
                    st = j + 1;
                }
            }
        isl_put_range(&d, a, at + 2, close);
    } else {
        isl_put_str(&d, "later");
    }
    isl_emit(c, K_ISLAND_DEFER, at, &d);
    bool later_ = !isl_punct(a, at + 1, "[") || isl_word(a, at + 2, "later");
    if (later_ && c->later_count < sizeof c->later / sizeof *c->later) {
        size_t first = isl_punct(a, at + 1, "[") ? isl_close_bracket(a, at + 1, n->end) + 1 : at + 1;
        size_t end = first;
        for (size_t depth = 0; end < n->end; end++) {
            if (isl_punct(a, end, "{") || isl_punct(a, end, "(")) depth++;
            else if (isl_punct(a, end, "}") || isl_punct(a, end, ")")) { if (--depth == 0 && isl_punct(a, end, "}")) break; }
            else if (!depth && isl_punct(a, end, ";")) break;
        }
        c->later[c->later_count++] = (__typeof__(c->later[0])){ .at = at, .body_first = first, .body_end = end,
                                                                .depth = c->depth };
    }
}

/* the protocols of the base live in the prelude (spec §5.1, rule 9) */
priv const KAst *protocols_ast(const Ctx *c) {
    const KModule *m = isl_module_by_name(c->ast->symbols, "keel");
    return m && m->ast ? m->ast : NULL;
}

/* Whether the type of `r`, which has kind KT_MODIFIER or KT_NAMED, meets the
   base protocol `proto`; `missing` names the verbs it lacks. A type the pass
   cannot see is taken as meeting it: C decides. */
priv bool meets(Ctx *c, Range r, const char *proto, Text *missing) {
    int t = isl_type_of(c, r);
    if (t < 0) return true;
    const KType *k = isl_kt(c, t);
    if (k->kind != KT_MODIFIER && k->kind != KT_NAMED && k->kind != KT_ARRAY) return true;
    const KAst *pa = protocols_ast(c);
    KProtocolDecl pd;
    if (!pa || !isl_protocol_decl(c, pa, diag_text(proto), &pd, 0)) return true;
    const KAst *own;
    if (k->kind == KT_ARRAY) {
        /* an `array` meets a protocol by the verbs of keel.array (spec §5.1) */
        const KModule *am = isl_module_by_name(c->ast->symbols, "keel.array");
        own = am && am->ast ? am->ast : NULL;
        if (!own) { isl_put_str(missing, "its verbs"); return false; }
        return isl_satisfies(c, own, (keel_slice_char){0}, &pd, missing, isl_tok(c->ast, r.first));
    }
    own = k->module && k->module->ast ? k->module->ast : c->ast;
    return isl_satisfies(c, own, k->name, &pd, missing, isl_tok(c->ast, r.first));
}

/* ---- the chain of names of a `typedef` (spec §5.1, rule 3) ------------------ */

/* how many verbs of `pd` the module `own` declares with `receiver` as the receiver */
priv size_t declared_verbs(const KAst *own, keel_slice_char receiver, const KProtocolDecl *pd) {
    size_t n = 0;
    for (size_t i = 0; i < pd->verb_count; i++) {
        const KProtocolVerb *v = &pd->verbs[i];
        Sig sig = isl_find_verb(own, v->name, v->arity);
        if (sig.found && receiver.len && v->receiver < sig.n && !sig.p[v->receiver].is_array &&
            !k_symtab_same_name(sig.p[v->receiver].base, receiver))
            sig.found = false;
        if (sig.found) n++;
    }
    return n;
}

/* The container is declared by the name of a `typedef` of an instance: the protocol is looked for in
   the module of that name and then, down the chain of names, in the module each one names, ending in
   the instance's (spec §5.1, rule 3). A module that declares all the verbs of a protocol the
   construction accepts decides; one that declares only some does not meet it, and the search stops
   there. Returns 1 with the verbs' prefix, 0 when the container is not that case (the ordinary path
   decides), -1 when the diagnostic was emitted. */
priv int isl_chain_search(Ctx *c, const KSymbol *s, int it, const char *const *protos, size_t nprotos, Range box, IslChain *out) {
    KAst *a = c->ast;
    if (!s || s->kind != K_SYM_TYPE || !s->alias.len) return 0;
    if (it < 0 || isl_kt(c, it)->kind != KT_MODIFIER || !*isl_kt_symbol(c, it)) return 0;
    const KAst *pa = protocols_ast(c);
    KProtocolDecl pds[4];
    size_t np = 0;
    for (size_t k = 0; pa && k < nprotos && np < 4; k++)
        if (isl_protocol_decl(c, pa, diag_text(protos[k]), &pds[np], 0)) np++;
    if (!np) return 0;
    KToken at = isl_tok(a, box.first);
    for (int depth = 0; s && depth < 8; depth++) {
        const KAst *ma = s->origin ? isl_ast_of(c, s->origin) : NULL;
        if (!ma) ma = a;
        size_t best = 0, partial = 0;
        for (size_t k = 0; k < np; k++) {
            size_t d = declared_verbs(ma, s->name, &pds[k]);
            if (d == pds[k].verb_count) {
                Text miss = { .ok = true };
                isl_satisfies(c, ma, s->name, &pds[k], &miss, at);   /* the roles, once */
                Text pre = { .ok = true };
                isl_put_module_prefix(&pre, ma);
                if (!pre.ok || pre.n >= sizeof out->verbs || strlen(isl_kt_symbol(c, it)) >= sizeof out->inst) return 0;
                memcpy(out->verbs, pre.s, pre.n); out->verbs[pre.n] = 0;
                strcpy(out->inst, isl_kt_symbol(c, it));
                out->home = ma;
                isl_record_seed(c, it, out->inst, K_CLOSURE_INSTANCE, isl_kt(c, it)->module);
                return 1;
            }
            if (d > best) { best = d; partial = k; }
        }
        if (best) {
            Text miss = { .ok = true };
            isl_satisfies(c, ma, s->name, &pds[partial], &miss, at);
            isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, at, isl_range_text(a, box), diag_text(protos[partial]), isl_keep(c, &miss));
            return -1;
        }
        const KSymbolTable *home = ma->symbols;
        KLexer lexer;
        TKPpKind pp;
        KToken first = isl_enter_text(s->alias, &lexer, &pp);
        while (first.len && (token_spelled(first, "const") || token_spelled(first, "volatile")))
            first = lexer_next(&lexer, &pp);
        KSpecifier sp;
        KToken nxt;
        if (!first.len || !token_is_ident(first) || !parser_declarator_known_type(&lexer, first, home, &sp, &nxt, &pp)) break;
        const KSymbol *s2 = sp.kind == K_SPEC_NAMED_TYPE ? names_resolve(home, sp.type_name) : NULL;
        if (!s2 || s2->kind != K_SYM_TYPE || !s2->alias.len) break;
        s = s2;
    }
    /* the instance's own module closes the chain */
    const KType *k = isl_kt(c, it);
    const KAst *own = k->module ? isl_ast_of(c, k->module) : NULL;
    Text miss = { .ok = true };
    for (size_t p = 0; own && p < np; p++) {
        Text m1 = { .ok = true };
        if (isl_satisfies(c, own, k->name, &pds[p], &m1, at)) {
            if (strlen(isl_kt_symbol(c, it)) >= sizeof out->inst) return 0;
            strcpy(out->verbs, isl_kt_symbol(c, it)); strcpy(out->inst, out->verbs);
            out->home = own;
            isl_record_seed(c, it, out->inst, K_CLOSURE_INSTANCE, k->module);
            return 1;
        }
        if (!p) miss = m1;
    }
    isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, at, isl_range_text(a, box), diag_text(protos[0]), isl_keep(c, &miss));
    return -1;
}

/* the chain of names of a container declared as the local `l` */
priv int chain_of_local(Ctx *c, const Local *l, const char *const *protos, size_t nprotos, Range box, IslChain *out) {
    if (l->spec.kind != K_SPEC_NAMED_TYPE) return 0;
    const KSymbol *s = names_resolve(c->ast->symbols, l->spec.type_name);
    return isl_chain_search(c, s, isl_kt_written(c, l->spec.text), protos, nprotos, box, out);
}

/* the statement after token `at`: a block to its '}', or a statement to its ';' */
priv size_t statement_end(const KAst *a, size_t at, size_t end) {
    size_t depth = 0;
    for (size_t j = at; j < end; j++) {
        if (isl_punct(a, j, "{") || isl_punct(a, j, "(") || isl_punct(a, j, "[")) depth++;
        else if (isl_punct(a, j, "}") || isl_punct(a, j, ")") || isl_punct(a, j, "]")) {
            if (depth && --depth == 0 && isl_punct(a, j, "}") && isl_punct(a, at, "{")) return j;
        }
        else if (!depth && isl_punct(a, j, ";")) return j;
    }
    return end;
}

/* `push`, `pop` or `clear` over the container `box` in [first, end): the body
   of the construction that goes over it (spec §4.7, §4.8) */
priv void mutations(Ctx *c, size_t first, size_t end, Range box, const char *what) {
    KAst *a = c->ast;
    keel_slice_char text = isl_range_text(a, box);
    static const char *const verbs[] = { "push", "pop", "clear" };
    for (size_t j = first; j < end; j++) {
        if (!isl_punct(a, j + 1, "(")) continue;
        bool verb = false;
        for (size_t v = 0; v < 3; v++) if (isl_word(a, j, verbs[v])) verb = true;
        if (!verb) continue;
        size_t arg = j + 2, stop = arg;
        for (size_t depth = 0; stop < end; stop++) {
            if (isl_punct(a, stop, "(") || isl_punct(a, stop, "[")) depth++;
            else if ((isl_punct(a, stop, ")") || isl_punct(a, stop, "]")) && depth-- == 0) break;
            else if (!depth && isl_punct(a, stop, ",")) break;
        }
        while (arg < stop && isl_punct(a, arg, "&")) arg++;
        keel_slice_char got = isl_range_text(a, (Range){ arg, stop });
        if (stop > arg && got.len == text.len && !memcmp(got.ptr, text.ptr, text.len))
            isl_diag3(c, K_DIAG_MUTATION_DURING_TRAVERSAL, isl_tok(a, j), isl_tok(a, j), text, diag_text(what));
    }
}

/* whether the module declares `name` as a struct or a union of its own, and not as another name of a type */
priv bool names_aggregate(const KAst *home, keel_slice_char name) {
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *d = isl_node_at(home, i);
        if (d->kind != K_AST_TYPE || d->name_first >= d->name_end || !k_symtab_same_name(isl_tok(home, d->name_first), name)) continue;
        for (size_t j = d->first; j < d->name_first; j++) if (isl_word(home, j, "struct") || isl_word(home, j, "union")) return true;
    }
    return false;
}

/* foreach (binder[, binder] : container) and walk (elem, cursor : container)
   (spec §4.7). The detail is the binders' names, the container as written,
   and its keel type when it is a declared symbol (cgen-tool §5.2). */
priv void traversal(Ctx *c, const KAstNode *n, size_t at, bool cursor) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t open = at + 1, close = isl_close_paren(a, open, n->end);
    if (close == SIZE_MAX) return;
    size_t colon = SIZE_MAX, depth = 0;
    size_t comma[2]; size_t commas = 0;
    for (size_t j = open + 1; j < close; j++) {
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[")) depth++;
        else if (isl_punct(a, j, ")") || isl_punct(a, j, "]")) depth--;
        else if (!depth && isl_punct(a, j, ":")) { colon = j; break; }
        else if (!depth && isl_punct(a, j, ",") && commas < 2) comma[commas++] = j;
    }
    if (colon == SIZE_MAX) return;
    size_t binders = commas + 1;
    Range b1 = { open + 1, commas ? comma[0] : colon }, b2 = { commas ? comma[0] + 1 : colon, colon };
    Range box = { colon + 1, close };
    bool literal = false, pointer = false;
    depth = 0;
    for (size_t j = box.first; j < box.end; j++) {       /* the `..` of `v[1..]` is an index's */
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[")) depth++;
        else if (isl_punct(a, j, ")") || isl_punct(a, j, "]")) depth--;
        else if (!depth && isl_punct(a, j, "..")) literal = true;
    }
    for (size_t j = b1.first; j < b1.end; j++) if (isl_punct(a, j, "*")) pointer = true;

    Text d = { .ok = true };
    if (b1.end > b1.first) isl_put(&d, isl_tok(a, b1.end - 1).ptr, isl_tok(a, b1.end - 1).len);
    if (binders > 1 && b2.end > b2.first) { isl_put_str(&d, ", "); isl_put(&d, isl_tok(a, b2.end - 1).ptr, isl_tok(a, b2.end - 1).len); }
    isl_put_str(&d, " : ");
    isl_put_range(&d, a, box.first, box.end);
    const Local *l = box.end == box.first + 1 && isl_ident(a, box.first) ? isl_find_local(c, isl_tok(a, box.first)) : NULL;
    int chain = 0;     /* 1: the chain of names decided (the detail says where), -1: it refused */
    KTraversal tr = { .container = literal ? K_TRAV_RANGE_LITERAL : K_TRAV_UNTYPED };
    keel_slice_char sym = {0}, verbs = {0};
    Text module_verbs = { .ok = true };
    IslChain ch;
    bool typed_local = !literal && l && l->spec.text.len;
    /* the container is any expression this pass types (spec §2.2, `container`) */
    int box_type = literal ? -1 : isl_type_of(c, box);
    const KType *bk = box_type >= 0 ? isl_kt(c, box_type) : NULL;
    if (typed_local || (bk && bk->kind != KT_ARRAY && bk->kind != KT_NONE)) {
        if (typed_local) { isl_put_str(&d, " ("); isl_put(&d, l->spec.text.ptr, l->spec.text.len); }
        /* a `typedef` of an instance is the same type (spec §4.3, rule 15), but its verbs are looked for
           by the name it was declared with, down the chain of names (spec §5.1, rule 3): the detail
           names the module of the verbs after the arrow, and the instance after a `+` */
        if (binders >= (cursor ? 2u : 1u)) {
            static const char *const trav[] = { "Traversable" }, *const cnt[] = { "Countable" },
                                    *const ptr[] = { "IndexPtr" }, *const get[] = { "IndexGet", "IndexPtr" };
            const char *const *protos = cursor ? trav : binders == 1 ? cnt : pointer ? ptr : get;
            size_t np = cursor || binders == 1 || pointer ? 1 : 2;
            chain = typed_local ? chain_of_local(c, l, protos, np, box, &ch)
                  : bk->via ? isl_chain_search(c, bk->via, box_type, protos, np, box, &ch) : 0;
            if (chain > 0) {
                if (typed_local) {
                    isl_put_str(&d, " \xe2\x86\x92 "); isl_put_str(&d, ch.verbs);
                    if (strcmp(ch.verbs, ch.inst)) { isl_put_str(&d, "+"); isl_put_str(&d, ch.inst); }
                }
                verbs = diag_text(ch.verbs);
                sym = diag_text(ch.inst);
                tr.chain = strcmp(ch.verbs, ch.inst) != 0;
            }
        }
        if (typed_local) isl_put_str(&d, ")");
        int t = typed_local ? isl_kt_written(c, l->spec.text) : box_type;
        const KType *k = t >= 0 ? isl_kt(c, t) : NULL;
        const KAst *home = chain > 0 ? ch.home : k ? isl_ast_of(c, k->module) : NULL;
        if (chain <= 0 && k) {
            sym = verbs = diag_text(k->symbol);
            /* the file may never write the instance (see the index, below) */
            if (k->kind == KT_MODIFIER)
                isl_record_seed(c, t, k->symbol, K_CLOSURE_INSTANCE, k->module);
            /* a type that is no instance: its verbs are the functions of the module that declares it */
            if (k->kind == KT_NAMED && k->name.len && (k->module || !c->inst_mode)) {
                isl_put_module_prefix(&module_verbs, home);
                if (module_verbs.ok && module_verbs.n < sizeof module_verbs.s) {
                    verbs = (keel_slice_char){ module_verbs.n, module_verbs.s };
                    tr.chain = true;
                }
            }
        }
        Sig sig = home ? isl_find_verb(home, diag_text(cursor ? "begin" : binders == 1 ? "first" : "length"), 1) : (Sig){0};
        const KType *box_k = box_type >= 0 ? isl_kt(c, box_type) : NULL;
        tr.by_pointer = box_k ? box_k->pointers > 0 : l->pointers > 0;
        tr.is_const = box_k ? box_k->is_const : false;
        tr.by_value = sig.found && sig.n && !sig.p[0].pointer;
        tr.ptr_overloaded = pointer && home && isl_find_verb(home, diag_text("ptr"), 2).overloaded;
        /* an object with no address has nothing for the verbs that take a pointer */
        if (sym.len && (tr.by_pointer || tr.by_value || !box_k || box_k->lvalue)) tr.container = K_TRAV_TYPED;
    }
    isl_emit_traversal(c, cursor ? K_ISLAND_WALK : K_ISLAND_FOREACH, at, &d, tr, sym, verbs);
    /* an element binder by value that is an instance copies it (spec §4.7) */
    if (!pointer && b1.end > b1.first + 1) {
        KLexer lexer;
        TKPpKind pp;
        KSpecifier spec;
        KToken next = {0};
        KToken first = isl_enter(a, b1.first, &lexer, &pp);
        if (parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind == K_SPEC_MODIFIER)
            isl_diag3(c, K_DIAG_BINDER_COPIES_CONTAINER, isl_tok(a, b1.end - 1), isl_tok(a, b1.end - 1), spec.text, none);
    }
    /* the cursor binder has the type `begin` produces (spec §4.7) */
    if (cursor && binders == 2 && b2.end > b2.first + 1) {
        int t = isl_type_of(c, box);
        const KType *k = t >= 0 ? isl_kt(c, t) : NULL;
        /* the `begin` of the module the chain of names stopped at, when it did: a module that
           specializes the verbs may return a cursor of its own (spec §5.1, rule 3) */
        const KAst *home = chain > 0 ? ch.home : k && k->kind == KT_MODIFIER && k->module ? isl_ast_of(c, k->module) : NULL;
        Sig sig = home ? isl_find_verb(home, diag_text("begin"), 1) : (Sig){0};
        int r = sig.found ? isl_ret_type(c, home, sig.fn, t) : -1;
        size_t last = b2.end - 1;
        while (last > b2.first && isl_punct(a, last - 1, "*")) last--;
        int b = last > b2.first ? isl_kt_written(c, isl_range_text(a, (Range){ b2.first, last })) : -1;
        const KType *rk = r >= 0 ? isl_kt(c, r) : NULL, *ck = b >= 0 ? isl_kt(c, b) : NULL;
        bool differ = rk && ck && *rk->symbol && *ck->symbol && strcmp(rk->symbol, ck->symbol) != 0;
        /* a type of this very file has a name and no symbol here */
        if (rk && ck && home == a && !*rk->symbol && rk->kind == KT_NAMED)
            differ = ck->kind != KT_NAMED || (ck->module && isl_ast_of(c, ck->module) != a) || !k_symtab_same_name(rk->name, ck->name);
        /* a cursor the specializing module declares: another name for a type of elsewhere is that type */
        if (chain > 0 && home != (k && k->module ? isl_ast_of(c, k->module) : NULL) && differ) differ = rk->kind == KT_NAMED && names_aggregate(home, rk->name);
        if (differ) {
            Text prod = { .ok = true };
            if (*rk->symbol) isl_put_str(&prod, rk->symbol);
            else isl_put(&prod, rk->name.ptr, rk->name.len);
            isl_diag3(c, K_DIAG_CURSOR_TYPE_MISMATCH, isl_tok(a, b2.first), isl_range_text(a, (Range){ b2.first, last }), isl_keep(c, &prod), none);
        }
    }
    if (!literal) mutations(c, close + 1, statement_end(a, close + 1, n->end), box, cursor ? "walk" : "foreach");
    /* the binder by pointer, and the cursor of `walk`, come from the container
       (spec §4.12, rules 14 and 15); a binder by value is a copy */
    int parent = literal ? -1 : isl_local_of(c, box);
    if (parent >= 0) {
        if (pointer && b1.end > b1.first && c->pending_count < 8)
            c->pending[c->pending_count++] = (__typeof__(c->pending[0])){ isl_tok(a, b1.end - 1), parent, close };
        if (cursor && binders > 1 && b2.end > b2.first && c->pending_count < 8)
            c->pending[c->pending_count++] = (__typeof__(c->pending[0])){ isl_tok(a, b2.end - 1), parent, close };
    }

    Text missing = { .ok = true };
    if (cursor) {
        if (binders < 2) { isl_diag3(c, K_DIAG_WALK_WITHOUT_CURSOR, isl_tok(a, at), isl_range_text(a, b1), none, none); return; }
        if (!literal && !chain && !meets(c, box, "Traversable", &missing))
            isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, isl_tok(a, box.first), isl_range_text(a, box), diag_text("Traversable"),
                  isl_keep(c, &missing));
        return;
    }
    if (binders == 2 && literal)
        isl_diag3(c, K_DIAG_FOREACH_TWO_BINDERS_ON_LITERAL, isl_tok(a, box.first), isl_range_text(a, box), none, none);
    if (binders == 1 && literal && pointer)
        isl_diag3(c, K_DIAG_POINTER_BINDER_ON_RANGE, isl_tok(a, b1.first), isl_range_text(a, b1), none, none);
    if (binders == 2 && !(b2.end == b2.first + 2 && isl_word(a, b2.first, "size_t")))
        isl_diag3(c, K_DIAG_INDEX_NOT_SIZE_T, isl_tok(a, b2.first), isl_range_text(a, b2), none, none);
    if (literal) return;
    int t = isl_type_of(c, box);
    if (t >= 0 && isl_kt(c, t)->kind == KT_ARRAY) return;          /* the core's own traversal (spec §4.2) */
    const char *proto = binders == 1 ? "Countable" : pointer ? "IndexPtr" : "IndexGet";
    if (!chain && !meets(c, box, proto, &missing)) {
        Text other = { .ok = true };
        if (binders == 2 && !pointer && meets(c, box, "IndexPtr", &other)) return;
        isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, isl_tok(a, box.first), isl_range_text(a, box), diag_text(proto),
              isl_keep(c, &missing));
    }
}

/* The tags declaration `name` in `where` (spec §4.9). */
priv bool isl_tags_decl(const KAst *where, keel_slice_char name, KTagsDecl *out) {
    for (size_t i = 0; i < where->nodes.len; i++) {
        const KAstNode *n = isl_node_at(where, i);
        if (n->kind != K_AST_TAGS || !k_symtab_same_name(isl_tok(where, n->name_first), name)) continue;
        size_t kw = n->first;
        while (kw < n->name_first && !isl_word(where, kw, "tags")) kw++;
        KToken t = isl_tok(where, kw);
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

/* The set a `match` operand's labels come from (spec §4.9): its declared type
   when that is a set, or else the set its module's `tag` returns — for an
   instance, the argument written for the module's `tags` parameter. */
priv int match_set(Ctx *c, Range op, const KAst **where, keel_slice_char *set) {
    int t = isl_type_of(c, op);
    if (t < 0) return -1;
    const KType *k = isl_kt(c, t);
    const KAst *own = k->module && k->module->ast ? k->module->ast : c->ast;
    if (k->kind == KT_NAMED) {
        const KSymbol *s = names_resolve(c->ast->symbols, k->name);
        if (s && s->kind == K_SYM_TAGS) { *where = own; *set = k->name; return 1; }
        /* written qualified (`corot.Status`): the set is declared by the type's own module */
        KTagsDecl probe;
        if (k->module && k->module->ast && isl_tags_decl(k->module->ast, k->name, &probe)) {
            *where = k->module->ast; *set = k->name; return 1;
        }
    }
    if (k->kind != KT_MODIFIER && k->kind != KT_NAMED) return -1;
    Sig sig = isl_find_verb(own, diag_text("tag"), 1);
    if (!sig.found || (!sig.p[0].is_array && !k_symtab_same_name(sig.p[0].base, k->name))) return 0;
    size_t s = sig.fn->first;
    while (s < sig.fn->name_first && (isl_word(own, s, "pub") || isl_word(own, s, "priv") || isl_word(own, s, "inline")))
        s++;
    if (s >= sig.fn->name_first || !isl_ident(own, s)) return -1;
    keel_slice_char ret = isl_tok(own, s);
    if (k->kind == KT_MODIFIER) {
        const KAstNode *m = isl_module_node(own);
        int idx = 0;
        for (size_t j = m->dim_first; j < m->dim_end; j++) if (isl_ident(own, j)) idx++;
        for (size_t j = m->tags_first; j < m->tags_end; j++) {
            if (!isl_ident(own, j)) continue;
            if (k_symtab_same_name(isl_tok(own, j), ret) && idx < k->argc) {
                const KType *arg = isl_kt(c, k->arg[idx]);
                *where = arg->module && arg->module->ast ? arg->module->ast : c->ast;
                *set = arg->name;
                return 1;
            }
            idx++;
        }
    }
    for (size_t i = 0; i < own->nodes.len; i++)
        if (isl_node_at(own, i)->kind == K_AST_TAGS && k_symtab_same_name(isl_tok(own, isl_node_at(own, i)->name_first), ret)) {
            *where = own; *set = ret; return 1;
        }
    return 2;                                       /* `tag` returns no set */
}

/* match (operand) { LABEL: … } (spec §4.9). */
priv void match_island(Ctx *c, const KAstNode *n, size_t at, size_t close) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    Range op = { at + 2, close };
    size_t body = close + 1, depth = 0, end = SIZE_MAX;
    for (size_t j = body; j < n->end; j++) {
        if (isl_punct(a, j, "{")) depth++;
        else if (isl_punct(a, j, "}") && --depth == 0) { end = j; break; }
    }
    if (end == SIZE_MAX) return;
    size_t labels[K_TAGS_MAX_ITEMS * 2], count = 0;
    depth = 0;
    for (size_t j = body + 1; j < end; j++) {
        if (isl_punct(a, j, "{") || isl_punct(a, j, "(") || isl_punct(a, j, "[")) depth++;
        else if (isl_punct(a, j, "}") || isl_punct(a, j, ")") || isl_punct(a, j, "]")) depth--;
        else if (!depth && isl_ident(a, j) && isl_punct(a, j + 1, ":") &&
                 (isl_punct(a, j - 1, "{") || isl_punct(a, j - 1, ";") || isl_punct(a, j - 1, "}") || isl_punct(a, j - 1, ":")) &&
                 count < sizeof labels / sizeof *labels)
            labels[count++] = j;
    }
    Text d = { .ok = true };
    isl_put_range(&d, a, op.first, op.end);
    const Local *l = op.end == op.first + 1 && isl_ident(a, op.first) ? isl_find_local(c, isl_tok(a, op.first)) : NULL;
    if (l && l->spec.text.len) { isl_put_str(&d, " ("); isl_put(&d, l->spec.text.ptr, l->spec.text.len); isl_put_str(&d, ")"); }
    isl_put_str(&d, ":");
    for (size_t k = 0; k < count; k++) { isl_put_str(&d, " "); isl_put(&d, isl_tok(a, labels[k]).ptr, isl_tok(a, labels[k]).len); }
    isl_emit(c, K_ISLAND_MATCH, at, &d);

    const KAst *where = NULL;
    keel_slice_char set = {0};
    int found = match_set(c, op, &where, &set);
    if (found == 0) {
        isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, isl_tok(a, op.first), isl_range_text(a, op), diag_text("Taggable"), diag_text("tag"));
        return;
    }
    if (found == 2) { isl_diag3(c, K_DIAG_MATCH_WITHOUT_TAGS, isl_tok(a, op.first), isl_range_text(a, op), none, none); return; }
    KTagsDecl tags_;
    if (found != 1 || !isl_tags_decl(where, set, &tags_)) return;
    for (size_t k = 0; k < count; k++) {
        bool in = false;
        for (size_t m = 0; m < tags_.item_count; m++) if (k_symtab_same_name(isl_tok(a, labels[k]), tags_.items[m])) in = true;
        if (!in) isl_diag3(c, isl_tag_of_some_set(a, isl_tok(a, labels[k])) ? K_DIAG_TAG_FROM_OTHER_SET : K_DIAG_TAG_NOT_IN_SET,
                       isl_tok(a, labels[k]), isl_tok(a, labels[k]), set, none);
        for (size_t m = 0; m < k; m++)
            if (k_symtab_same_name(isl_tok(a, labels[k]), isl_tok(a, labels[m])))
                isl_diag3(c, K_DIAG_DUPLICATE_TAG, isl_tok(a, labels[k]), isl_tok(a, labels[k]), set, none);
    }
    for (size_t m = 0; m < tags_.item_count; m++) {
        bool labelled = false;
        for (size_t k = 0; k < count; k++) if (k_symtab_same_name(isl_tok(a, labels[k]), tags_.items[m])) labelled = true;
        if (!labelled) isl_diag3(c, K_DIAG_TAG_WITHOUT_LABEL, isl_tok(a, at), tags_.items[m], set, none);
    }
}

/* ---- parallel, win, fail (stage 4e) ----------------------------------- */

priv bool inside_parallel(const Ctx *c, size_t i) { return c->par_close && i > c->par_open && i < c->par_close; }

/* the ranges a `;` at depth 0 splits [first, end) into, up to `cap` */
priv size_t split_semis(const KAst *a, size_t first, size_t end, Range *out, size_t cap) {
    size_t n = 0, depth = 0, st = first;
    for (size_t j = first; j <= end; j++) {
        if (j < end && (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{"))) depth++;
        else if (j < end && (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}"))) depth--;
        else if (j == end || (!depth && isl_punct(a, j, ";"))) {
            if (n < cap) out[n] = (Range){ st, j };
            n++;
            st = j + 1;
        }
    }
    return n;
}

priv size_t colon_in(const KAst *a, Range r) {
    for (size_t j = r.first, depth = 0; j < r.end; j++) {
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[")) depth++;
        else if (isl_punct(a, j, ")") || isl_punct(a, j, "]")) depth--;
        else if (!depth && isl_punct(a, j, ":")) return j;
    }
    return SIZE_MAX;
}

/* parallel NAME POLICY (w : 0..k; part : x [; (captures)]) { body } (spec §4.8).
   The detail is the name, the policy, the binders and the container as
   written, the container's keel type, the captures, and the `partition` the
   distribution calls (cgen-tool §5.2). The body's tokens are walked as usual:
   this only records where it is, for `win`, `fail`, `return` and the captures. */
priv void parallel_island(Ctx *c, const KAstNode *n, size_t at) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    if (!isl_ident(a, at + 1) || isl_punct(a, at + 2, "(") || isl_word(a, at + 1, "ALL") || isl_word(a, at + 1, "ANY")) {
        isl_diag3(c, K_DIAG_UNNAMED_PARALLEL, isl_tok(a, at), none, none, none);
        return;
    }
    KToken name = isl_tok(a, at + 1);
    size_t open = at + 2;
    while (open < n->end && open < at + 6 && !isl_punct(a, open, "(")) open++;
    if (!isl_punct(a, open, "(")) return;
    Range policy = { at + 2, open };
    size_t close = isl_close_paren(a, open, n->end);
    if (close == SIZE_MAX || !isl_punct(a, close + 1, "{")) return;
    size_t body = close + 1, end = SIZE_MAX;
    for (size_t j = body, depth = 0; j < n->end; j++) {
        if (isl_punct(a, j, "{")) depth++;
        else if (isl_punct(a, j, "}") && --depth == 0) { end = j; break; }
    }
    if (end == SIZE_MAX) return;
    Range part[3];
    size_t parts = split_semis(a, open + 1, close, part, 3);
    if (parts < 2) return;
    size_t c1 = colon_in(a, part[0]), c2 = colon_in(a, part[1]);
    if (c1 == SIZE_MAX || c2 == SIZE_MAX || c1 == part[0].first || c2 == part[1].first) return;
    Range workers = { c1 + 1, part[0].end }, box = { c2 + 1, part[1].end };
    Range binder = { part[1].first, c2 };
    Range capture = { 0, 0 };
    if (parts > 2 && isl_punct(a, part[2].first, "(") && part[2].end > part[2].first &&
        isl_punct(a, part[2].end - 1, ")"))
        capture = (Range){ part[2].first + 1, part[2].end - 1 };

    Text d = { .ok = true };
    isl_put(&d, name.ptr, name.len);
    isl_put_str(&d, " ");
    isl_put_range(&d, a, policy.first, policy.end);
    isl_put_str(&d, " (");
    isl_put(&d, isl_tok(a, c1 - 1).ptr, isl_tok(a, c1 - 1).len);
    isl_put_str(&d, " : ");
    isl_put_range(&d, a, workers.first, workers.end);
    isl_put_str(&d, "; ");
    isl_put(&d, isl_tok(a, c2 - 1).ptr, isl_tok(a, c2 - 1).len);
    isl_put_str(&d, " : ");
    isl_put_range(&d, a, box.first, box.end);
    const Local *l = box.end == box.first + 1 && isl_ident(a, box.first) ? isl_find_local(c, isl_tok(a, box.first)) : NULL;
    if (l && l->spec.text.len) { isl_put_str(&d, " ("); isl_put(&d, l->spec.text.ptr, l->spec.text.len); isl_put_str(&d, ")"); }
    if (capture.end > capture.first) { isl_put_str(&d, "; ("); isl_put_range(&d, a, capture.first, capture.end); isl_put_str(&d, ")"); }
    isl_put_str(&d, ")");

    isl_resolution_begin(c);
    int t = isl_type_of(c, box);
    const KType *k = t >= 0 ? isl_kt(c, t) : NULL;
    if (k && k->kind == KT_MODIFIER && k->module && isl_ast_of(c, k->module)) {
        const KAst *home = isl_ast_of(c, k->module);
        Text sym = { .ok = true };
        bool adapt = false;
        if (isl_container_verb(k, home, diag_text("partition"), 3, &sym, &adapt)) {
            isl_put_str(&d, " \xe2\x86\x92 ");
            isl_put(&d, sym.s, sym.n);
            /* the binder's written type against the product of `partition` (§4.8,
               item 5): a `byref` product comes by pointer, so the stars go */
            Sig sig = isl_find_verb(home, diag_text("partition"), 3);
            /* emit/core.k's parallel lowering always holds the container in a pointer
               temp (it must survive the `#pragma omp` block), regardless of how
               the container itself was declared: `adapt` above answers a
               different question (the box's own written form). Marking whether
               `partition`'s own first parameter wants that pointer, or the value
               it points to, is unconditional — not folded into `adapt` — so the
               lowering always finds it, byref module or not. */
            isl_put_str(&d, sig.found && sig.n && sig.p[0].pointer ? " &1" : " &0");
            int r = sig.found ? isl_ret_type(c, home, sig.fn, t) : -1;
            size_t last = binder.end - 1;
            while (last > binder.first && isl_punct(a, last - 1, "*")) last--;
            int b = last > binder.first ? isl_kt_written(c, isl_range_text(a, (Range){ binder.first, last })) : -1;
            if (r >= 0 && b >= 0 && *isl_kt(c, r)->symbol && *isl_kt(c, b)->symbol &&
                strcmp(isl_kt(c, r)->symbol, isl_kt(c, b)->symbol) != 0)
            {
                Text prod = { .ok = true };
                isl_put_str(&prod, isl_kt(c, r)->symbol);
                isl_diag3(c, K_DIAG_PARTITION_TYPE_MISMATCH, isl_tok(a, binder.first),
                      isl_range_text(a, (Range){ binder.first, last }), isl_range_text(a, box), isl_keep(c, &prod));
            }
        }
    }
    Text missing = { .ok = true };
    if (!meets(c, box, "Partitionable", &missing))
        isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, isl_tok(a, box.first), isl_range_text(a, box), diag_text("Partitionable"),
              isl_keep(c, &missing));
    isl_resolution_end(c);
    isl_emit(c, K_ISLAND_PARALLEL, at, &d);
    mutations(c, body, end, box, "parallel");
    {
        int parent = isl_local_of(c, box);
        if (parent >= 0 && c->pending_count < 8)
            c->pending[c->pending_count++] = (__typeof__(c->pending[0])){ isl_tok(a, c2 - 1), parent, close };
    }

    /* the count of workers and the policy are constants (§4.8) */
    size_t dots = SIZE_MAX;
    for (size_t j = workers.first; j < workers.end; j++) if (isl_punct(a, j, "..")) dots = j;
    long v;
    if (dots != SIZE_MAX && !isl_decimal_of(c, (Range){ dots + 1, workers.end }, &v))
        isl_diag3(c, K_DIAG_NONCONSTANT_PARALLEL, isl_tok(a, dots + 1), isl_range_text(a, (Range){ dots + 1, workers.end }), none, none);
    bool qualified = policy.end == policy.first + 3 && isl_punct(a, policy.first + 1, ".");
    if (!isl_word(a, policy.first, "ALL") && !isl_word(a, policy.first, "ANY") && !qualified && !isl_decimal_of(c, policy, &v))
        isl_diag3(c, K_DIAG_NONCONSTANT_PARALLEL, isl_tok(a, policy.first), isl_range_text(a, policy), none, none);

    /* the name declares a `parallel.control` in the enclosing scope (§4.8), which
       the queries of keel.parallel read when that module is imported */
    const KModule *pm = isl_module_by_name(a->symbols, "keel.parallel");
    if (pm && !c->quiet) {
        Text ty = { .ok = true };
        keel_slice_char alias = isl_alias_of(a->symbols, pm);
        isl_put(&ty, alias.ptr, alias.len);
        isl_put_str(&ty, ".control");
        keel_slice_char text = isl_keep(c, &ty);
        KLexer lexer;
        TKPpKind pp;
        KSpecifier spec;
        KToken next = {0};
        KToken first = isl_enter_text(text, &lexer, &pp);
        if (parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE)
            isl_add_local(c, (Local){ .name = name, .spec = spec, .decl_at = at + 1 });
    }
    for (size_t k2 = 0; k2 < c->par_count; k2++)
        if (k_symtab_same_name(c->par_names[k2], name))
            isl_diag3(c, K_DIAG_DUPLICATE_PARALLEL_NAME, name, name, none, none);
    if (c->par_count < sizeof c->par_names / sizeof *c->par_names) c->par_names[c->par_count++] = name;
    if (inside_parallel(c, at)) {
        isl_diag3(c, K_DIAG_NESTED_PARALLEL, isl_tok(a, at), name, c->par_name, none);
        return;
    }
    c->par_open = body;
    c->par_close = end;
    c->par_name = name;
    c->cap_first = capture.first;
    c->cap_end = capture.end;
}

/* win; fail; return; and a write to a capture, in or out of a worker body */
priv bool worker_flow(Ctx *c, size_t i) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    bool inside = inside_parallel(c, i);
    if ((isl_word(a, i, "win") || isl_word(a, i, "fail")) && isl_punct(a, i + 1, ";")) {
        if (!inside) {
            isl_diag3(c, K_DIAG_FLOW_VERB_OUTSIDE_PARALLEL, isl_tok(a, i), isl_tok(a, i), none, none);
            return true;
        }
        Text d = { .ok = true };
        isl_put(&d, isl_tok(a, i).ptr, isl_tok(a, i).len);
        isl_put_str(&d, " \xe2\x86\x92 ");
        isl_put(&d, c->par_name.ptr, c->par_name.len);
        isl_emit(c, K_ISLAND_WORKER_EXIT, i, &d);
        return true;
    }
    if (!inside) return false;
    bool write = isl_assignment_op(a, i + 1) || (i > 0 && (isl_punct(a, i - 1, "++") || isl_punct(a, i - 1, "--")));
    bool through = i > 0 && isl_punct(a, i - 1, "*") && !isl_after_operand(a, i - 1);   /* `*out = v` writes the target */
    if (!write || through) return false;
    for (size_t j = c->cap_first; j < c->cap_end; j++) {
        if (!isl_ident(a, j) || !k_symtab_same_name(isl_tok(a, j), isl_tok(a, i))) continue;
        const Local *l = isl_find_local(c, isl_tok(a, i));
        if (l && l->spec.kind == K_SPEC_MODIFIER && l->pointers == 0) return false;   /* a byref instance */
        isl_diag3(c, K_DIAG_CAPTURED_WRITE, isl_tok(a, i), isl_tok(a, i), c->par_name, none);
        return false;
    }
    return false;
}

/* `extent struct NAME [count, cap]... { fields }` in [n->first, n->end) of `home` (spec §4.11) */
priv bool extent_scan(const KAst *home, const KAstNode *n, Extent *e) {
    memset(e, 0, sizeof *e);
    e->home = home;
    size_t j = n->first;
    while (j < n->end && (isl_word(home, j, "pub") || isl_word(home, j, "priv"))) j++;
    if (!isl_word(home, j, "extent") || !isl_word(home, j + 1, "struct") || !isl_ident(home, j + 2)) return false;
    e->at = j;
    e->name = isl_tok(home, j + 2);
    j += 3;
    while (isl_punct(home, j, "[") && e->groups < 8) {
        size_t cl = isl_close_bracket(home, j, n->end);
        if (cl == SIZE_MAX || cl != j + 4 || !isl_punct(home, j + 2, ",")) return false;
        e->count[e->groups] = j + 1;
        e->cap[e->groups++] = j + 3;
        j = cl + 1;
    }
    if (!isl_punct(home, j, "{")) return false;
    size_t close = j, depth = 0;
    for (; close < n->end; close++) {
        if (isl_punct(home, close, "{")) depth++;
        else if (isl_punct(home, close, "}") && --depth == 0) break;
    }
    for (size_t f = j + 1; f < close; ) {
        size_t end = f;
        depth = 0;
        while (end < close && !(depth == 0 && isl_punct(home, end, ";"))) {
            if (isl_punct(home, end, "(") || isl_punct(home, end, "[") || isl_punct(home, end, "{")) depth++;
            else if (isl_punct(home, end, ")") || isl_punct(home, end, "]") || isl_punct(home, end, "}")) depth--;
            end++;
        }
        bool column = isl_word(home, f, "array");
        /* each declarator: the last name before a ',' or a '[' at depth 0 */
        size_t name = SIZE_MAX, dims = SIZE_MAX;
        depth = 0;
        for (size_t k = f; k <= end; k++) {
            bool stop = k == end || (!depth && isl_punct(home, k, ","));
            if (!stop) {
                if (isl_punct(home, k, "[") && !depth && dims == SIZE_MAX) dims = k;
                if (isl_punct(home, k, "(") || isl_punct(home, k, "[") || isl_punct(home, k, "{")) depth++;
                else if (isl_punct(home, k, ")") || isl_punct(home, k, "]") || isl_punct(home, k, "}")) depth--;
                else if (!depth && dims == SIZE_MAX && isl_ident(home, k)) name = k;
                continue;
            }
            if (name != SIZE_MAX) {
                if (e->fields < 32) e->field[e->fields++] = isl_tok(home, name);
                if (column && e->columns < K_EXTENT_MAX) {
                    e->col[e->columns] = name;
                    e->embedded[e->columns] = dims != SIZE_MAX;
                    if (dims != SIZE_MAX)
                        e->dims[e->columns] = isl_range_text(home, (Range){ dims, k });
                    e->columns++;
                }
            }
            name = dims = SIZE_MAX;
        }
        f = end + 1;
    }
    return true;
}

priv bool extent_field(const Extent *e, keel_slice_char name) {
    for (size_t k = 0; k < e->fields; k++) if (k_symtab_same_name(e->field[k], name)) return true;
    return false;
}

/* the extent declared as `name` in `home`, if it is one */
priv const KAstNode *extent_named(const KAst *home, keel_slice_char name, Extent *e) {
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *n = isl_node_at(home, i);
        if (n->kind == K_AST_TYPE && k_symtab_same_name(isl_tok(home, n->name_first), name))
            return extent_scan(home, n, e) ? n : NULL;
    }
    return NULL;
}

/* the declaration: its groups, its columns and their checks */
priv void isl_extent_island(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    Extent e;
    if (!extent_scan(a, n, &e)) return;
    bool any_embedded = false, any_pointer = false;
    for (size_t k = 0; k < e.columns; k++) {
        if (e.embedded[k]) any_embedded = true;
        else any_pointer = true;
    }
    Text d = { .ok = true };
    isl_put(&d, e.name.ptr, e.name.len);
    for (size_t g = 0; g < e.groups; g++) {
        isl_put_str(&d, " [");
        isl_put(&d, isl_tok(a, e.count[g]).ptr, isl_tok(a, e.count[g]).len);
        isl_put_str(&d, ", ");
        isl_put(&d, isl_tok(a, e.cap[g]).ptr, isl_tok(a, e.cap[g]).len);
        isl_put_str(&d, "]");
    }
    isl_put_str(&d, any_embedded ? " embedded:" : " pointer:");
    for (size_t k = 0; k < e.columns; k++) { isl_put_str(&d, " "); isl_put(&d, isl_tok(a, e.col[k]).ptr, isl_tok(a, e.col[k]).len); }
    isl_emit(c, K_ISLAND_EXTENT, e.at, &d);

    bool field_cap = false;
    for (size_t g = 0; g < e.groups; g++) {
        KToken count = isl_tok(a, e.count[g]), cap = isl_tok(a, e.cap[g]);
        if (!extent_field(&e, count)) isl_diag3(c, K_DIAG_EXTENT_COUNT_NOT_FIELD, count, count, e.name, none);
        long v;
        if (extent_field(&e, cap)) field_cap = true;
        else if (!isl_decimal_of_token(c, cap, &v)) isl_diag3(c, K_DIAG_EXTENT_UNKNOWN_CAPACITY, cap, cap, e.name, none);
    }
    if (!e.columns) { isl_diag3(c, K_DIAG_EXTENT_WITHOUT_COLUMN, isl_tok(a, e.at), e.name, none, none); return; }
    if (any_embedded && any_pointer) isl_diag3(c, K_DIAG_EXTENT_MIXED_COLUMNS, isl_tok(a, e.at), e.name, none, none);
    Text caps = { .ok = true };
    isl_put_str(&caps, "[");
    for (size_t g = 0; g < e.groups; g++) {
        if (g) isl_put_str(&caps, ", ");
        isl_put(&caps, isl_tok(a, e.cap[g]).ptr, isl_tok(a, e.cap[g]).len);
    }
    isl_put_str(&caps, "]");
    for (size_t k = 0; k < e.columns; k++) {
        if (!e.embedded[k]) continue;
        KToken col = isl_tok(a, e.col[k]);
        if (field_cap) {
            for (size_t g = 0; g < e.groups; g++)
                if (extent_field(&e, isl_tok(a, e.cap[g]))) {
                    isl_diag3(c, K_DIAG_EXTENT_EMBEDDED_FIELD_CAPACITY, col, col, isl_tok(a, e.cap[g]), none);
                    break;
                }
            continue;
        }
        /* the dimensions, one per group and named as its capacity */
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
                if (g >= e.groups || tokens != 1 || !k_symtab_same_name(only, isl_tok(a, e.cap[g]))) same = false;
                g++;
                tokens = 0;
                continue;
            }
            if (depth >= 1) { tokens++; only = t; }
        }
        if (!same || g != e.groups)
            isl_diag3(c, K_DIAG_EXTENT_DIMENSION_MISMATCH, col, col, e.dims[k], isl_keep(c, &caps));
    }
}

/* `P.col[i, ...]` or `P->col[...]`, with `col` a column of an extent: the
   path [i, open) ends in `. col` or `-> col` (spec §4.11). Returns the token
   after the brackets, or 0 when the path is not a column. */
priv size_t isl_column_access(Ctx *c, size_t i, size_t open, bool *any) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    if (open < i + 3 || !isl_ident(a, open - 1) || !(isl_punct(a, open - 2, ".") || isl_punct(a, open - 2, "->"))) return 0;
    int t = isl_type_of(c, (Range){ i, open - 2 });
    if (t < 0) return 0;
    const KType *k = isl_kt(c, t);
    if (k->kind != KT_NAMED || !*k->symbol) return 0;
    const KAst *home = isl_ast_of(c, k->module);
    Extent e;
    const KAstNode *extent_ = home ? extent_named(home, k->name, &e) : NULL;
    if (!extent_) return 0;
    size_t which = SIZE_MAX;
    for (size_t m = 0; m < e.columns; m++) if (k_symtab_same_name(isl_tok(home, e.col[m]), isl_tok(a, open - 1))) which = m;
    if (which == SIZE_MAX) return 0;
    size_t close = isl_close_bracket(a, open, a->tokens.len);
    if (close == SIZE_MAX) return 0;
    Range idx[8];
    size_t indices = 0, st = open + 1, depth = 0;
    for (size_t m = open + 1; m <= close; m++) {
        if (m < close && (isl_punct(a, m, "(") || isl_punct(a, m, "[") || isl_punct(a, m, "{"))) depth++;
        else if (m < close && (isl_punct(a, m, ")") || isl_punct(a, m, "]") || isl_punct(a, m, "}"))) depth--;
        else if (m == close || (!depth && isl_punct(a, m, ","))) {
            if (indices < 8) idx[indices] = (Range){ st, m };
            indices++;
            st = m + 1;
        }
    }
    keel_slice_char path = { (size_t)(isl_tok(a, open - 1).ptr + isl_tok(a, open - 1).len - isl_tok(a, i).ptr), isl_tok(a, i).ptr };
    Text d = { .ok = true };
    isl_put(&d, path.ptr, path.len);
    isl_put_str(&d, " rank ");
    isl_put_uint(&d, indices);
    isl_put_str(&d, " \xe2\x86\x92 ");
    if (c->inst_mode && !c->proto_mode && home == a && isl_names_instance(home, extent_)) {
        isl_put_str(&d, c->inst_types[0].symbol);
        isl_put_str(&d, "_");
        isl_put(&d, e.name.ptr, e.name.len);
    } else {
        isl_put_str(&d, k->symbol);
    }
    isl_put_str(&d, "_");
    isl_put(&d, isl_tok(a, open - 1).ptr, isl_tok(a, open - 1).len);
    isl_put_str(&d, "_ptr");
    if (isl_punct(a, open - 2, ".")) isl_put_str(&d, " &1");
    *any = isl_emit(c, K_ISLAND_COLUMN, i, &d) || *any;
    if (indices != e.groups) {
        Text r = { .ok = true }, w = { .ok = true };
        isl_put_uint(&r, e.groups);
        isl_put_uint(&w, indices);
        isl_diag3(c, K_DIAG_EXTENT_INDEX_ARITY, isl_tok(a, i), path, isl_keep(c, &r), isl_keep(c, &w));
        return close + 1;
    }
    for (size_t g = 0; g < indices && g < 8; g++) {
        long v, cap;
        if (isl_decimal_of(c, idx[g], &v) && isl_decimal_of_token(c, isl_tok(home, e.cap[g]), &cap) && v >= cap)
            isl_diag3(c, K_DIAG_EXTENT_INDEX_ABOVE_CAPACITY, isl_tok(a, idx[g].first), isl_range_text(a, idx[g]),
                  isl_tok(home, e.cap[g]), none);
    }
    return close + 1;
}

/* `f(x)->col[i]` or `f(x).col[i]`: a column reached through a call, where `col`
   is a column of an extent of the file (spec §4.11) */
priv void column_through_call(Ctx *c, const KAstNode *n, size_t i) {
    KAst *a = c->ast;
    if (!isl_punct(a, i, ")") || !(isl_punct(a, i + 1, ".") || isl_punct(a, i + 1, "->")) || !isl_ident(a, i + 2) ||
        !isl_punct(a, i + 3, "["))
        return;
    for (size_t m = 0; m < a->nodes.len; m++) {
        const KAstNode *t = isl_node_at(a, m);
        Extent e;
        if (t->kind != K_AST_TYPE || !extent_scan(a, t, &e)) continue;
        for (size_t k = 0; k < e.columns; k++)
            if (k_symtab_same_name(isl_tok(a, e.col[k]), isl_tok(a, i + 2))) {
                size_t start = i, depth = 0;
                while (start > n->first) {
                    if (isl_punct(a, start, ")")) depth++;
                    else if (isl_punct(a, start, "(") && --depth == 0) break;
                    start--;
                }
                if (start > n->first && isl_ident(a, start - 1)) start--;
                keel_slice_char path = { (size_t)(isl_tok(a, i + 2).ptr + isl_tok(a, i + 2).len - isl_tok(a, start).ptr),
                                         isl_tok(a, start).ptr };
                isl_diag3(c, K_DIAG_EXTENT_PATH_WITH_CALL, isl_tok(a, start), path, (keel_slice_char){0}, (keel_slice_char){0});
                return;
            }
    }
}

/* ---- the else of a result (stage 4g) ----------------------------------- */

/* `T x = e else …;` and `x = e else …;` (spec §4.10). The `else` of an `if`
   follows a statement, so a ';' or a '}' stands before it; the `else` of a
   result follows an expression. The detail is the target, its keel type, the
   form, and the verbs the test calls: `failed`, and `win` for a default
   (cgen-tool §5.2). */
priv void else_island(Ctx *c, const KAstNode *n, size_t at) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t s = at, depth = 0;
    while (s > n->first) {
        size_t j = s - 1;
        if (isl_punct(a, j, ")") || isl_punct(a, j, "]")) depth++;
        else if (isl_punct(a, j, "(") || isl_punct(a, j, "[")) { if (!depth) break; depth--; }
        else if (!depth && (isl_punct(a, j, ";") || isl_punct(a, j, "{") || isl_punct(a, j, "}"))) break;
        s = j;
    }
    size_t eq = SIZE_MAX, commas = 0;
    depth = 0;
    for (size_t j = s; j < at; j++) {
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{")) depth++;
        else if (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}")) depth--;
        else if (!depth && isl_punct(a, j, "=") && eq == SIZE_MAX) eq = j;
        else if (!depth && isl_punct(a, j, ",")) commas++;
    }
    KLexer lexer;
    TKPpKind pp;
    KSpecifier spec;
    KToken next = {0};
    size_t head = s;
    while (head < at && (isl_word(a, head, "const") || isl_word(a, head, "volatile") || isl_word(a, head, "static") ||
                         isl_word(a, head, "register")))
        head++;
    KToken first = isl_enter(a, head, &lexer, &pp);
    bool decl_ = parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE;
    if (decl_ && !(spec.kind == K_SPEC_NAMED_TYPE && names_primitive(spec.type_name))) {
        if (commas) { isl_diag3(c, K_DIAG_ELSE_MULTIPLE_DECLARATORS, isl_tok(a, at), none, none, none); return; }
        if (eq == SIZE_MAX) { isl_diag3(c, K_DIAG_ELSE_WITHOUT_INITIALIZER, isl_tok(a, at), none, none, none); return; }
    } else if (eq == SIZE_MAX) {
        isl_diag3(c, K_DIAG_ELSE_WITHOUT_INITIALIZER, isl_tok(a, at), none, none, none);
        return;
    } else if (eq != s + 1 || !isl_ident(a, s)) {
        /* a C declaration — two names before the '=' — takes no `else`: its type
           is not keel's to test; anything else is a target that is not a name */
        bool c_decl = eq >= s + 2 && (isl_ident(a, s) || token_is_c_word(isl_tok(a, s))) && isl_ident(a, eq - 1) &&
                      (isl_ident(a, eq - 2) || token_is_c_word(isl_tok(a, eq - 2)) ||
                                                            isl_punct(a, eq - 2, "*"));
        for (size_t j = s; c_decl && j < eq; j++)
            if (isl_punct(a, j, ".") || isl_punct(a, j, "->") || isl_punct(a, j, "[") || isl_punct(a, j, "(")) c_decl = false;
        if (c_decl) isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, isl_tok(a, eq - 1), isl_range_text(a, (Range){ head, eq - 1 }),
                          diag_text("Failable"), diag_text("failed"));
        else isl_diag3(c, K_DIAG_ELSE_ON_COMPLEX_TARGET, isl_tok(a, s), isl_range_text(a, (Range){ s, eq }), none, none);
        return;
    }
    if (!isl_ident(a, eq - 1)) return;
    Range target = { eq - 1, eq };
    const Local *l = isl_find_local(c, isl_tok(a, eq - 1));
    if (!decl_ && (!l || !l->spec.text.len)) {
        isl_diag3(c, K_DIAG_ELSE_ON_COMPLEX_TARGET, isl_tok(a, s), isl_range_text(a, target), none, none);
        return;
    }
    bool exit = isl_punct(a, at + 1, "{") || isl_word(a, at + 1, "return") || isl_word(a, at + 1, "break") ||
                isl_word(a, at + 1, "continue") || isl_word(a, at + 1, "goto");

    Text d = { .ok = true };
    isl_put(&d, isl_tok(a, eq - 1).ptr, isl_tok(a, eq - 1).len);
    if (l && l->spec.text.len) { isl_put_str(&d, " ("); isl_put(&d, l->spec.text.ptr, l->spec.text.len); isl_put_str(&d, ")"); }
    isl_put_str(&d, exit ? " exit" : " default");
    Text missing = { .ok = true };
    isl_resolution_begin(c);
    int t = isl_type_of(c, target);
    const KType *k = t >= 0 ? isl_kt(c, t) : NULL;
    if (!meets(c, target, "Failable", &missing))
        isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, isl_tok(a, eq - 1), isl_range_text(a, target), diag_text("Failable"),
              isl_keep(c, &missing));
    else if (!exit && (missing = (Text){ .ok = true }, !meets(c, target, "Winnable", &missing)))
        isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, isl_tok(a, eq - 1), isl_range_text(a, target), diag_text("Winnable"),
              isl_keep(c, &missing));
    else if (k && (k->kind == KT_MODIFIER || k->kind == KT_NAMED) && k->module && isl_ast_of(c, k->module)) {
        const KAst *home = isl_ast_of(c, k->module);
        Text sym = { .ok = true };
        bool adapt = false, win_adapt = false;
        if (isl_container_verb(k, home, diag_text("failed"), 1, &sym, &adapt) &&
            (exit || (isl_put_str(&sym, " "), isl_container_verb(k, home, diag_text("win"), 2, &sym, &win_adapt)))) {
            isl_put_str(&d, " \xe2\x86\x92 ");
            isl_put(&d, sym.s, sym.n);
            if (win_adapt) isl_put_str(&d, " &1");
        }
    }
    isl_resolution_end(c);
    isl_emit(c, K_ISLAND_ELSE, at, &d);
}

priv size_t inst_spec_end(Ctx *c, size_t i) { return inst_arg_end(c, i, 0); }

priv size_t inst_arg_end(Ctx *c, size_t i, int depth) {
    const KAst *a = c->ast;
    if (depth > 4 || !isl_ident(a, i)) return 0;
    KToken t = isl_tok(a, i);
    if (isl_is_modifier(a, t)) return i + 1;
    if (depth > 0 && (isl_binder(a, t) || names_primitive(t))) return i + 1;
    const KSymbol *s = names_resolve(a->symbols, t);
    if (depth > 0 && s && (s->kind == K_SYM_TYPE || s->kind == K_SYM_TAGS)) return i + 1;
    if (isl_punct(a, i + 1, ".") && isl_ident(a, i + 2)) {
        size_t qlen = 0;
        const KModule *m = isl_module_alias_at(a->symbols, a, i, &qlen);
        size_t member = i + qlen + 1;
        if (m && isl_ident(a, member)) {
            for (size_t k = 0; k < m->symbol_count; k++)
                if (m->symbols[k].kind == K_SYM_MODIFIER && k_symtab_same_name(m->symbols[k].name, isl_tok(a, member)))
                    return depth > 0 || !isl_punct(a, member + 1, "(") ? member + 1 : 0;
        }
        return 0;
    }
    if (!s || s->kind != K_SYM_MODIFIER) return 0;
    size_t j = i + 1;
    if (isl_punct(a, j, "(")) {                 /* the dimensions */
        size_t close = isl_close_paren(a, j, a->tokens.len);
        if (close == SIZE_MAX) return 0;
        j = close + 1;
    }
    bool generic_arg = false;
    for (int k = 0; k < s->arity - s->dim_arity; k++) {
        size_t e = inst_arg_end(c, j, depth + 1);
        /* written bare, an imported modifier takes the instance's arguments as
           they stand (spec §4.3): `slice` in keel.array is `slice T` */
        if (!e && k == 0 && depth == 0 && i + 1 == j &&
            (isl_ident(a, j) || isl_punct(a, j, "*") || isl_punct(a, j, ")"))) return i + 1;
        if (!e) return 0;
        for (size_t q = j; q < e; q++)
            if (isl_binder(a, isl_tok(a, q)) || isl_is_modifier(a, isl_tok(a, q))) generic_arg = true;
        j = e;
    }
    return depth > 0 || generic_arg ? j : 0;
}

/* `x` is about to be assigned: whatever depended on its old value goes on depending on what that value depended on
   (spec §4.12, rule 20). The variable is a name for the old value, and the assignment ends the name's hold on it. */
priv void reparent_dependents(Ctx *c, int x) {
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

/* the right side of `x = y;` or `T x = y;` is a single known symbol (`&y` too): `x` is its child, and carries
   what it depends on, its local origin and its invalid state (spec §4.12, rule 20). A `y` that depends on
   nothing has nothing to carry: a scalar copied from a parameter stays out. */
priv void copy_provenance(Ctx *c, int x, size_t at) {
    const KAst *a = c->ast;
    if (isl_punct(a, at, "&")) at++;
    if (!isl_ident(a, at) || !isl_punct(a, at + 1, ";")) return;
    int y = isl_local_of(c, (Range){ at, at + 1 });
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

/* one past the qualified name that starts at token `i`: `buffer`, `buffer.buffer`, `a.b.c` */
priv size_t qualified_end(const KAst *a, size_t i) {
    size_t end = i + 1;
    while (isl_punct(a, end, ".") && isl_ident(a, end + 1)) end += 2;
    return end;
}

priv keel_slice_char tokens_text(const KAst *a, size_t first, size_t end) {
    KToken f = isl_tok(a, first), l = isl_tok(a, end - 1);
    return (keel_slice_char){ (size_t)(l.ptr + l.len - f.ptr), (char *)f.ptr };
}

/* A modifier applied to a name no keel declaration registers: a C type from `import_c` or
 * `extern_c`, which keel does not read (spec §4.2). The modifier and its arguments may be
 * qualified, nested (`slice.slice buffer.buffer CLex x`) and several; the unknown one is
 * reported when what follows it reads as a declaration, once: `reported` is its token, and the
 * walk meets the inner modifier of a nested form again. */
priv void unknown_argument(Ctx *c, size_t i, size_t *reported) {
    const KAst *a = c->ast;
    if (!isl_ident(a, i)) return;
    size_t at = qualified_end(a, i);
    keel_slice_char modifier_ = tokens_text(a, i, at);
    const KSymbol *m = names_resolve(a->symbols, modifier_);
    if (!m || m->kind != K_SYM_MODIFIER || !m->origin) return;
    int need = m->arity - m->dim_arity;   /* the arguments still to read, a nested modifier's included */
    while (isl_punct(a, at, "(")) {   /* the dimensions */
        size_t depth = 0;
        do {
            if (isl_punct(a, at, "(")) depth++;
            else if (isl_punct(a, at, ")")) depth--;
            at++;
        } while (depth > 0 && at < a->tokens.len);
    }
    while (need > 0) {
        while (isl_word(a, at, "const") || isl_word(a, at, "volatile")) at++;
        if (!isl_ident(a, at) || token_is_c_word(isl_tok(a, at))) return;
        size_t end = qualified_end(a, at);
        keel_slice_char name = tokens_text(a, at, end);
        const KSymbol *s = names_resolve(a->symbols, name);
        if (names_primitive(name) || (s && (s->kind == K_SYM_TYPE || s->kind == K_SYM_TAGS)) || isl_binder(a, name)) {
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
        while (isl_punct(a, decl, "*") || isl_word(a, decl, "const") || isl_word(a, decl, "volatile")) decl++;
        if (!isl_ident(a, decl) || at == *reported) return;
        if (isl_punct(a, decl + 1, ";") || isl_punct(a, decl + 1, "=") || isl_punct(a, decl + 1, ",") ||
            isl_punct(a, decl + 1, ")") || isl_punct(a, decl + 1, "[") || names_primitive(isl_tok(a, decl))) {
            isl_diag3(c, K_DIAG_UNKNOWN_ARGUMENT_TYPE, isl_tok(a, at), modifier_, name, (keel_slice_char){0});
            *reported = at;
        }
        return;
    }
}

/* the same over a declaration of a type, whose fields and specifier isl_walk does not read */
priv void unknown_arguments_of_type(Ctx *c, const KAstNode *n) {
    size_t reported = SIZE_MAX;
    for (size_t i = n->first; i < n->end; i++)
        if (i == n->first || (!isl_punct(c->ast, i - 1, ".") && !isl_punct(c->ast, i - 1, "->"))) unknown_argument(c, i, &reported);
}

priv void isl_walk(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    size_t reported = SIZE_MAX;   /* the last argument unknown_argument diagnosed */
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
        if (!isl_live(a, i)) continue;
        if (isl_punct(a, i, "{")) { c->depth++; continue; }
        if (isl_punct(a, i, "}")) {
            while (c->local_count && c->locals[c->local_count - 1].depth >= c->depth) c->local_count--;
            c->depth--;
            while (c->later_count && c->later[c->later_count - 1].depth > c->depth) c->later_count--;
            for (size_t k = 0; k < c->later_count; k++)
                if (c->later[k].shadow.len && c->later[k].shadow_depth > c->depth) c->later[k].shadow = (keel_slice_char){0};
            continue;
        }
        if (!isl_signature_of(n, i) && (isl_word(a, i, "return") || isl_word(a, i, "break") || isl_word(a, i, "continue") ||
                                    isl_word(a, i, "goto")))
            for (size_t k = 0; k < c->later_count; k++)
                if (c->later[k].shadow.len && !c->later[k].told) {
                    isl_diag3(c, K_DIAG_DEFER_LATER_SHADOWED, isl_tok(a, i), c->later[k].shadow, isl_tok(a, i), (keel_slice_char){0});
                    c->later[k].told = true;
                }
        if (isl_punct(a, i, ";")) { c->has_target = false; continue; }
        if (!isl_signature_of(n, i) && isl_punct(a, i, ")")) { column_through_call(c, n, i); continue; }
        if (isl_word(a, i, "constexpr") && !isl_signature_of(n, i)) {
            isl_check_constexpr(c, i, n->end);
            isl_block_constexpr(c, i);
            continue;
        }
        if (!isl_signature_of(n, i) && isl_word(a, i, "else") && i > n->first && !isl_punct(a, i - 1, ";") &&
            !isl_punct(a, i - 1, "}")) {
            else_island(c, n, i);
            continue;
        }
        /* returning a symbol whose storage is local to the function (rule 5) */
        if (!isl_signature_of(n, i) && isl_word(a, i, "return") && isl_ident(a, i + 1) && isl_punct(a, i + 2, ";")) {
            int x = isl_local_of(c, (Range){ i + 1, i + 2 });
            if (x >= 0 && c->locals[x].local_origin)
                isl_diag3(c, K_DIAG_REGION_ESCAPE, isl_tok(a, i + 1), isl_tok(a, i + 1), (keel_slice_char){0}, (keel_slice_char){0});
        }
        if (!isl_signature_of(n, i) && isl_word(a, i, "return")) isl_check_return(c, i, n->end);
        if (isl_word(a, i, "return") && inside_parallel(c, i)) {      /* a C word, not an identifier */
            isl_diag3(c, K_DIAG_RETURN_IN_PARALLEL, isl_tok(a, i), c->par_name, (keel_slice_char){0}, (keel_slice_char){0});
            continue;
        }
        if (!isl_signature_of(n, i) && isl_punct(a, i, "..")) {
            /* `a..`, `..b`, `..` belong in an index (spec §4.7) */
            bool open_left = isl_punct(a, i - 1, "(") || isl_punct(a, i - 1, ",") || isl_punct(a, i - 1, ":") ||
                             isl_punct(a, i - 1, "=") || isl_punct(a, i - 1, "[");
            bool open_right = isl_punct(a, i + 1, ")") || isl_punct(a, i + 1, ",") || isl_punct(a, i + 1, ";") ||
                              isl_punct(a, i + 1, "]");
            if (open_left || open_right) {
                size_t j = i;
                for (size_t depth = 0; j-- > n->first; ) {
                    if (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}")) depth++;
                    else if (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{")) { if (!depth) break; depth--; }
                }
                if (!isl_punct(a, j, "["))
                    isl_diag3(c, K_DIAG_OPEN_RANGE_OUTSIDE_INDEX, isl_tok(a, i), isl_tok(a, i), (keel_slice_char){0}, (keel_slice_char){0});
            }
            continue;
        }
        if (i == n->name_first || !isl_ident(a, i)) continue;
        if (!isl_signature_of(n, i) && !(i > n->first && (isl_punct(a, i - 1, ".") || isl_punct(a, i - 1, "->")))) {
            int x = isl_local_of(c, (Range){ i, i + 1 });
            /* `*p = v;` writes through `p`: it is not an assignment to `p` (`T *p = v;` is excluded by decl_at) */
            bool assigned = isl_punct(a, i + 1, "=") && !(i > 0 && isl_punct(a, i - 1, "*"));
            if (x >= 0 && c->locals[x].decl_at != i) {
                if (assigned) {
                    /* what hung from the old value stays with what it came from (rule 20) */
                    reparent_dependents(c, x);
                    /* an assignment without a role leaves it with no guarantee (rule 10) */
                    c->locals[x].ndeps = 0;
                    c->locals[x].local_origin = c->locals[x].invalid = false;
                } else if (c->locals[x].invalid && !c->locals[x].told && i >= c->locals[x].invalid_from) {
                    isl_diag3(c, K_DIAG_CHILD_REGION_AFTER_INVALIDATION, isl_tok(a, i), isl_tok(a, i), c->locals[x].invalid_by,
                          (keel_slice_char){0});
                    c->locals[x].told = true;
                }
            }
            /* `a = p;` and `T a = p;`: a copy of a known symbol is its child (rule 20) */
            if (x >= 0 && (assigned || c->locals[x].decl_at == i) && isl_punct(a, i + 1, "=")) copy_provenance(c, x, i + 2);
            /* `s = x[a..b]` and `T s = x[a..b];`: `s` is the product of `x` (rule 15) */
            if (x >= 0 && i >= 2 && isl_punct(a, i - 1, "=") && isl_ident(a, i - 2) && isl_punct(a, i + 1, "[")) {
                size_t close = isl_close_bracket(a, i + 1, n->end);
                bool range = false;
                for (size_t j = i + 2; close != SIZE_MAX && j < close; j++) if (isl_punct(a, j, "..")) range = true;
                if (range && close != SIZE_MAX && isl_punct(a, close + 1, ";")) {
                    int parent = x;
                    isl_produce(c, isl_local_of(c, (Range){ i - 2, i - 1 }), &parent, 1);
                }
            }
        }
        /* `corot.fault(r, c)` with a code known to be zero or negative (spec §5.5) */
        if (isl_word(a, i, "fault") && isl_punct(a, i + 1, "(") && i >= 2 && isl_punct(a, i - 1, ".") && isl_ident(a, i - 2)) {
            const KModule *m = isl_module_before_member(a, i);
            size_t close = isl_close_paren(a, i + 1, n->end);
            if (m && k_symtab_same_name(m->name, diag_text("keel.corot")) && close != SIZE_MAX) {
                size_t comma = i + 2;
                for (size_t depth = 0; comma < close; comma++) {
                    if (isl_punct(a, comma, "(") || isl_punct(a, comma, "[")) depth++;
                    else if (isl_punct(a, comma, ")") || isl_punct(a, comma, "]")) depth--;
                    else if (!depth && isl_punct(a, comma, ",")) break;
                }
                long v;
                bool negative = isl_punct(a, comma + 1, "-");
                Range code = { comma + 1 + negative, close };
                if (comma < close && isl_decimal_of(c, code, &v) && (negative || v == 0))
                    isl_diag3(c, K_DIAG_INVALID_FAULT_CODE, isl_tok(a, comma + 1), isl_range_text(a, (Range){ comma + 1, close }),
                          (keel_slice_char){0}, (keel_slice_char){0});
            }
        }
        if (!isl_signature_of(n, i) && isl_c_declares(a, i, n->body_first - 1)) {
            isl_check_name(c, isl_tok(a, i), false, false);                 /* a C declaration in the body */
            if (c->later_count) isl_note_shadow(c, isl_tok(a, i));
            /* A declarator whose type keel does not read is a local all the same:
               registering it keeps the emitter from taking it for a name of the
               module (backend §5.1). Over a known symbol it is the redeclaration
               the spec refuses (§2.5, symbol-redeclaration). */
            size_t ty = i - 1;                          /* the last word of the type, past the `*` */
            while (ty > n->first && isl_punct(a, ty, "*")) ty--;
            const KSymbol *known = names_resolve(a->symbols, isl_tok(a, i));
            /* A type written as a C keyword (`int total;`): the pattern of §2.5
               reads the first identifier of the statement, and a keyword is not
               one, so the check below the walk never sees this declaration. */
            if (!isl_ident(a, ty) && known && known->origin &&
                (known->kind == K_SYM_VARIABLE || known->kind == K_SYM_FUNCTION || known->kind == K_SYM_CONSTANT) &&
                !isl_find_local(c, isl_tok(a, i)))
                isl_diag3(c, K_DIAG_SYMBOL_REDECLARATION, isl_tok(a, i), isl_tok(a, i), isl_tok(a, ty), isl_tok(a, i));
            const Local *had = isl_find_local(c, isl_tok(a, i));
            if (!had || had->global)
                isl_add_local(c, (Local){ .name = isl_tok(a, i), .decl_at = i, .pointers = c_pointers(a, i) });
        }
        /* the same for a parameter: `(int x, char *y)`, whose type keel does not
           read either. A parameter is not a statement, and the redeclaration
           pattern of §2.5 does not reach it. A keel type registers its own
           declarator in isl_declaration, with its specifier: that one stays. */
        if (isl_signature_of(n, i) && isl_c_param_declares(a, i, n->first)) {
            const Local *had = isl_find_local(c, isl_tok(a, i));
            if (!had || had->global)
                isl_add_local(c, (Local){ .name = isl_tok(a, i), .decl_at = i, .pointers = c_pointers(a, i) });
        }
        if (i > n->first && (isl_punct(a, i - 1, ".") || isl_punct(a, i - 1, "->"))) continue;

        KToken t = isl_tok(a, i);
        bool signature = isl_signature_of(n, i);
        if (!signature && isl_word(a, i, "defer")) { defer_island(c, n, i); continue; }
        if (!signature && isl_word(a, i, "extern_c") && (isl_punct(a, i + 1, "{") || isl_punct(a, i + 1, "["))) {
            /* recognized only to be refused (spec §2.2, §4.1): its body is C */
            isl_diag3(c, K_DIAG_NESTED_EXTERN_C, isl_tok(a, i), (keel_slice_char){0}, (keel_slice_char){0}, (keel_slice_char){0});
            size_t b = i + 1;
            while (b < n->end && !isl_punct(a, b, "{")) b++;
            for (size_t depth = 0; b < n->end; b++) {
                if (isl_punct(a, b, "{")) depth++;
                else if (isl_punct(a, b, "}") && --depth == 0) break;
            }
            i = b;
            continue;
        }
        if (!signature && isl_word(a, i, "instance") && isl_ident(a, i + 1) && !isl_punct(a, i + 1, "=")) {
            size_t e = i + 1;
            while (e < n->end && !isl_punct(a, e, ";") && !isl_punct(a, e, "=") && !isl_punct(a, e, "{")) e++;
            if (isl_punct(a, e, ";")) {
                isl_diag3(c, K_DIAG_INSTANCE_OUTSIDE_FILE_SCOPE, isl_tok(a, i), isl_range_text(a, (Range){ i + 1, e }),
                      (keel_slice_char){0}, (keel_slice_char){0});
                i = e;
                continue;
            }
        }
        if (!signature && isl_punct(a, i + 1, "(") && (isl_word(a, i, "foreach") || isl_word(a, i, "walk"))) {
            isl_resolution_begin(c);
            traversal(c, n, i, isl_word(a, i, "walk"));
            isl_resolution_end(c);
            continue;
        }
        if (!signature && isl_word(a, i, "match") && isl_punct(a, i + 1, "(")) {
            size_t close = isl_close_paren(a, i + 1, n->end);
            /* Without a body, `match(...)` can be an ordinary call. */
            if (close != SIZE_MAX && isl_punct(a, close + 1, "{")) {
                isl_resolution_begin(c);
                match_island(c, n, i, close);
                isl_resolution_end(c);
                continue;
            }
        }
        /* `parallel` opens the construction only where it can: before a name, a
           policy or the parenthesis (spec §4.8); elsewhere it is a C name */
        if (!signature && isl_word(a, i, "parallel") &&
            (isl_ident(a, i + 1) || isl_punct(a, i + 1, "(") || token_is_number(isl_tok(a, i + 1)))) {
            parallel_island(c, n, i);
            continue;
        }
        if (!signature && worker_flow(c, i)) continue;
        isl_check_uses(c, i);

        /* the marker, unless a qualifier: `array.get(`, with `array` an alias */
        if (token_spelled(t, "array") && !isl_punct(a, i + 1, ".")) {
            i = isl_array_decl(c, i, signature);
            continue;
        }
        if (token_spelled(t, "ref") && isl_ident(a, i + 1) &&
            (isl_punct(a, i - 1, "*") || isl_word(a, i - 1, "const") || isl_word(a, i - 1, "volatile"))) {
            Text d = { .ok = true };
            isl_put(&d, isl_tok(a, i + 1).ptr, isl_tok(a, i + 1).len);
            isl_emit(c, K_ISLAND_REF, i, &d);
            if (!signature && !isl_punct(a, i + 2, "="))
                isl_diag3(c, K_DIAG_REF_WITHOUT_INITIALIZER, isl_tok(a, i + 1), isl_tok(a, i + 1), (keel_slice_char){0},
                      (keel_slice_char){0});
            isl_add_local(c, (Local){ .name = isl_tok(a, i + 1), .pointers = 1, .decl_at = i + 1, .is_ref = true });
            continue;
        }

        /* a keel type, qualified or not */
        KLexer lexer;
        TKPpKind pp;
        KSpecifier spec;
        KToken next = {0};
        KToken first = isl_enter(a, i, &lexer, &pp);
        bool scanned = parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp);
        size_t inst_end, after_param;
        if (c->proto_mode && isl_proto_param(c, i, &after_param)) { i = after_param - 1; continue; }
        if (c->inst_mode && !(scanned && spec.kind != K_SPEC_NONE) && (inst_end = inst_spec_end(c, i)) != 0) {
            /* a type of the generic that names a binder or the bare modifier: the
               instance reads it (isl_kt_from_home) */
            KToken last = isl_tok(a, inst_end - 1);
            spec = (KSpecifier){ .kind = K_SPEC_MODIFIER, .modifier_name = t,
                                 .text = { (size_t)(last.ptr + last.len - t.ptr), (char *)t.ptr } };
            next = isl_enter(a, inst_end, &lexer, &pp);
            i = isl_declaration(c, i, &spec, &lexer, next, signature, true);
            continue;
        }
        /* A local with the name of a type of the module is the local, as in C:
           the declarator shadows the type name, and both live in the same space
           of identifiers (spec §2.5). Only when the specifier is that one token:
           `slice i32` is never a declarator. */
        if (scanned && spec.kind == K_SPEC_NAMED_TYPE && spec.text.len == t.len) {
            const Local *shadow = isl_find_local(c, t);
            if (shadow && !shadow->global) scanned = false;
        }
        if (scanned && spec.kind != K_SPEC_NONE) {
            if (spec.kind == K_SPEC_MODIFIER && i > n->first && isl_word(a, i - 1, "restrict"))
                isl_diag3(c, K_DIAG_RESTRICT_ON_CONTAINER, isl_tok(a, i - 1), spec.text, (keel_slice_char){0},
                      (keel_slice_char){0});
            i = isl_declaration(c, i, &spec, &lexer, next, signature, true);
            continue;
        }
        if (!scanned && isl_punct(a, i + 1, "(") == false) {
            /* a modifier that reads a C arithmetic keyword as its argument (spec §4.2, item 6) */
            const KSymbol *m = names_resolve(a->symbols, t);
            static const char *const arithmetic[] = { "int", "long", "short", "unsigned", "signed", "float", "double" };
            if (m && m->kind == K_SYM_MODIFIER)
                for (size_t k = 0; k < sizeof arithmetic / sizeof *arithmetic; k++)
                    if (isl_word(a, i + 1, arithmetic[k])) {
                        isl_diag3(c, K_DIAG_C_TYPE_AS_ARGUMENT, isl_tok(a, i + 1), isl_tok(a, i), isl_tok(a, i + 1),
                              (keel_slice_char){0});
                        break;
                    }
        }
        if (!scanned && (i == n->first || !isl_punct(a, i - 1, "."))) unknown_argument(c, i, &reported);

        /* a modifier of a generic module written without its type arguments: `m *t`, `m t;` (spec §4.3) */
        if (!scanned && !c->inst_mode && !c->proto_mode && !isl_punct(a, i + 1, ".") && !isl_punct(a, i + 1, "(") &&
            (i == n->first || isl_punct(a, i - 1, "(") || isl_punct(a, i - 1, ",") || isl_punct(a, i - 1, ";") ||
             isl_punct(a, i - 1, "{") || isl_punct(a, i - 1, "}") || isl_word(a, i - 1, "const") || isl_word(a, i - 1, "volatile"))) {
            const KSymbol *m = isl_ident(a, i) ? names_resolve(a->symbols, t) : NULL;
            const KAst *home = m && m->kind == K_SYM_MODIFIER && m->origin ? m->origin->ast : NULL;
            size_t need = m ? (size_t)(m->arity - m->dim_arity) : 0;
            size_t nm = isl_punct(a, i + 1, "*") ? i + 1 : i + 1;
            while (isl_punct(a, nm, "*")) nm++;
            bool declarator = isl_ident(a, nm) && (isl_punct(a, nm + 1, ";") || isl_punct(a, nm + 1, "=") || isl_punct(a, nm + 1, ",") ||
                                                   isl_punct(a, nm + 1, ")") || isl_punct(a, nm + 1, "["));
            /* the word after a bare `m` is the declarator, not an argument keel or C could read */
            bool bare = nm > i + 1 || !names_resolve(a->symbols, isl_tok(a, i + 1));
            if (home && home != a && need > 0 && declarator && bare && !names_primitive(isl_tok(a, i + 1)) &&
                !token_is_c_word(isl_tok(a, i + 1))) {
                Text want = { .ok = true };
                isl_put_uint(&want, need);
                isl_diag3(c, K_DIAG_MODIFIER_ARGUMENT_COUNT, t, t, isl_keep(c, &want), diag_text("0"));
            }
        }

        bool stmt_start = i == n->body_first + 1 || isl_punct(a, i - 1, ";") || isl_punct(a, i - 1, "{") || isl_punct(a, i - 1, "}");
        /* `IDENT IDENT` or `IDENT * IDENT` opening a statement, the second a
           known keel symbol: a possible redeclaration, refused (spec §2.5) */
        if (!signature && stmt_start) {
            size_t second = isl_punct(a, i + 1, "*") ? i + 2 : i + 1;
            if (isl_ident(a, second) && (isl_punct(a, second + 1, ";") || isl_punct(a, second + 1, "=") ||
                                     isl_punct(a, second + 1, ",") || isl_punct(a, second + 1, "["))) {
                KToken nm = isl_tok(a, second);
                const Local *l = isl_find_local(c, nm);
                const KSymbol *sym = l ? NULL : names_resolve(a->symbols, nm);
                bool known = (l && l->spec.kind != K_SPEC_NONE) ||
                             (sym && sym->origin && (sym->kind == K_SYM_VARIABLE || sym->kind == K_SYM_FUNCTION ||
                                                     sym->kind == K_SYM_CONSTANT));
                if (known) isl_diag3(c, K_DIAG_SYMBOL_REDECLARATION, nm, nm, isl_tok(a, i), nm);
            }
        }
        /* `a = b;` between two `byref` instances by value: one storage, two
           names (spec §4.3, rule 17) */
        if (!signature && stmt_start && isl_punct(a, i + 1, "=") && isl_ident(a, i + 2) && isl_punct(a, i + 3, ";")) {
            const Local *l = isl_find_local(c, isl_tok(a, i)), *r = isl_find_local(c, isl_tok(a, i + 2));
            if (l && r && l->pointers == 0 && r->pointers == 0 && l->spec.kind != K_SPEC_NONE &&
                r->spec.kind != K_SPEC_NONE && isl_spec_byref(a, &l->spec) && isl_spec_byref(a, &r->spec))
                isl_diag3(c, K_DIAG_BYREF_ASSIGNMENT, isl_tok(a, i), isl_tok(a, i), isl_tok(a, i + 2), (keel_slice_char){0});
        }

        /* `alias.verb(` or `M.N...verb(`, `verb(x, ...)` over a container, and a
           function of the file */
        if (isl_punct(a, i + 1, ".") || isl_punct(a, i + 2, ".")) {
            size_t own = isl_own_qualified_name(c, i);
            if (own) { i += own; continue; }
        }
        if (isl_call_at(c, i)) continue;
        if (isl_punct(a, i + 1, ".") && isl_ident(a, i + 2)) {
            /* the qualifier: an alias, or — without `as` — the module's own
               dotted name written out in full (spec §4.1 regra 5) */
            size_t qlen = 0;
            const KModule *module_ = isl_module_alias_at(a->symbols, a, i, &qlen);
            if (module_ && isl_punct(a, i + qlen, ".") && isl_ident(a, i + qlen + 1) && !isl_punct(a, i + qlen + 2, "(")) {
                i += isl_qualified_name(c, i, qlen, module_);
                continue;
            }
            if (isl_tag_qualified(c, i)) { i += 2; continue; }
        }
        if (isl_punct(a, i + 1, "(")) continue;             /* a C function: not ours */
        /* a label is not a use */
        if (isl_punct(a, i + 1, ":") && (i == n->first || isl_punct(a, i - 1, "{") || isl_punct(a, i - 1, ";") ||
                                     isl_punct(a, i - 1, "}") || isl_punct(a, i - 1, ":")))
            continue;
        /* `s.len` on an instance of a modifier: the fields belong to its module
           (instance-field-access, a warning); a generic read as an instance is that module, already checked */
        if (!signature && !c->inst_mode && (isl_punct(a, i + 1, ".") || isl_punct(a, i + 1, "->")) && isl_ident(a, i + 2) && !isl_punct(a, i + 3, "(")) {
            const Local *l = isl_find_local(c, t);
            if (l && l->spec.kind == K_SPEC_MODIFIER && !l->rank)
                isl_diag3(c, K_DIAG_INSTANCE_FIELD_ACCESS, isl_tok(a, i + 2), isl_tok(a, i + 2), t, l->spec.text);
        }
        if ((isl_punct(a, i + 1, "[") || isl_punct(a, i + 1, ".") || isl_punct(a, i + 1, "->")) && isl_path_forms(c, i)) continue;
        isl_name_island(c, i);
    }
}

/* The keel fields of a `typedef struct { ... }` (spec §2.2, `struct-spec`): each
   field whose type is a keel type gets its type island, as a declaration would.
   An `extent` struct has islands of its own (isl_extent_island). */
/* the type island of a declaration's specifier at token i, when it is a known type of
   another module (a struct field, a typedef's specifier) */
priv void specifier_island(Ctx *c, size_t i) {
    KAst *a = c->ast;
    KLexer lexer;
    TKPpKind pp;
    KSpecifier spec;
    KToken next = {0};
    KToken first = isl_enter(a, i, &lexer, &pp);
    if (parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE &&
        !(spec.kind == K_SPEC_NAMED_TYPE && names_primitive(spec.type_name)))
        isl_declaration(c, i, &spec, &lexer, next, true, false);
}

/* whether the `(` at token i opens the parameters of a declarator that starts at `from`: `(*f)(`, or the
   `name(` of a `typedef` of a function */
priv bool opens_parameters(const KAst *a, size_t i, size_t name) {
    return isl_punct(a, i, "(") && i > 0 && (isl_punct(a, i - 1, ")") || i - 1 == name);
}

/* the first token of the type of the parameter that starts at i, past the qualifiers and a tag's keyword */
priv size_t parameter_type(const KAst *a, size_t i) {
    while (isl_word(a, i, "const") || isl_word(a, i, "volatile")) i++;
    if (isl_word(a, i, "struct") || isl_word(a, i, "union") || isl_word(a, i, "enum")) i++;
    return i;
}

/* the type islands of the parameters written in [first, end), of the pointers to function declared there */
priv void parameter_islands(Ctx *c, size_t first, size_t end, size_t name) {
    KAst *a = c->ast;
    for (size_t i = first; i < end; i++) {
        if (!opens_parameters(a, i, name)) continue;
        size_t close = isl_close_paren(a, i, end), depth = 0;
        if (close == SIZE_MAX) return;
        for (size_t j = i; j < close; j++) {
            if (j > i && (isl_punct(a, j, "(") || isl_punct(a, j, "["))) depth++;
            else if (isl_punct(a, j, ")") || isl_punct(a, j, "]")) depth--;
            if (j != i && (depth || !isl_punct(a, j, ","))) continue;
            size_t at = parameter_type(a, j + 1);
            if (at < close && isl_ident(a, at)) specifier_island(c, at);
        }
    }
}

priv void isl_struct_fields(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    size_t open = n->first;
    while (open < n->end && !isl_punct(a, open, "{")) open++;
    if (open >= n->end) return;
    for (size_t j = n->first; j < open; j++)
        if (isl_word(a, j, "extent")) return;
    size_t close = open, depth = 0;
    for (; close < n->end; close++) {
        if (isl_punct(a, close, "{")) depth++;
        else if (isl_punct(a, close, "}") && --depth == 0) break;
    }
    if (close >= n->end) return;
    for (size_t i = open + 1; i < close; i++) {
        if (!(isl_punct(a, i - 1, "{") || isl_punct(a, i - 1, ";"))) continue;
        /* `struct T f;`: T is the type, as in a local (spec §4.2, tagged-type); a body is not ours */
        size_t at = i;
        while (isl_word(a, at, "const") || isl_word(a, at, "volatile")) at++;
        if (isl_word(a, at, "struct") || isl_word(a, at, "union") || isl_word(a, at, "enum")) at++;
        if (isl_word(a, at, "array")) at++;
        if (!isl_ident(a, at)) continue;
        specifier_island(c, at);
    }
    parameter_islands(c, open + 1, close, SIZE_MAX);
}

/* `typedef corot (*routine)(C *ctx);` in a generic module read as an instance: the island
   of the specifier, `corot` (a typedef with a body has its fields read by isl_struct_fields) */
priv void isl_typedef_specifier(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    size_t i = n->first;
    while (i < n->end && !isl_word(a, i, "typedef")) i++;
    while (isl_word(a, i + 1, "const") || isl_word(a, i + 1, "volatile")) i++;
    if (++i < n->end && isl_ident(a, i) && !isl_word(a, i, "struct") && !isl_word(a, i, "union") && !isl_word(a, i, "enum"))
        specifier_island(c, i);
    size_t open = n->first;
    while (open < n->end && !isl_punct(a, open, "{")) open++;
    if (open >= n->end && i < n->end) parameter_islands(c, i, n->end, n->name_first);
}

/* ---- the closure of the instances (stage 4i) --------------------------- */

priv bool qualified_const(const char *symbol) { return !strncmp(symbol, "const_", 6); }

/* the type written for parameter `p`, without its name, role and stars */
priv Range isl_param_type(const KAst *home, const Param *p) {
    Range r = { p->first, p->end ? p->end - 1 : p->first };
    r.first = p->lead;
    while (r.end > r.first && isl_punct(home, r.end - 1, "*")) r.end--;
    return r;
}

/* the type written for `name` where it is declared in `fn` — a parameter, or a
   declaration in the body before token `before` */
priv bool declared_type(const KAst *home, const KAstNode *fn, KToken name, size_t before, keel_slice_char *out) {
    Param p[K_PARAMS_MAX];
    size_t n = isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
    for (size_t k = 0; n != SIZE_MAX && k < n; k++)
        if (p[k].end > p[k].first && k_symtab_same_name(isl_tok(home, p[k].end - 1), name)) {
            Range r = isl_param_type(home, &p[k]);
            if (r.end <= r.first) return false;
            *out = isl_range_text(home, r);
            return true;
        }
    for (size_t j = fn->body_first; j < before && j < fn->body_end; j++) {
        if (!k_symtab_same_name(isl_tok(home, j), name) || !(isl_punct(home, j + 1, "=") || isl_punct(home, j + 1, ";"))) continue;
        size_t st = j;
        while (st > fn->body_first && !isl_punct(home, st - 1, ";") && !isl_punct(home, st - 1, "{") && !isl_punct(home, st - 1, "}"))
            st--;
        size_t e = j;
        while (e > st && isl_punct(home, e - 1, "*")) e--;
        if (e <= st) return false;
        *out = isl_range_text(home, (Range){ st, e });
        return true;
    }
    return false;
}

/* the fields of the modifiers of `home` whose type is binder `b`: by value
   (`T value`) or as the pointee (`T *ptr`) */
priv bool binder_field(const KAst *home, keel_slice_char b, keel_slice_char field, bool *pointer) {
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *m = isl_node_at(home, i);
        if (m->kind != K_AST_MODIFIER || m->body_first == SIZE_MAX) continue;
        for (size_t j = m->body_first; j + 2 < m->body_end; j++) {
            if (!k_symtab_same_name(isl_tok(home, j), b)) continue;
            if (j > m->body_first && !isl_punct(home, j - 1, ";") && !isl_punct(home, j - 1, "{")) continue;
            if (isl_ident(home, j + 1) && k_symtab_same_name(isl_tok(home, j + 1), field)) { *pointer = false; return true; }
            if (isl_punct(home, j + 1, "*") && isl_ident(home, j + 2) && k_symtab_same_name(isl_tok(home, j + 2), field)) {
                *pointer = true;
                return true;
            }
        }
    }
    return false;
}

/* the arguments of the call whose '(' is `open`, up to `close` */
priv size_t isl_call_args(const KAst *a, size_t open, size_t close, Range *first) {
    size_t n = 0, depth = 0, st = open + 1;
    if (close == open + 1) return 0;
    for (size_t j = open + 1; j <= close; j++) {
        if (j < close && (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{"))) depth++;
        else if (j < close && (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}"))) depth--;
        else if (j == close || (!depth && isl_punct(a, j, ","))) {
            if (n == 0) *first = (Range){ st, j };
            n++;
            st = j + 1;
        }
    }
    return n;
}

/* Spec §4.3, rules 11 to 13: a verb of an instance whose argument is `void`
   loses the reads and writes of the omitted `T value` and the parameters of
   type `T` by value; one whose argument is `const` loses the writes to the
   constant value; and a verb that calls a lost verb is lost with it. */
priv bool compute_surface(Ctx *c, const KAst *home, const KAstNode *fn, int t, Text *why) {
    const KType *k = isl_kt(c, t);
    keel_slice_char binders[8];
    size_t nb = isl_binders_of(home, binders);
    bool is_void[8] = {0}, is_const[8] = {0};
    for (size_t b = 0; b < nb && b < (size_t)k->argc; b++) {
        const char *sym = isl_kt_symbol(c, k->arg[b]);
        is_void[b] = !strcmp(sym, "void");
        is_const[b] = qualified_const(sym);
    }
    Param p[K_PARAMS_MAX];
    size_t np = isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
    for (size_t q = 0; np != SIZE_MAX && q < np; q++) {
        Range r = isl_param_type(home, &p[q]);
        if (r.end != r.first + 1 || p[q].pointer) continue;
        for (size_t b = 0; b < nb; b++)
            if (is_void[b] && k_symtab_same_name(isl_tok(home, r.first), binders[b])) {
                isl_put_str(why, "void-param ");
                isl_put(why, isl_tok(home, p[q].end - 1).ptr, isl_tok(home, p[q].end - 1).len);
                return false;
            }
    }
    if (fn->body_first == SIZE_MAX) return true;
    for (size_t j = fn->body_first; j < fn->body_end; j++) {
        /* a field of the instance: `x->value`, `x.ptr[i] = v` */
        if (isl_ident(home, j) && j > fn->body_first && (isl_punct(home, j - 1, "->") || isl_punct(home, j - 1, ".")) &&
            !isl_punct(home, j + 1, "(")) {
            for (size_t b = 0; b < nb; b++) {
                bool pointer;
                if ((!is_void[b] && !is_const[b]) || !binder_field(home, binders[b], isl_tok(home, j), &pointer)) continue;
                if (is_void[b] && !pointer) {
                    isl_put_str(why, "void-field ");
                    isl_put(why, isl_tok(home, j).ptr, isl_tok(home, j).len);
                    return false;
                }
                if (!is_const[b]) continue;
                size_t after = j + 1;
                if (pointer) {
                    if (!isl_punct(home, after, "[")) continue;
                    after = isl_close_bracket(home, after, fn->body_end);
                    if (after == SIZE_MAX) continue;
                    after++;
                }
                if (isl_assignment_op(home, after) || (j >= 3 && (isl_punct(home, j - 3, "++") || isl_punct(home, j - 3, "--")))) {
                    isl_put_str(why, "const-write ");
                    isl_put(why, isl_tok(home, j).ptr, isl_tok(home, j).len);
                    return false;
                }
            }
            continue;
        }
        /* a known keel call: `alias.verb(x, ...)` or `verb(x, ...)` of the module */
        if (!isl_ident(home, j) || !isl_punct(home, j + 1, "(")) continue;
        if (j > fn->body_first && isl_punct(home, j - 1, "->")) continue;
        const KAst *callee = home;
        if (j > fn->body_first + 1 && isl_punct(home, j - 1, ".")) {
            if (!isl_ident(home, j - 2)) continue;
            const KModule *m = isl_module_before_member(home, j);
            callee = m ? isl_ast_of(c, m) : NULL;
            if (!callee) continue;
        }
        size_t close = isl_close_paren(home, j + 1, fn->body_end);
        if (close == SIZE_MAX) continue;
        Range first = {0, 0};
        size_t arity = isl_call_args(home, j + 1, close, &first);
        if (!arity) continue;
        while (first.first < first.end && (isl_punct(home, first.first, "&") || isl_punct(home, first.first, "*"))) first.first++;
        if (first.end != first.first + 1 || !isl_ident(home, first.first)) continue;
        keel_slice_char text;
        if (!declared_type(home, fn, isl_tok(home, first.first), j, &text)) continue;
        int saved = c->type_count;
        int obj = isl_kt_from_home(c, home, text, t);
        if (obj >= 0 && isl_kt(c, obj)->kind == KT_MODIFIER && isl_kt(c, obj)->module && isl_ast_of(c, isl_kt(c, obj)->module) == callee) {
            Sig sig = isl_find_verb(callee, isl_tok(home, j), arity);
            const char *inner = NULL;
            if (sig.found && !sig.p[0].is_protocol && !isl_verb_available(c, callee, sig.fn, obj, &inner)) {
                isl_put_str(why, "calls ");
                isl_put_str(why, isl_kt(c, obj)->symbol);
                isl_put_str(why, ".");
                isl_put(why, isl_tok(home, j).ptr, isl_tok(home, j).len);
                isl_put_str(why, "/");
                isl_put_uint(why, arity);
                c->type_count = saved;
                return false;
            }
        }
        c->type_count = saved;
    }
    return true;
}

priv bool isl_verb_available(Ctx *c, const KAst *home, const KAstNode *fn, int t, const char **cause) {
    const char *inst = isl_kt_symbol(c, t);
    if (!*inst) return true;
    for (size_t i = 0; i < c->surface_count; i++) {
        Surface *s = &c->surface[i];
        if (s->fn != fn || strcmp(s->inst, inst)) continue;
        *cause = s->cause;
        return s->state != 2;               /* a verb still being computed is a cycle: no cause on it */
    }
    if (c->surface_count == K_SURFACE_MAX) return true;
    size_t at = c->surface_count++;
    Surface *s = &c->surface[at];
    memset(s, 0, sizeof *s);
    strncpy(s->inst, inst, sizeof s->inst - 1);
    s->fn = fn;
    Text why = { .ok = true };
    bool ok = compute_surface(c, home, fn, t, &why);
    s = &c->surface[at];
    s->state = ok ? 1 : 2;
    size_t n = why.n < sizeof s->cause - 1 ? why.n : sizeof s->cause - 1;
    memcpy(s->cause, why.s, n);
    s->cause[n] = 0;
    *cause = s->cause;
    return ok;
}

/* the instances inside type `t`: itself and its arguments, at any depth */
priv size_t isl_instances_in(Ctx *c, int t, int *out, size_t n, size_t cap, int depth) {
    if (t < 0 || depth > 8) return n;
    const KType *k = isl_kt(c, t);
    if (k->kind != KT_MODIFIER) return n;
    /* A qualifier on the descriptor does not define a new instance. */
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
            int base = isl_kt_new(c);
            if (base >= 0) {
                *isl_kt(c, base) = *k;
                isl_kt_set_symbol(isl_kt(c, base), symbol, strlen(symbol));
                out[n++] = base;
            }
        }
    }
    for (int i = 0; i < k->argc; i++) n = isl_instances_in(c, k->arg[i], out, n, cap, depth + 1);
    return n;
}

/* a copy of the type tree `t` at the top of the pool */
priv int isl_kt_deep(Ctx *c, const KType *nodes, int t) {
    int copy = isl_kt_new(c);
    if (copy < 0) return -1;
    c->types[copy] = nodes[t];
    if (nodes[t].kind == KT_MODIFIER)
        for (int i = 0; i < nodes[t].argc; i++) {
            int arg = isl_kt_deep(c, nodes, nodes[t].arg[i]);
            if (arg < 0) return -1;
            c->types[copy].arg[i] = arg;
        }
    if (nodes[t].kind == KT_ARRAY && nodes[t].elem >= 0) c->types[copy].elem = isl_kt_deep(c, nodes, nodes[t].elem);
    return copy;
}

/* ---- provenance and invalidation (spec §4.12) ---------------------------- */

/* the local an argument names: a symbol, with `&` or `*` in front */
priv int isl_local_of(const Ctx *c, Range r) {
    const KAst *a = c->ast;
    while (r.first < r.end && (isl_punct(a, r.first, "&") || isl_punct(a, r.first, "*"))) r.first++;
    if (r.end != r.first + 1 || !isl_ident(a, r.first)) return -1;
    for (size_t i = c->local_count; i-- > 0;)
        if (k_symtab_same_name(c->locals[i].name, isl_tok(a, r.first))) return (int)i;
    return -1;
}

priv bool descends(const Ctx *c, int l, int x, int depth) {
    if (depth > 16 || l < 0 || (size_t)l >= c->local_count) return false;
    for (int k = 0; k < c->locals[l].ndeps; k++) {
        int d = c->locals[l].deps[k];
        if (d == x || descends(c, d, x, depth + 1)) return true;
    }
    return false;
}

/* `x` and, when `self`, `x` itself become invalid with everything that comes from it */
priv void invalidate(Ctx *c, int x, bool self, keel_slice_char by, size_t from) {
    for (size_t l = 0; l < c->local_count; l++)
        if (((int)l == x && self) || descends(c, (int)l, x, 0)) {
            c->locals[l].invalid = true;
            c->locals[l].told = false;
            c->locals[l].invalid_by = by;
            c->locals[l].invalid_from = from;
        }
}

/* `p` is the product of `parents`: new dependencies, valid again (rules 2, 4, 9) */
priv void isl_produce(Ctx *c, int p, const int *parents, int np) {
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

priv RoleMask role_bit(KRole r) {
    switch (r) {
        case K_ROLE_PARENT: return ROLE_BIT_PARENT;
        case K_ROLE_CHILD: return ROLE_BIT_CHILD;
        case K_ROLE_INVALIDATES: return ROLE_BIT_INVALIDATES;
        case K_ROLE_CONSUMES: return ROLE_BIT_CONSUMES;
        default: return 0;
    }
}

priv RoleMask role_collapse(RoleMask m) {
    return (m & ROLE_BIT_INVALIDATES) && (m & ROLE_BIT_CONSUMES) ? m & ~(RoleMask)ROLE_BIT_INVALIDATES : m;
}

/* the mask as one KRole, when it holds at most one bit (every position a single written role can still
   name; two or more bits need the multi-role syntax rule 10 anticipates and the parser does not read yet) */
priv bool role_mask_as_one(RoleMask m, KRole *out) {
    if (!m) { *out = K_ROLE_NONE; return true; }
    if (m & (m - 1)) return false;
    *out = m == ROLE_BIT_PARENT ? K_ROLE_PARENT : m == ROLE_BIT_CHILD ? K_ROLE_CHILD
         : m == ROLE_BIT_INVALIDATES ? K_ROLE_INVALIDATES : K_ROLE_CONSUMES;
    return true;
}

/* a mask as the two axes of a position: `parent`/`child` and `invalidates`/`consumes`; an axis that holds
   both of its bits (`parent` and `child` at once) names no single role and is left empty */
priv void split_mask(RoleMask m, KRole *rel, KRole *inv) {
    KRole r;
    if (role_mask_as_one(m & (ROLE_BIT_PARENT | ROLE_BIT_CHILD), &r)) *rel = r;
    if (role_mask_as_one(m & (ROLE_BIT_INVALIDATES | ROLE_BIT_CONSUMES), &r)) *inv = r;
}

priv void put_mask(Text *t, RoleMask m) {
    static const struct { RoleMask bit; const char *name; } names[] = {
        { ROLE_BIT_PARENT, "parent" }, { ROLE_BIT_CHILD, "child" },
        { ROLE_BIT_INVALIDATES, "invalidates" }, { ROLE_BIT_CONSUMES, "consumes" },
    };
    bool first = true;
    for (size_t i = 0; i < 4; i++)
        if (m & names[i].bit) { if (!first) isl_put_str(t, " "); isl_put_str(t, names[i].name); first = false; }
}

/* The union, over every protocol visible to `home` (never the caller's own file, when different: a module
   is affected only by what it itself imports, spec §5.1 rule 10) with a verb of this name and arity, of the
   role at each position and at the result; and how many protocols matched (`|S|`), their names kept in
   `names` up to `ROLE_UNION_NAMES_MAX`, for the diagnostic. */
priv size_t verb_role_union(Ctx *c, const KAst *home, keel_slice_char name, size_t arity,
                               RoleMask *p, size_t pn, RoleMask *result, keel_slice_char *names) {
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
        if (seen) continue;                 /* the same protocol, reached under a second name (alias, `types`) */
        KProtocolDecl pd;
        if (!isl_protocol_decl(c, home, s->name, &pd, 0)) continue;
        for (size_t k = 0; k < pd.verb_count; k++) {
            const KProtocolVerb *v = &pd.verbs[k];
            if (!k_symtab_same_name(v->name, name) || v->arity != arity) continue;
            if (matches < ROLE_UNION_NAMES_MAX) names[matches] = pd.name;
            matches++;
            for (size_t j = 0; j < v->arity && j < pn; j++) p[j] |= role_bit(v->roles[j]) | role_bit(v->roles_inv[j]);
            *result |= role_bit(v->result_role);
            break;                          /* a protocol declares a name/arity once (protocol-verb-conflict) */
        }
    }
    for (size_t k = 0; k < pn; k++) p[k] = role_collapse(p[k]);
    *result = role_collapse(*result);
    return matches;
}

/* the roles of the function `fn` of `home`, for the analysis: those it writes, completed by inheritance
   when exactly one protocol matches, or by its own written roles alone when several do (spec §5.1, rule
   10) — ambiguity there is reported once, where `fn` is declared (isl_check_protocol_roles), not here.
   A function over a protocol has its own roles, never inherited. */
priv void roles_of(Ctx *c, const KAst *home, const KAstNode *fn, Roles *out) {
    *out = (Roles){0};
    Param p[K_PARAMS_MAX];
    size_t np = isl_params_of(home, fn, p, K_PARAMS_MAX, NULL);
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
        if (parser_decls_token_role(isl_tok(home, j)) == K_ROLE_CHILD) out->result = K_ROLE_CHILD;
    if (over_protocol) return;

    RoleMask pmask[K_PARAMS_MAX], rmask;
    keel_slice_char names[ROLE_UNION_NAMES_MAX];
    size_t matches = verb_role_union(c, home, isl_tok(home, fn->name_first), arity, pmask, np, &rmask, names);
    if (!matches) return;
    if (matches == 1) {
        /* |S| = 1: written stands if any, else inherit (a mismatch is `protocol-role-mismatch`, at the
           explicit conformance check, isl_satisfies — unchanged, spec §5.1 rule 10) */
        bool written = out->result != K_ROLE_NONE;
        for (size_t k = 0; k < np && !written; k++) if (p[k].role != K_ROLE_NONE) written = true;
        if (written) return;
        for (size_t k = 0; k < np; k++) split_mask(pmask[k], &out->p[k], &out->inv[k]);
        { KRole r; if (role_mask_as_one(rmask, &r)) out->result = r; }
        return;
    }
    /* |S| >= 2: best effort for the analysis even when incomplete — written wins; else, the union, when a
       single role names it. The completeness check (protocol-role-ambiguous) runs once, elsewhere. */
    for (size_t k = 0; k < np; k++)
        if (p[k].role == K_ROLE_NONE) split_mask(pmask[k], &out->p[k], &out->inv[k]);
    if (out->result == K_ROLE_NONE) { KRole r; if (role_mask_as_one(rmask, &r)) out->result = r; }
}

/* `fn`, declared in `c->ast`, against every protocol its own module sees with the same verb name and
   arity: `|S| >= 2` and the written roles short of their union is `protocol-role-ambiguous` (spec §5.1,
   rule 10). Checked once, where `fn` is declared — never recomputed at a call site. */
priv void isl_check_protocol_roles(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    Param p[K_PARAMS_MAX];
    size_t np = isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX) return;
    size_t arity = 0;
    for (size_t k = 0; k < np; k++) if (!p[k].is_type) arity++;
    KRole written_result = K_ROLE_NONE;
    for (size_t j = fn->first; j < fn->name_first; j++)
        if (parser_decls_token_role(isl_tok(a, j)) == K_ROLE_CHILD) written_result = K_ROLE_CHILD;
    RoleMask pmask[K_PARAMS_MAX], rmask;
    keel_slice_char names[ROLE_UNION_NAMES_MAX];
    size_t matches = verb_role_union(c, a, isl_tok(a, fn->name_first), arity, pmask, np, &rmask, names);
    if (matches < 2) return;
    Text where = { .ok = true };
    bool any = false;
    for (size_t k = 0; k < np; k++) {
        RoleMask missing = pmask[k] & ~role_bit(p[k].role) & ~role_bit(p[k].inv);
        if (!missing) continue;
        if (any) isl_put_str(&where, "; ");
        isl_put_str(&where, "position "); isl_put_uint(&where, k + 1); isl_put_str(&where, " needs "); put_mask(&where, missing);
        any = true;
    }
    RoleMask missing_result = rmask & ~role_bit(written_result);
    if (missing_result) {
        if (any) isl_put_str(&where, "; ");
        isl_put_str(&where, "the result needs "); put_mask(&where, missing_result);
        any = true;
    }
    if (!any) return;
    Text list = { .ok = true };
    for (size_t m = 0; m < matches && m < ROLE_UNION_NAMES_MAX; m++) {
        if (m) isl_put_str(&list, ", ");
        isl_put(&list, names[m].ptr, names[m].len);
    }
    isl_diag3(c, K_DIAG_PROTOCOL_ROLE_AMBIGUOUS, isl_tok(a, fn->name_first), isl_tok(a, fn->name_first),
          isl_keep(c, &list), isl_keep(c, &where));
}

/* the parameters of the function being walked, each with its local and its role, written or inherited */
priv size_t own_params(Ctx *c, Own *out, KRole *result) {
    *result = K_ROLE_NONE;
    const KAstNode *fn = c->fn;
    if (!fn || fn->kind != K_AST_FUNCTION) return 0;
    Param p[K_PARAMS_MAX];
    size_t np = isl_params_of(c->ast, fn, p, K_PARAMS_MAX, NULL), n = 0;
    if (np == SIZE_MAX) return 0;
    Roles r;
    roles_of(c, c->ast, fn, &r);
    *result = r.result;
    for (size_t k = 0; k < np; k++) {
        if (p[k].is_type || p[k].end < p[k].first + 2) continue;
        for (size_t l = c->local_count; l-- > c->global_count;)
            if (c->locals[l].decl_at == p[k].end - 1) { out[n++] = (Own){ (int)l, r.p[k], r.inv[k], c->locals[l].name }; break; }
    }
    return n;
}

/* the parameters `l` is, or depends on, and whether it depends on local storage */
priv void reach(const Ctx *c, int l, const Own *own, size_t nown, bool *hit, bool *origin, int depth) {
    if (depth > 16 || l < 0 || (size_t)l >= c->local_count) return;
    for (size_t k = 0; k < nown; k++) if (own[k].local == l) hit[k] = true;
    if (c->locals[l].local_origin) *origin = true;
    for (int k = 0; k < c->locals[l].ndeps; k++) reach(c, c->locals[l].deps[k], own, nown, hit, origin, depth + 1);
}

priv void role_missing(Ctx *c, KToken at, const char *what, keel_slice_char sym, const char *role, keel_slice_char on) {
    Text t = { .ok = true };
    isl_put_str(&t, "`");
    isl_put_str(&t, role);
    isl_put_str(&t, "` on ");
    if (on.len) { isl_put_str(&t, "`"); isl_put(&t, on.ptr, on.len); isl_put_str(&t, "`"); }
    else isl_put_str(&t, "the result");
    isl_diag3(c, K_DIAG_ROLE_MISSING, at, diag_text(what), sym, isl_keep(c, &t));
}

/* `return`: what is returned depends on `srcs` (rule 16). With `origin_too`, local storage among
   them is a region-escape as well (`return x;` has its own report). */
priv void isl_returned_from(Ctx *c, KToken at, const int *srcs, int ns, bool origin_too) {
    if (c->quiet) return;
    Own own[K_PARAMS_MAX];
    KRole result;
    size_t nown = own_params(c, own, &result);
    bool hit[K_PARAMS_MAX] = {0}, origin = false;
    for (int k = 0; k < ns; k++) reach(c, srcs[k], own, nown, hit, &origin, 0);
    if (origin && origin_too) isl_diag3(c, K_DIAG_REGION_ESCAPE, at, at, (keel_slice_char){0}, (keel_slice_char){0});
    bool any = false;
    for (size_t k = 0; k < nown; k++) {
        if (!hit[k]) continue;
        any = true;
        if (own[k].role != K_ROLE_PARENT) role_missing(c, at, "returns something that comes from", own[k].name, "parent", own[k].name);
    }
    if (any && result != K_ROLE_CHILD)
        for (size_t k = 0; k < nown; k++)
            if (hit[k]) { role_missing(c, at, "returns something that comes from", own[k].name, "child", (keel_slice_char){0}); break; }
}

/* the call applies `invalidates` or `consumes` to the local `x` (rule 16) */
priv void own_invalidation(Ctx *c, KToken at, int x, bool self) {
    Own own[K_PARAMS_MAX];
    KRole result;
    size_t nown = own_params(c, own, &result);
    for (size_t k = 0; k < nown; k++) {
        if (own[k].local != x) continue;
        bool ok = own[k].inv == K_ROLE_CONSUMES || (!self && own[k].inv == K_ROLE_INVALIDATES);
        if (!ok) role_missing(c, at, self ? "consumes" : "invalidates", own[k].name, self ? "consumes" : "invalidates", own[k].name);
    }
}

/* whether the local `x` is local storage, or depends on a parameter the signature does not cover */
priv bool may_escape(Ctx *c, int x, keel_slice_char *why_param, bool *why_local) {
    Own own[K_PARAMS_MAX];
    KRole result;
    size_t nown = own_params(c, own, &result);
    bool hit[K_PARAMS_MAX] = {0}, origin = c->locals[x].local_origin;
    for (int k = 0; k < c->locals[x].ndeps; k++) reach(c, c->locals[x].deps[k], own, nown, hit, &origin, 0);
    *why_local = origin;
    for (size_t k = 0; k < nown; k++)
        if (hit[k] && (own[k].role != K_ROLE_PARENT || result != K_ROLE_CHILD)) { *why_param = own[k].name; return true; }
    return origin;
}

/* `return` at token `i`: the forms rule 16 reads as a symbol (`return x;`, `return x[a..b];`), and the
   other expressions, whose operands are suspect (rule 17). A call is read where it is recognized. */
priv void isl_check_return(Ctx *c, size_t i, size_t end) {
    KAst *a = c->ast;
    if (c->quiet) return;
    size_t semi = i + 1;
    for (int depth = 0; semi < end && !(depth == 0 && isl_punct(a, semi, ";")); semi++) {
        if (isl_punct(a, semi, "(") || isl_punct(a, semi, "[") || isl_punct(a, semi, "{")) depth++;
        else if (isl_punct(a, semi, ")") || isl_punct(a, semi, "]") || isl_punct(a, semi, "}")) depth--;
    }
    if (semi >= end || semi == i + 1) return;
    if (semi == i + 2 && isl_ident(a, i + 1)) {                    /* return x; */
        int x = isl_local_of(c, (Range){ i + 1, i + 2 });
        if (x >= 0 && (size_t)x >= c->global_count) isl_returned_from(c, isl_tok(a, i + 1), c->locals[x].deps, c->locals[x].ndeps, false);
        return;
    }
    if (isl_ident(a, i + 1) && isl_punct(a, i + 2, "[") && isl_close_bracket(a, i + 2, end) == semi - 1) {
        bool range = false;                                          /* return x[a..b]; */
        for (size_t j = i + 3; j < semi - 1; j++) if (isl_punct(a, j, "..")) range = true;
        int x = isl_local_of(c, (Range){ i + 1, i + 2 });
        if (range && x >= 0) { isl_returned_from(c, isl_tok(a, i + 1), &x, 1, true); return; }
    }
    for (size_t j = i + 1; j < semi; j++) {
        if (isl_punct(a, j, "(") && j > i + 1 && (isl_ident(a, j - 1) || isl_punct(a, j - 1, ")") || isl_punct(a, j - 1, "]"))) {
            size_t close = isl_close_paren(a, j, semi);               /* a call: its result is read by its signature */
            if (close != SIZE_MAX) j = close;
            continue;
        }
        if (!isl_ident(a, j) || isl_punct(a, j - 1, ".") || isl_punct(a, j - 1, "->")) continue;
        if (isl_punct(a, j + 1, ".") || isl_punct(a, j + 1, "->") || isl_punct(a, j + 1, "[")) continue;
        if (isl_punct(a, j - 1, "*") && !(j - 2 > i && (isl_ident(a, j - 2) || isl_punct(a, j - 2, ")") || isl_punct(a, j - 2, "]")))) continue;
        int x = isl_local_of(c, (Range){ j, j + 1 });
        keel_slice_char param = {0};
        bool local = false;
        if (x < 0 || (size_t)x < c->global_count || !may_escape(c, x, &param, &local)) continue;
        Text t = { .ok = true };
        if (local) isl_put_str(&t, "comes from storage local to the function");
        else {
            isl_put_str(&t, "depends on `");
            isl_put(&t, param.ptr, param.len);
            isl_put_str(&t, "`, a parameter the signature leaves without `parent` and `child`");
        }
        isl_diag3(c, K_DIAG_RETURN_MAY_ESCAPE, isl_tok(a, j), isl_tok(a, j), isl_keep(c, &t), (keel_slice_char){0});
        break;
    }
}

/* the roles of a resolved call, at its arguments (rules 2, 6, 7): `callee` is
   the first token of the call, where an assignment's `=` stands before it */
priv void isl_roles_at_call(Ctx *c, const KAst *home, const Sig *sig, const Range *args, size_t argc, size_t callee,
                          keel_slice_char verb) {
    KAst *a = c->ast;
    if ((c->quiet && !c->probe) || !sig->found) return;
    Roles roles;
    roles_of(c, home, sig->fn, &roles);
    int parents[K_PARAMS_MAX], np = 0;
    for (size_t k = 0; k < argc && k < sig->n; k++) {
        if (roles.p[k] != K_ROLE_PARENT) continue;
        /* a recognized call as the argument stands for a temporary: what the product depends on is what
           that call's own result borrows from (rule 18); the temporary is never emitted */
        int sym = isl_local_of(c, args[k]);
        CallProbe inner;
        if (sym < 0 && isl_call_probe(c, args[k], &inner)) {
            if (inner.child)
                for (int q = 0; q < inner.np && np < K_PARAMS_MAX; q++) parents[np++] = inner.parents[q];
        } else if (np < K_PARAMS_MAX) {
            parents[np++] = sym;
        }
    }
    if (c->probe) {                     /* only report: the caller of this call applies what it needs */
        c->probe->np = np;
        memcpy(c->probe->parents, parents, sizeof(int) * (size_t)np);
        c->probe->child = roles.result == K_ROLE_CHILD;
        c->probe->seen = true;
        return;
    }
    /* the invalidation starts after the call's arguments: the token just past the last one */
    size_t from = callee;
    for (size_t k = 0; k < argc; k++)
        if (args[k].end > from) from = args[k].end;
    for (size_t k = 0; k < argc && k < sig->n; k++) {
        int x = isl_local_of(c, args[k]);
        if (x < 0) continue;
        if (roles.inv[k] == K_ROLE_INVALIDATES) { own_invalidation(c, isl_tok(a, callee), x, false); invalidate(c, x, false, verb, from); }
        if (roles.inv[k] == K_ROLE_CONSUMES) { own_invalidation(c, isl_tok(a, callee), x, true); invalidate(c, x, true, verb, from); }
    }
    for (size_t k = 0; k < argc && k < sig->n; k++)
        if (roles.p[k] == K_ROLE_CHILD) isl_produce(c, isl_local_of(c, args[k]), parents, np);
    bool child_return = roles.result == K_ROLE_CHILD;
    if (child_return && callee >= 2 && isl_punct(a, callee - 1, "=") && isl_ident(a, callee - 2))
        isl_produce(c, isl_local_of(c, (Range){ callee - 2, callee - 1 }), parents, np);
    else if (child_return && callee >= 1 && isl_word(a, callee - 1, "return")) {    /* `return call(...);`: `T t = call(...); return t;` */
        size_t stop = c->fn ? c->fn->end : callee, open = callee;
        while (open < stop && !isl_punct(a, open, "(")) open++;
        size_t close = open < stop ? isl_close_paren(a, open, stop) : SIZE_MAX;
        if (close != SIZE_MAX && isl_punct(a, close + 1, ";")) isl_returned_from(c, isl_tok(a, callee), parents, np, true);
    }
}

/* ---- instance (spec §4.3) ---------------------------------------------- */

/* `instance M.mod args;`: the type is a modifier of a generic module
   (instance-not-modifier), and that module has a body to place: a generic
   that is `inline` all through needs none (redundant-instance). */
priv void isl_instance_decl(Ctx *c, const KAstNode *n) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    keel_slice_char text = isl_range_text(a, (Range){ n->name_first, n->name_end });
    KLexer lexer;
    TKPpKind pp;
    KSpecifier spec;
    KToken next = {0};
    KToken first = isl_enter(a, n->name_first, &lexer, &pp);
    if (!parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) || spec.kind != K_SPEC_MODIFIER ||
        (next.len && next.ptr < text.ptr + text.len)) {
        isl_diag3(c, K_DIAG_INSTANCE_NOT_MODIFIER, isl_tok(a, n->name_first), text, none, none);
        return;
    }
    isl_check_arguments(c, &spec, isl_tok(a, n->name_first));
    const KSymbol *m = names_resolve(a->symbols, spec.modifier_name);
    const KAst *home = m && m->origin ? isl_ast_of(c, m->origin) : NULL;
    if (!home) return;
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *fn = isl_node_at(home, i);
        if ((fn->kind == K_AST_FUNCTION && !fn->is_inline) || fn->kind == K_AST_VARIABLE) return;
    }
    isl_diag3(c, K_DIAG_REDUNDANT_INSTANCE, isl_tok(a, n->first), text, none, none);
}

/* Spec §4.3, rule 20: in a generic module, a declaration that mentions no
   parameter and no modifier belongs to the module and is emitted once, so it
   is a type, a `constexpr` or an `inline` function — never one out of line
   nor a variable (nonparametric-out-of-line). */
priv bool own_modifier(const KAst *a, size_t j) {
    if (!isl_ident(a, j)) return false;
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *d = isl_node_at(a, k);
        if (d->kind == K_AST_MODIFIER && k_symtab_same_name(isl_tok(a, j), isl_tok(a, d->name_first))) return true;
    }
    return false;
}

priv bool type_binder(const KAst *a, KToken t) {
    const KAstNode *m = isl_module_node(a);
    for (size_t k = m->type_first; k < m->type_end; k++) if (isl_ident(a, k) && k_symtab_same_name(isl_tok(a, k), t)) return true;
    return false;
}

/* Spec §4.3, rule 7: inside the generic, a value of a parameter type, or a
   pointer to one, takes no keel construction — it is opaque until the
   substitution (protocol-on-parameter). */
priv void check_opaque(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    if (fn->body_first == SIZE_MAX) return;
    keel_slice_char names[32];
    size_t nn = 0;
    Param p[K_PARAMS_MAX];
    size_t np = isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    for (size_t k = 0; np != SIZE_MAX && k < np && nn < 32; k++) {
        Range r = isl_param_type(a, &p[k]);
        if (!p[k].is_type && r.end == r.first + 1 && type_binder(a, isl_tok(a, r.first)) && isl_ident(a, p[k].end - 1))
            names[nn++] = isl_tok(a, p[k].end - 1);
    }
    for (size_t j = fn->body_first; j + 1 < fn->body_end && nn < 32; j++) {
        if (!type_binder(a, isl_tok(a, j)) || !(isl_punct(a, j - 1, ";") || isl_punct(a, j - 1, "{") || isl_punct(a, j - 1, "}") ||
                                            isl_punct(a, j - 1, "(")))
            continue;
        size_t d = j + 1;
        while (isl_punct(a, d, "*")) d++;
        if (isl_ident(a, d)) names[nn++] = isl_tok(a, d);
    }
    if (!nn) return;
    for (size_t j = fn->body_first; j < fn->body_end; j++) {
        const char *what = NULL;
        size_t at = j, x = SIZE_MAX;
        if ((isl_word(a, j, "foreach") || isl_word(a, j, "walk")) && isl_punct(a, j + 1, "(")) {
            size_t close = isl_close_paren(a, j + 1, fn->body_end);
            if (close != SIZE_MAX && isl_punct(a, close - 2, ":")) { x = close - 1; what = isl_word(a, j, "foreach") ? "foreach" : "walk"; }
        } else if (isl_word(a, j, "match") && isl_punct(a, j + 1, "(") && isl_punct(a, j + 3, ")")) {
            x = j + 2; what = "match";
        } else if (isl_ident(a, j) && isl_punct(a, j + 1, "[")) {
            size_t close = isl_close_bracket(a, j + 1, fn->body_end);
            for (size_t k = j + 2; close != SIZE_MAX && k < close; k++) if (isl_punct(a, k, "..")) { x = j; what = "range-index"; }
        } else if (isl_ident(a, j) && isl_punct(a, j + 1, "(") &&
                   isl_module_before_member(a, j)) {
            size_t arg = j + 2;
            while (at >= 2 && isl_punct(a, at - 1, ".") && isl_ident(a, at - 2)) at -= 2;
            while (isl_punct(a, arg, "&") || isl_punct(a, arg, "*")) arg++;
            if (isl_punct(a, arg + 1, ",") || isl_punct(a, arg + 1, ")")) { x = arg; what = "qualified call"; }
        } else if (isl_word(a, j, "else") && !isl_punct(a, j - 1, ";") && !isl_punct(a, j - 1, "}")) {
            for (size_t k = j; k > fn->body_first && !isl_punct(a, k - 1, ";") && !isl_punct(a, k - 1, "{"); k--)
                if (isl_punct(a, k, "=") && isl_ident(a, k - 1)) { x = k - 1; what = "else"; break; }
        }
        if (x == SIZE_MAX || !isl_ident(a, x)) continue;
        for (size_t k = 0; k < nn; k++)
            if (k_symtab_same_name(names[k], isl_tok(a, x))) {
                isl_diag3(c, K_DIAG_PROTOCOL_ON_PARAMETER, isl_tok(a, at), diag_text(what), isl_tok(a, x), none);
                break;
            }
    }
}

priv void isl_check_generic(Ctx *c) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    const KAstNode *m = isl_module_node(a);
    /* the module instantiating itself without end: its own modifier applied
       over its own modifier, `stack stack T`, in a signature or a field
       (circular-generic) */
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_FUNCTION && n->kind != K_AST_MODIFIER) continue;
        size_t end = n->kind == K_AST_FUNCTION && n->body_first != SIZE_MAX ? n->body_first : n->end;
        size_t from = n->kind == K_AST_MODIFIER ? n->name_end : n->first;
        for (size_t j = from; j + 1 < end; j++)
            if (own_modifier(a, j) && own_modifier(a, j + 1)) {
                Text chain = { .ok = true };
                isl_put_range(&chain, a, j, j + 2);
                isl_put_str(&chain, " needs ");
                isl_put(&chain, isl_tok(a, j).ptr, isl_tok(a, j).len);
                isl_put_str(&chain, " ");
                isl_put_range(&chain, a, j, j + 2);
                isl_put_str(&chain, ", and so on");
                isl_diag3(c, K_DIAG_CIRCULAR_GENERIC, isl_tok(a, j), isl_keep(c, &chain), none, none);
                break;
            }
        if (n->kind == K_AST_FUNCTION) check_opaque(c, n);
    }
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (!((n->kind == K_AST_FUNCTION && !n->is_inline && !n->is_draft) || n->kind == K_AST_VARIABLE)) continue;
        bool mentions = false;
        size_t end = n->body_first != SIZE_MAX ? n->body_first : n->end;
        for (size_t j = n->first; j < end && !mentions; j++) {
            if (!isl_ident(a, j)) continue;
            for (size_t k = m->dim_first; k < m->type_end; k++)
                if (isl_ident(a, k) && k_symtab_same_name(isl_tok(a, j), isl_tok(a, k))) mentions = true;
            for (size_t k = 0; k < a->nodes.len && !mentions; k++) {
                const KAstNode *d = isl_node_at(a, k);
                if (d->kind == K_AST_MODIFIER && k_symtab_same_name(isl_tok(a, j), isl_tok(a, d->name_first))) mentions = true;
            }
        }
        if (!mentions)
            isl_diag3(c, K_DIAG_NONPARAMETRIC_OUT_OF_LINE, isl_tok(a, n->name_first), isl_tok(a, n->name_first), none, none);
    }
}

/* a modifier is named `instance` (modifier-named-instance), or stands in a
   module with no parameters (modifier-outside-generic) */
priv void isl_check_modifiers(Ctx *c) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_MODIFIER) continue;
        KToken name = isl_tok(a, n->name_first);
        if (token_spelled(name, "instance")) isl_diag3(c, K_DIAG_MODIFIER_NAMED_INSTANCE, name, name, none, none);
        if (!isl_generic(a)) isl_diag3(c, K_DIAG_MODIFIER_OUTSIDE_GENERIC, name, name, none, none);
    }
}

/* ---- names across modules (spec §2.5, §4.1) ---------------------------- */

priv bool module_generic(const KModule *m) {
    if (!m || !m->ast) return false;
    const KAstNode *n = isl_node_at(m->ast, m->ast->module);
    return n->dim_first != n->type_end;
}

/* the canonical names a symbol takes in C: its own, and each value of a set */
priv size_t canonical_names(const KSymbol *sym, const KAst *own, char out[][K_SYMBOL_MAX], size_t cap) {
    char buf[K_SYMBOL_MAX];
    size_t n = names_mangle(sym, (keel_slice_char){ sizeof buf, buf });
    if (n >= sizeof buf || !cap) return 0;
    memcpy(out[0], buf, n);
    out[0][n] = 0;
    size_t count = 1;
    KTagsDecl tags_;
    const KAst *home = sym->origin && sym->origin->ast ? sym->origin->ast : own;    /* the file's own: not retained yet */
    if (sym->kind == K_SYM_TAGS && home && isl_tags_decl(home, sym->name, &tags_))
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

/* Spec §4.1, rule 9: the module's exported symbols against those of the
   transitive closure of its imports, by canonical name (symbol-collision). */
priv void isl_check_collisions(Ctx *c) {
    KAst *a = c->ast;
    const KAstNode *mod = isl_module_node(a);
    keel_slice_char self = isl_range_text(a, (Range){ mod->name_first, mod->name_end });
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
    for (size_t q = 0; q < ns; q++) {                          /* the closure */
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
        size_t nm = canonical_names(own, a, mine, K_TAGS_MAX_ITEMS + 1);
        for (size_t q = 0; q < ns; q++) {
            const KModule *m = seen[q];
            if (module_generic(m) || k_symtab_same_name(m->name, self)) continue;
            for (size_t k = 0; k < m->symbol_count; k++) {
                const KSymbol *other = &m->symbols[k];
                if (other->kind == K_SYM_MODIFIER || other->kind == K_SYM_PROTOCOL) continue;
                char theirs[K_TAGS_MAX_ITEMS + 1][K_SYMBOL_MAX];
                size_t nt = canonical_names(other, NULL, theirs, K_TAGS_MAX_ITEMS + 1);
                for (size_t x = 0; x < nm; x++)
                    for (size_t y = 0; y < nt; y++)
                        if (!strcmp(mine[x], theirs[y])) {
                            Text name = { .ok = true };
                            isl_put_str(&name, mine[x]);
                            KToken at = own->name;
                            for (size_t j = 0; j < a->nodes.len; j++) {
                                const KAstNode *d = isl_node_at(a, j);
                                if (d->name_first != d->name_end && k_symtab_same_name(isl_tok(a, d->name_first), own->name))
                                    { at = isl_tok(a, d->name_first); break; }
                            }
                            isl_diag3(c, K_DIAG_SYMBOL_COLLISION, at, isl_keep(c, &name), own->name, m->name);
                        }
            }
        }
    }
}

/* Spec §2.5: an alias of a module and a type of another origin spelled
   alike in the file (alias-type-collision). The alias `outcome` and the
   modifier `outcome` that `types` injects share an origin, and are fine. */
priv void isl_check_alias_types(Ctx *c) {
    KAst *a = c->ast;
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_IMPORT || n->alias == SIZE_MAX) continue;
        KToken alias = isl_tok(a, n->alias);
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
                isl_diag3(c, K_DIAG_ALIAS_TYPE_COLLISION, alias, alias, s->origin ? s->origin->name : diag_text("this file"),
                      m->origin ? m->origin->name : alias);
                break;
            }
        }
    }
}

/* ---- declarations (passage 2: spec §2.5, §4.1, §4.2, §4.3, §4.9) ------- */

/* a declared name: in the reserved spaces (reserved-name), a contextual word
   of keel or a qualifier of an import (keel-name-shadowed, a warning only:
   where the name stands as a construction, keel reads the construction), or a
   name `types` injected (shadowed-injected-name) */
priv void isl_check_name(Ctx *c, KToken name, bool top, bool function) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    /* the base's own modules own these prefixes (spec §2.5): no reserved-name */
    if ((token_starts_with(name, "keel_") || token_starts_with(name, "KEEL_")) && !isl_module_in_base(a))
        isl_diag3(c, K_DIAG_RESERVED_NAME, name, name, none, none);
    /* a contextual word, roles aside (they are not in the list); a function
       named `win` or `fail` is a verb, always written qualified, and shadows
       nothing (spec §2.5) */
    bool verb = function && (token_spelled(name, "win") || token_spelled(name, "fail"));
    bool shadows = token_is_keel_word(name) && !verb;
    /* or a qualifier of an import of the file */
    for (size_t k = 0; !shadows && k < a->symbols->len; k++) {
        const KSymbol *q = keel_buffer_KSymbol_ptr(a->symbols, k);
        if (q->kind == K_SYM_MODULE && q->origin && k_symtab_same_name(q->name, name)) shadows = true;
    }
    if (shadows) isl_diag3(c, K_DIAG_KEEL_NAME_SHADOWED, name, name, none, none);
    /* a name `types` injected from another module, declared again here: the
       bare name now means this declaration (shadowed-injected-name) */
    const KAstNode *mod = isl_module_node(a);
    keel_slice_char self = isl_range_text(a, (Range){ mod->name_first, mod->name_end });
    for (size_t k = 0; k < a->symbols->len; k++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(a->symbols, k);
        if ((s->kind == K_SYM_TYPE || s->kind == K_SYM_MODIFIER || s->kind == K_SYM_PROTOCOL || s->kind == K_SYM_TAGS) &&
            s->origin &&
            !k_symtab_same_name(s->origin->name, self) && k_symtab_same_name(s->name, name)) {
            isl_diag3(c, K_DIAG_SHADOWED_INJECTED_NAME, name, name, s->origin->name, none);
            break;
        }
    }
    (void)top;
}

/* whether the type a specifier names is `byref`: a modifier declared
   `modifier X byref`, a `typedef ... X byref;`, or `arena` (spec §4.3, rule 17) */
priv bool isl_spec_byref(const KAst *a, const KSpecifier *spec) {
    if (isl_is_arena(a, spec)) return true;
    keel_slice_char name = spec->kind == K_SPEC_MODIFIER ? spec->modifier_name : spec->type_name;
    const KSymbol *sym = names_resolve(a->symbols, name);
    const KAst *home = sym && sym->origin && sym->origin->ast ? sym->origin->ast : a;
    if (!sym) return false;
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *n = isl_node_at(home, i);
        if (n->name_first == n->name_end || !k_symtab_same_name(isl_tok(home, n->name_first), sym->name)) continue;
        if (n->kind == K_AST_MODIFIER) return isl_word(home, n->name_end, "byref");
        if (n->kind == K_AST_TYPE)
            for (size_t j = n->name_end; j < n->end; j++) if (isl_word(home, j, "byref")) return true;
    }
    return false;
}

/* the dimensions and the `tags` arguments of a modifier written in `spec`
   (spec §4.3, rules 4 and 5): a `dim` is a known decimal of at least 1
   (nonconstant-dim, dim-below-one), and a `tags` argument names a set
   (undeclared-tags) */
priv void isl_check_arguments(Ctx *c, const KSpecifier *spec, KToken at) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    if (spec->kind != K_SPEC_MODIFIER) return;
    /* a C arithmetic type written as an argument is accepted as the keel type it stands for (spec §4.2, rule 3):
       say so, with the idiom as the hint */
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
                isl_diag3(c, K_DIAG_C_TYPE_SPELLING, at, written, diag_text(kl_), diag_text(kl_));
            }
        }
    }
    for (size_t d = 0; d < spec->dim_count; d++) {
        keel_slice_char t = spec->dims[d];
        while (t.len && t.ptr[0] == ' ') { t.ptr++; t.len--; }
        while (t.len && t.ptr[t.len - 1] == ' ') t.len--;
        long v = -1;
        bool known = isl_digits(t, &v);
        if (!known) {
            const Local *l = isl_find_local(c, t);
            const KSymbol *sym = l ? NULL : names_resolve(a->symbols, t);
            known = l ? l->is_constexpr && isl_digits(l->value, &v) : sym && sym->kind == K_SYM_CONSTANT && isl_digits(sym->value, &v);
        }
        if (!known) isl_diag3(c, K_DIAG_NONCONSTANT_DIM, at, t, spec->text, none);
        else if (v < 1) isl_diag3(c, K_DIAG_DIM_BELOW_ONE, at, t, spec->text, none);
    }
    const KSymbol *m = names_resolve(a->symbols, spec->modifier_name);
    const KAst *home = m && m->origin ? m->origin->ast : NULL;
    if (!home) return;
    const KAstNode *mn = isl_module_node(home);
    /* one value per `dim` of the module line (spec §4.3); the module's own bare name is its own instance */
    size_t dims = 0;
    for (size_t j = mn->dim_first; j < mn->dim_end; j++) if (isl_ident(home, j) && !isl_word(home, j, "dim")) dims++;
    if (home != a && dims != spec->dim_count) {
        Text want = { .ok = true }, got = { .ok = true };
        isl_put_uint(&want, dims);
        isl_put_uint(&got, spec->dim_count);
        keel_slice_char w = isl_keep(c, &want), g = isl_keep(c, &got);
        isl_diag3(c, K_DIAG_MODIFIER_DIMENSION_COUNT, at, spec->modifier_name, w, g);
    }
    size_t tags_ = 0;
    for (size_t j = mn->tags_first; j < mn->tags_end; j++) if (isl_ident(home, j)) tags_++;
    for (size_t k = 0; k < tags_ && k < spec->arg_count; k++) {
        const KSymbol *s = names_resolve(a->symbols, spec->args[k]);
        if (!s || s->kind != K_SYM_TAGS) isl_diag3(c, K_DIAG_UNDECLARED_TAGS, at, spec->args[k], spec->text, none);
    }
}

priv void isl_check_declarations(Ctx *c) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    const KAstNode *mod = isl_module_node(a);
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        bool named = n->name_first != n->name_end;
        /* visibility and storage (spec §4.1) */
        size_t name_at = named ? n->name_first : n->end;
        bool has_static = false, has_inline = false, has_pub = isl_word(a, n->first, "pub");
        bool has_typedef = false;
        for (size_t j = n->first; j < name_at && j < n->end; j++) {
            if (isl_word(a, j, "static")) has_static = true;
            if (isl_word(a, j, "inline")) has_inline = true;
            if (isl_word(a, j, "typedef")) has_typedef = true;
        }
        if (n->kind == K_AST_FUNCTION || n->kind == K_AST_VARIABLE) {
            if (has_pub && has_static && !has_inline) isl_diag3(c, K_DIAG_PUB_STATIC, isl_tok(a, n->first), none, none, none);
            if (isl_word(a, n->first, "static") && has_inline) isl_diag3(c, K_DIAG_INLINE_WITHOUT_VISIBILITY, isl_tok(a, n->first), none, none, none);
            if (n->kind == K_AST_FUNCTION && has_static && !has_inline && !has_pub && !isl_word(a, n->first, "priv"))
                isl_diag3(c, K_DIAG_STATIC_WITHOUT_VISIBILITY, isl_tok(a, n->first), none, none, none);
        }
        /* a `typedef` names a type that exists; a generic type is defined by `modifier` (spec §4.3, rule 15) */
        if (has_typedef && mod->dim_first != mod->type_end) {
            for (size_t j = n->first; j + 1 < n->end; j++) {
                if (!isl_word(a, j, "struct") && !isl_word(a, j, "union") && !isl_word(a, j, "enum")) continue;
                size_t b = j + 1;
                if (isl_ident(a, b) && !isl_punct(a, b, "{")) b++;      /* the tag */
                if (!isl_punct(a, b, "{")) continue;
                for (size_t k = b + 1; k < n->end; k++) {
                    if (!isl_ident(a, k)) continue;
                    for (size_t m = mod->dim_first; m < mod->type_end; m++)
                        if (isl_ident(a, m) && !isl_word(a, m, "dim") && !isl_word(a, m, "tags") && !isl_word(a, m, "type") &&
                            k_symtab_same_name(isl_tok(a, m), isl_tok(a, k))) {
                            isl_diag3(c, K_DIAG_TYPEDEF_AGGREGATE_OF_BINDER, isl_tok(a, k), isl_tok(a, k), none, none);
                            goto typedef_done;
                        }
                }
            }
        }
        typedef_done:;
        if ((n->kind == K_AST_TYPE || has_typedef) && has_static) isl_diag3(c, K_DIAG_STATIC_ON_TYPE, isl_tok(a, n->first), none, none, none);
        /* sets of tags (spec §4.9) */
        if (n->kind == K_AST_TAGS) {
            if (!named) { isl_diag3(c, K_DIAG_UNNAMED_TAGS, isl_tok(a, n->first), none, none, none); continue; }
            KTagsDecl t;
            if (isl_tags_decl(a, isl_tok(a, n->name_first), &t)) {
                if (!t.item_count) isl_diag3(c, K_DIAG_EMPTY_TAGS, isl_tok(a, n->name_first), isl_tok(a, n->name_first), none, none);
                if (t.has_values && !t.all_values)
                    isl_diag3(c, K_DIAG_PARTIAL_TAG_VALUES, isl_tok(a, n->name_first), isl_tok(a, n->name_first), none, none);
                for (size_t k = 0; k < t.item_count; k++) {
                    long v;
                    keel_slice_char val = t.values[k];
                    if (!val.len) continue;
                    if (val.ptr[0] == '-') { val.ptr++; val.len--; while (val.len && val.ptr[0] == ' ') { val.ptr++; val.len--; } }
                    const KSymbol *sym = isl_digits(val, &v) ? NULL : names_resolve(a->symbols, val);
                    if (!isl_digits(val, &v) && !(sym && sym->kind == K_SYM_CONSTANT))
                        isl_diag3(c, K_DIAG_NONCONSTANT_TAG_VALUE, t.items[k], t.values[k], t.items[k], none);
                }
            }
            for (size_t k = 0; k < i; k++) {
                const KAstNode *o = isl_node_at(a, k);
                if (o->kind == K_AST_TAGS && o->name_first != o->name_end &&
                    k_symtab_same_name(isl_tok(a, o->name_first), isl_tok(a, n->name_first))) {
                    isl_diag3(c, K_DIAG_DUPLICATE_TAGS_NAME, isl_tok(a, n->name_first), isl_tok(a, n->name_first), none, none);
                    break;
                }
            }
        }
        if (!named || n->kind == K_AST_IMPORT || n->kind == K_AST_IMPORT_C || n->kind == K_AST_MODULE ||
            n->kind == K_AST_INSTANCE)
            continue;
        KToken name = isl_tok(a, n->name_first);
        isl_check_name(c, name, true, n->kind == K_AST_FUNCTION);
        /* the module's parameters are not redeclared (spec §4.3) */
        for (size_t k = mod->dim_first; k < mod->type_end; k++)
            if (isl_ident(a, k) && k_symtab_same_name(isl_tok(a, k), name))
                isl_diag3(c, K_DIAG_PARAMETER_NAME_REUSE, name, name, none, none);
        /* a function with a `defer` returns through a temporary of the written
           return type, which the tokens before the name have to spell: not so
           when the name sits inside the declarator, `int (*f(void))[10]` */
        if (n->body_first != SIZE_MAX &&
            (isl_punct(a, n->name_first - 1, "(") || (isl_punct(a, n->name_first - 1, "*") && isl_punct(a, n->name_first - 2, "(")))) {
            bool deferred = false, valued = false;
            for (size_t j = n->body_first; j < n->body_end; j++) {
                if (isl_word(a, j, "defer")) deferred = true;
                if (isl_word(a, j, "return") && !isl_punct(a, j + 1, ";")) valued = true;
            }
            if (deferred && valued) isl_diag3(c, K_DIAG_HIDDEN_DECLARATOR, isl_tok(a, n->name_first), isl_tok(a, n->name_first), none, none);
        }
        if (n->kind != K_AST_FUNCTION) continue;
        check_type_params(c, n);
        /* a binder of dimension 0 is not a dimension of a vector (spec §4.2, rule 20) */
        for (size_t j = n->body_first; n->body_first != SIZE_MAX && j + 1 < n->body_end; j++)
            if (isl_ident(a, j) && isl_punct(a, j - 1, "[") && isl_punct(a, j + 1, "]") && isl_ident(a, j - 2) &&
                isl_c_declares(a, j - 2, n->body_first - 1) && isl_binder_of(a, n, isl_tok(a, j)))
                isl_diag3(c, K_DIAG_BINDER_AS_DIMENSION, isl_tok(a, j), isl_tok(a, j), none, none);
        check_protocol_body(c, n);
        Param p[K_PARAMS_MAX];
        size_t np = isl_params_of(a, n, p, K_PARAMS_MAX, NULL);
        /* two bodies of the same verb at the same arity (spec §4.4, rule 3):
           arity is the only thing that overloads a call, so the second body
           is never reachable; a draft (§2.2) paired with its one definition
           is not a second (achados 2026-11-30, matrix/overload_c_name) */
        if (n->body_first != SIZE_MAX && np != SIZE_MAX)
            for (size_t k = 0; k < i; k++) {
                const KAstNode *o = isl_node_at(a, k);
                if (o->kind != K_AST_FUNCTION || o->body_first == SIZE_MAX || o->name_first >= o->name_end ||
                    !k_symtab_same_name(isl_tok(a, o->name_first), name))
                    continue;
                Param op[K_PARAMS_MAX];
                size_t onp = isl_params_of(a, o, op, K_PARAMS_MAX, NULL);
                if (onp == np) {
                    isl_diag3(c, K_DIAG_DUPLICATE_VERB_ARITY, name, name, none, none);
                    break;
                }
            }
        for (size_t k = 0; np != SIZE_MAX && k < np; k++) {
            if (p[k].end <= p[k].first) continue;
            KToken pn = isl_tok(a, p[k].end - 1);
            if (isl_ident(a, p[k].end - 1) && !p[k].is_type) {      /* `type T` selects the instance (§4.4) */
                isl_check_name(c, pn, false, false);
                for (size_t m = mod->dim_first; m < mod->type_end; m++)
                    if (isl_ident(a, m) && k_symtab_same_name(isl_tok(a, m), pn))
                        isl_diag3(c, K_DIAG_PARAMETER_NAME_REUSE, pn, pn, none, none);
            }
            /* a `byref` instance by value (spec §4.3, rule 17) */
            Range r = isl_param_type(a, &p[k]);
            if (p[k].pointer || p[k].is_type || p[k].is_array || r.end <= r.first) continue;
            KLexer lexer;
            TKPpKind pp;
            KSpecifier spec;
            KToken next = {0};
            KToken first = isl_enter(a, r.first, &lexer, &pp);
            if (parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE &&
                isl_spec_byref(a, &spec))
                isl_diag3(c, K_DIAG_BYREF_PARAM, pn, pn, spec.text, none);
        }
    }
    /* the canonical names of the module's own declarations (spec §4.2) */
    keel_slice_char self = isl_range_text(a, (Range){ mod->name_first, mod->name_end });
    char names[96][K_SYMBOL_MAX];
    keel_slice_char whose[96];
    size_t nn = 0;
    for (size_t i = 0; i < a->symbols->len && nn < 96; i++) {
        const KSymbol *own = keel_buffer_KSymbol_ptr(a->symbols, i);
        if (!own->origin || !k_symtab_same_name(own->origin->name, self) || own->kind == K_SYM_MODULE) continue;
        char mine[K_TAGS_MAX_ITEMS + 1][K_SYMBOL_MAX];
        size_t nm = canonical_names(own, a, mine, K_TAGS_MAX_ITEMS + 1);
        bool told = false;
        for (size_t x = 0; x < nm && nn < 96; x++) {
            for (size_t y = 0; y < nn && !told; y++)
                if (!strcmp(names[y], mine[x]) && !k_symtab_same_name(whose[y], own->name)) {
                    Text t = { .ok = true };
                    isl_put_str(&t, mine[x]);
                    isl_diag3(c, K_DIAG_CANONICAL_NAME_COLLISION, own->name, isl_keep(c, &t), whose[y], own->name);
                    told = true;                        /* once per declaration */
                }
            memcpy(names[nn], mine[x], K_SYMBOL_MAX);
            whose[nn++] = own->name;
        }
    }
}

/* `constexpr T NAME = value;` (spec §4.2): the name is the token before the
   only `=` at the top (constexpr-name-missing), and the declaration is a
   scalar: no array declarator, no braces around the value (nonscalar-constexpr).
   The type between `constexpr` and the name is opaque, but a well-formed scalar
   type holds at most one token that is not a C keyword (its own name, or none
   when the type is bare C keywords, as in `unsigned long`); a second one *(desde
   0.4.1)* is a competing name candidate, not part of the type — the stray token
   that made `constexpr i32 BIAS zzz = 2;` silently take `zzz`, not `BIAS`, and
   emit C that only the C compiler refused (achados 2026-11-25, A2). */
priv void isl_check_constexpr(Ctx *c, size_t kw, size_t end) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t eq = SIZE_MAX, depth = 0;
    for (size_t j = kw + 1; j < end && !(depth == 0 && isl_punct(a, j, ";")); j++) {
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{")) depth++;
        else if (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}")) depth--;
        else if (!depth && isl_punct(a, j, "=")) { eq = j; break; }
    }
    if (eq == SIZE_MAX) return;
    if (isl_punct(a, eq - 1, "]") || isl_punct(a, eq + 1, "{")) {
        isl_diag3(c, K_DIAG_NONSCALAR_CONSTEXPR, isl_tok(a, kw), none, none, none);
        return;
    }
    bool missing = !isl_ident(a, eq - 1);
    bool ambiguous = false;
    if (!missing) {
        /* the type is zero or more C keywords and at most one identifier of its
         * own; a second one before the name means two tokens compete for it */
        bool seen = false;
        for (size_t j = kw + 1; j < eq - 1 && !ambiguous; j++)
            if (isl_ident(a, j)) { if (seen) ambiguous = true; seen = true; }
    }
    if (missing || ambiguous)
        isl_diag3(c, K_DIAG_CONSTEXPR_NAME_MISSING, isl_tok(a, eq - 1), isl_tok(a, eq - 1), none, none);
}

/* ---- protocol declarations (spec §5.1, rules 5 and 7) ------------------ */

/* the protocol declared as `name` where `home` sees it, and the AST it is in */
priv const KAstNode *protocol_node(const KAst *home, keel_slice_char name, const KAst **where) {
    *where = home;
    const KSymbol *s = home->symbols ? k_symtab_lookup(home->symbols, name) : NULL;
    if (s && s->origin && s->origin->ast) *where = s->origin->ast;
    for (size_t i = 0; i < (*where)->nodes.len; i++) {
        const KAstNode *n = isl_node_at(*where, i);
        if (n->kind == K_AST_PROTOCOL && k_symtab_same_name(isl_tok(*where, n->name_first), name)) return n;
    }
    return NULL;
}

priv bool raw_protocol(const KAst *where, const KAstNode *n, KProtocolDecl *out) {
    size_t kw = n->first;
    while (kw < n->name_first && !isl_word(where, kw, "protocol")) kw++;
    KToken t = isl_tok(where, kw);
    KLexer lexer;
    TKPpKind pp;
    lexer_init(&lexer, (keel_slice_char){ (size_t)(where->source.ptr + where->source.len - t.ptr), (char *)t.ptr }, NULL);
    KToken first = lexer_next(&lexer, &pp), next;
    KSymbol scratch[2];
    KSymbolTable none;
    k_symtab_init(&none, scratch, 2);
    return parser_decls_decl_protocol(&lexer, first, &none, out, &next, &pp);
}

/* whether the composition under `name` reaches `target` again */
priv bool reaches(const KAst *home, keel_slice_char name, keel_slice_char target, int depth) {
    if (depth > 8) return true;
    const KAst *where;
    const KAstNode *n = protocol_node(home, name, &where);
    KProtocolDecl pd;
    if (!n || !raw_protocol(where, n, &pd)) return false;
    for (size_t k = 0; k < pd.component_count; k++)
        if (k_symtab_same_name(pd.components[k], target) || reaches(where, pd.components[k], target, depth + 1)) return true;
    return false;
}

priv void isl_check_protocols(Ctx *c) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_PROTOCOL) continue;
        KProtocolDecl pd;
        if (!raw_protocol(a, n, &pd)) continue;
        bool sound = true;
        for (size_t k = 0; k < pd.component_count; k++) {
            const KAst *where;
            if (!protocol_node(a, pd.components[k], &where)) {
                isl_diag3(c, K_DIAG_UNKNOWN_PROTOCOL, pd.components[k], pd.components[k], none, none);
                sound = false;
            } else if (reaches(a, pd.components[k], pd.name, 0) || k_symtab_same_name(pd.components[k], pd.name)) {
                isl_diag3(c, K_DIAG_CIRCULAR_PROTOCOL, pd.components[k], pd.name, pd.components[k], none);
                sound = false;
            }
        }
        /* an associated type that no verb mentions binds nothing (rule 5) */
        for (size_t k = 0; k < pd.assoc_count; k++) {
            size_t uses = 0;
            for (size_t j = n->name_end; j < n->end; j++)
                if (isl_ident(a, j) && k_symtab_same_name(isl_tok(a, j), pd.assoc[k]) && !isl_word(a, j - 1, "type")) uses++;
            if (!uses) isl_diag3(c, K_DIAG_ASSOCIATED_TYPE_UNBOUND, pd.assoc[k], pd.assoc[k], pd.name, none);
        }
        if (!sound) continue;
        KProtocolDecl all;
        if (!isl_protocol_decl(c, a, pd.name, &all, 0)) continue;
        /* the union of the components: one signature per name and arity (rule 7) */
        for (size_t x = 0; x < all.verb_count; x++)
            for (size_t y = x + 1; y < all.verb_count; y++) {
                const KProtocolVerb *p = &all.verbs[x], *q = &all.verbs[y];
                if (!k_symtab_same_name(p->name, q->name) || p->arity != q->arity) continue;
                bool differ = p->receiver != q->receiver || p->result_role != q->result_role ||
                              !k_symtab_same_name(p->returns, q->returns);
                for (size_t r = 0; r < p->arity && r < K_PROTOCOL_MAX_PARAMS; r++) if (p->roles[r] != q->roles[r]) differ = true;
                if (differ) {
                    isl_diag3(c, K_DIAG_PROTOCOL_VERB_CONFLICT, isl_tok(a, n->name_first), p->name, pd.name, none);
                    x = all.verb_count;
                    break;
                }
            }
    }
}

/* ---- parameters `type` and over a protocol (spec §4.4, §4.14) --------- */

/* Spec §4.4, rules 10 to 18. A `type X` that names a `type` parameter of the
   module selects the instance, and then every one of them is named
   (partial-instance-selection); any other is erased: its name is no known
   type (type-param-shadows-type), and it only stands as `X *` in the
   signature and in `sizeof(X)` or `alignof(X)` in the body
   (type-param-outside-size). */
priv void check_type_params(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    const KAstNode *mod = isl_module_node(a);
    Param p[K_PARAMS_MAX];
    size_t np = isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX) return;
    bool selects = false, covered[8] = {0};
    for (size_t k = 0; k < np; k++) {
        if (!p[k].is_type) continue;
        KToken x = isl_tok(a, p[k].end - 1);
        size_t b = 0;
        bool binder = false;
        for (size_t j = mod->type_first; j < mod->type_end; j++) {
            if (!isl_ident(a, j)) continue;
            if (k_symtab_same_name(isl_tok(a, j), x)) { binder = true; if (b < 8) covered[b] = true; }
            b++;
        }
        if (binder) { selects = true; continue; }
        const KSymbol *s = names_resolve(a->symbols, x);
        if (names_primitive(x) || (s && (s->kind == K_SYM_TYPE || s->kind == K_SYM_MODIFIER || s->kind == K_SYM_TAGS))) {
            isl_diag3(c, K_DIAG_TYPE_PARAM_SHADOWS_TYPE, x, x, none, none);
            continue;
        }
        size_t end = fn->body_end != SIZE_MAX ? fn->body_end : fn->end;
        for (size_t j = fn->first; j < end; j++) {
            if (j == p[k].end - 1 || !isl_ident(a, j) || !k_symtab_same_name(isl_tok(a, j), x)) continue;
            bool body = fn->body_first != SIZE_MAX && j > fn->body_first;
            bool ok = body ? (isl_punct(a, j - 1, "(") && isl_punct(a, j + 1, ")") &&
                              (isl_word(a, j - 2, "sizeof") || isl_word(a, j - 2, "alignof") || isl_word(a, j - 2, "_Alignof")))
                           : isl_punct(a, j + 1, "*");
            if (ok && body) {
                size_t open = j;
                for (size_t depth = 0; open > fn->body_first; open--) {
                    if (isl_punct(a, open, "]")) depth++;
                    else if (isl_punct(a, open, "[")) { if (!depth) { ok = false; break; } depth--; }
                    else if (isl_punct(a, open, ";") || isl_punct(a, open, "{")) break;
                }
            }
            if (!ok) { isl_diag3(c, K_DIAG_TYPE_PARAM_OUTSIDE_SIZE, isl_tok(a, j), x, x, x); break; }
        }
    }
    if (!selects) return;
    size_t b = 0;
    bool partial = mod->dim_first != mod->dim_end || mod->tags_first != mod->tags_end;
    for (size_t j = mod->type_first; j < mod->type_end; j++)
        if (isl_ident(a, j)) { if (b < 8 && !covered[b]) partial = true; b++; }
    if (partial) isl_diag3(c, K_DIAG_PARTIAL_INSTANCE_SELECTION, isl_tok(a, fn->name_first), isl_tok(a, fn->name_first), none, none);
}

/* Spec §4.14: in a function over a protocol, a verb called on the parameter
   is one the protocol requires (verb-not-in-protocol). */
priv void check_protocol_body(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    Param p[K_PARAMS_MAX];
    size_t np = isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX || fn->body_first == SIZE_MAX) return;
    for (size_t k = 0; k < np; k++) {
        if (!p[k].is_protocol) continue;
        KProtocolDecl pd;
        if (!isl_protocol_decl(c, a, p[k].base, &pd, 0)) continue;
        KToken x = isl_tok(a, p[k].end - 1);
        for (size_t j = fn->body_first; j < fn->body_end; j++) {
            if (!isl_ident(a, j) || !isl_punct(a, j + 1, "(") || isl_punct(a, j - 1, ".") || isl_punct(a, j - 1, "->")) continue;
            size_t arg = j + 2;
            while (isl_punct(a, arg, "&") || isl_punct(a, arg, "*")) arg++;
            if (!k_symtab_same_name(isl_tok(a, arg), x) || !(isl_punct(a, arg + 1, ",") || isl_punct(a, arg + 1, ")"))) continue;
            size_t close = isl_close_paren(a, j + 1, fn->body_end);
            Range first;
            size_t arity = close == SIZE_MAX ? 0 : isl_call_args(a, j + 1, close, &first);
            bool known = false;
            for (size_t v = 0; v < pd.verb_count; v++)
                if (k_symtab_same_name(pd.verbs[v].name, isl_tok(a, j)) && pd.verbs[v].arity == arity) known = true;
            if (!known) isl_diag3(c, K_DIAG_VERB_NOT_IN_PROTOCOL, isl_tok(a, j), isl_tok(a, j), p[k].base, (keel_slice_char){0});
        }
    }
}

/* the '}' that closes the block opened at `open` (keel-spec §2.4: a group
   between `open` and its close is counted once, not once per alternative) */
priv size_t block_end(const KAst *a, size_t open, size_t end) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_BRACE);
    for (size_t j = open; j < end; j++) {
        KLexeme l = *keel_buffer_KLexeme_ptr(&a->tokens, j);
        group_depth_feed(&gd, l.token, l.pp_kind);
        if (gd.depth == 0 && isl_punct(a, j, "}")) return j;
    }
    return end;
}

/* Spec §4.6, rule 9: an outside jump does not enter a scope over a `defer`
   registered in it — a `goto` to a label after the defer, from outside the
   block, or a `case`/`default` after a defer in the body of a `switch`
   (jump-over-defer). */
priv void isl_check_jumps(Ctx *c, const KAstNode *fn) {
    KAst *a = c->ast;
    if (fn->body_first == SIZE_MAX) return;
    for (size_t d = fn->body_first; d < fn->body_end; d++) {
        if (!isl_word(a, d, "defer")) continue;
        size_t open = isl_enclosing_brace(a, fn->body_first, d);
        if (open == SIZE_MAX) continue;
        size_t close = block_end(a, open, fn->body_end);
        const char *ctl = isl_control_before(a, fn->body_first, open);
        bool sw = ctl && !strcmp(ctl, "switch");
        for (size_t j = d + 1; j < close; j++) {
            if (isl_enclosing_brace(a, fn->body_first, j) != open) continue;      /* directly in the block */
            if (sw && (isl_word(a, j, "case") || (isl_word(a, j, "default") && isl_punct(a, j + 1, ":")))) {
                isl_diag3(c, K_DIAG_JUMP_OVER_DEFER, isl_tok(a, j), isl_tok(a, j), (keel_slice_char){0}, (keel_slice_char){0});
                continue;
            }
            if (!isl_ident(a, j) || !isl_punct(a, j + 1, ":") || isl_punct(a, j + 2, ":")) continue;
            if (!(isl_punct(a, j - 1, ";") || isl_punct(a, j - 1, "{") || isl_punct(a, j - 1, "}"))) continue;
            for (size_t g = fn->body_first; g + 1 < fn->body_end; g++)
                if (isl_word(a, g, "goto") && k_symtab_same_name(isl_tok(a, g + 1), isl_tok(a, j)) && (g < open || g > close))
                    isl_diag3(c, K_DIAG_JUMP_OVER_DEFER, isl_tok(a, g), isl_tok(a, j), (keel_slice_char){0}, (keel_slice_char){0});
        }
    }
}

/* ---- layout (backend §4.3.1) ------------------------------------------- */

/* whether a modifier of `home` holds a field of binder `b` by value */
priv bool binder_by_value(const KAst *home, keel_slice_char b) {
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *m = isl_node_at(home, i);
        if (m->kind != K_AST_MODIFIER || m->body_first == SIZE_MAX) continue;
        for (size_t j = m->body_first; j + 1 < m->body_end; j++)
            if (k_symtab_same_name(isl_tok(home, j), b) && isl_ident(home, j + 1) &&
                (j == m->body_first || isl_punct(home, j - 1, ";") || isl_punct(home, j - 1, "{")))
                return true;
    }
    return false;
}

/* whether the type written as `text` holds `target` by value, through the
   fields by value of the modifiers it applies */
priv bool holds(const KAst *a, keel_slice_char text, keel_slice_char target, Text *chain, int depth) {
    if (depth > 8) return false;
    KLexer lexer;
    TKPpKind pp;
    KSpecifier spec;
    KToken next = {0};
    KToken first = isl_enter_text(text, &lexer, &pp);
    if (token_spelled(first, "struct")) first = lexer_next(&lexer, &pp);
    if (!first.len || !token_is_ident(first)) return false;
    if (!parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) || spec.kind == K_SPEC_NONE)
        return k_symtab_same_name(first, target);
    if (spec.kind == K_SPEC_NAMED_TYPE) return k_symtab_same_name(spec.type_name, target);
    const KSymbol *m = names_resolve(a->symbols, spec.modifier_name);
    const KAst *home = m && m->origin ? m->origin->ast : NULL;
    if (!home) return false;
    keel_slice_char binders[8];
    size_t nb = isl_binders_of(home, binders);
    for (size_t k = 0; k < nb && k < spec.arg_count; k++)
        if (binder_by_value(home, binders[k]) && holds(a, spec.args[k], target, chain, depth + 1)) {
            isl_put_str(chain, " \xe2\x86\x92 ");
            isl_put(chain, spec.text.ptr, spec.text.len);
            return true;
        }
    return false;
}

/* a struct of the file that holds itself by value through an instance of a
   modifier: a type of infinite size (layout-cycle) */
priv void isl_check_layout(Ctx *c) {
    KAst *a = c->ast;
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_TYPE || n->body_first == SIZE_MAX || n->name_first == n->name_end) continue;
        KToken self = isl_tok(a, n->name_first);
        for (size_t f = n->body_first; f < n->body_end; ) {
            size_t e = f, depth = 0;
            while (e < n->body_end && !(depth == 0 && isl_punct(a, e, ";"))) {
                if (isl_punct(a, e, "(") || isl_punct(a, e, "[") || isl_punct(a, e, "{")) depth++;
                else if (isl_punct(a, e, ")") || isl_punct(a, e, "]") || isl_punct(a, e, "}")) depth--;
                e++;
            }
            size_t start = f;
            if (isl_punct(a, start, "{")) start++;
            KLexer lexer;
            TKPpKind pp;
            KSpecifier spec;
            KToken next = {0};
            KToken first = start < e ? isl_enter(a, start, &lexer, &pp) : (KToken){0};
            if (first.len && token_is_ident(first) &&
                parser_declarator_known_type(&lexer, first, a->symbols, &spec, &next, &pp) && spec.kind == K_SPEC_MODIFIER &&
                !token_is_punct(next, "*")) {
                Text chain = { .ok = true };
                if (holds(a, spec.text, self, &chain, 0)) {
                    Text all = { .ok = true };
                    isl_put(&all, self.ptr, self.len);
                    isl_put(&all, chain.s, chain.n);
                    isl_put_str(&all, " \xe2\x86\x92 ");
                    isl_put(&all, self.ptr, self.len);
                    isl_diag3(c, K_DIAG_LAYOUT_CYCLE, first, isl_keep(c, &all), (keel_slice_char){0}, (keel_slice_char){0});
                }
            }
            f = e + 1;
        }
    }
}

/* ---- stage 4b: array, array-index, index, range-index ------------------ */

/* decl-array (spec §2.2, §4.2) at the `array` word `i`: one island per declared
   name, with the dimensions as written, and the name known as an array from
   there on. Returns the last token of the element type, which is not a
   declaration of its own: the caller skips to it. */
priv size_t isl_array_decl(Ctx *c, size_t i, bool signature) {
    KAst *a = c->ast;
    if (i + 1 >= a->tokens.len) return i;
    KLexer lexer;
    TKPpKind pp;
    KToken next = {0}, first = isl_enter(a, i + 1, &lexer, &pp);
    keel_slice_char element;
    if (!parser_declarator_argument(&lexer, first, a->symbols, &element, &next, &pp)) return i;
    size_t last = isl_index_at(a, i + 1, next.len ? next.ptr : a->source.ptr + a->source.len) - 1;

    /* a keel element type is a use like any other; the declarators follow it */
    KLexer look;
    KSpecifier spec;
    KToken after_type = {0}, head = isl_enter(a, i + 1, &look, &pp);
    if (token_is_ident(head) && parser_declarator_known_type(&look, head, a->symbols, &spec, &after_type, &pp) &&
        spec.kind != K_SPEC_NONE)
        isl_declaration(c, i + 1, &spec, &look, after_type, signature, false);

    const char *source_end = a->source.ptr + a->source.len;
    for (KToken d = next; d.len; ) {
        KDeclarator decl;
        KToken after;
        if (!(token_is_punct(d, "*") || token_is_ident(d))) break;
        if (!parser_declarator_scan(&lexer, d, &decl, &after, &pp) || !decl.name.len ||
            !decl.has_array_suffix || decl.parenthesized) break;
        const char *dims = decl.name.ptr + decl.name.len, *end = after.len ? after.ptr : source_end;
        Text t = { .ok = true };
        isl_put(&t, decl.name.ptr, decl.name.len);
        isl_put_str(&t, " ");
        isl_put_source(&t, dims, end);
        isl_emit(c, K_ISLAND_ARRAY, i, &t);
        if (signature) {
            /* a parameter names its dimension 0 with a binder, or is not one-dimensional (spec §4.2, item 19) */
            const char *p = dims, *q = end;
            while (p < q && (*p == ' ' || *p == '[')) p++;
            bool empty = p < q && *p == ']';
            bool binder_written = q - p >= 6 && !memcmp(p, "size_t", 6);
            if (empty)
                isl_diag3(c, K_DIAG_ARRAY_PARAMETER_WITHOUT_DIMENSION, decl.name, decl.name, (keel_slice_char){0},
                      (keel_slice_char){0});
            else if (isl_rank_of(dims, end) == 1 && !binder_written)
                isl_diag3(c, K_DIAG_ARRAY_1D_AS_PARAMETER, decl.name, decl.name, (keel_slice_char){ (size_t)(end - dims), (char *)dims },
                      (keel_slice_char){0});
        }
        isl_add_local(c, (Local){ .name = decl.name, .pointers = decl.pointer_depth + 1,
                              .decl_at = isl_index_at(a, i, decl.name.ptr), .rank = isl_rank_of(dims, end),
                              .element = element, .dims = { (size_t)(end - dims), (char *)dims },
                              /* an automatic `array` is a local origin (spec §4.12, rule 3) */
                              .local_origin = !signature && c->depth > 0 && !(i > 0 && isl_word(a, i - 1, "static")) });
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

/* `x[a..b]` with both limits known decimals and a start above the end */
priv void check_inverted(Ctx *c, KToken name, size_t open, size_t range, size_t close) {
    const KAst *a = c->ast;
    long low, high;
    if (range > open + 1 && range + 1 < close &&
        isl_decimal_of(c, (Range){ open + 1, range }, &low) && isl_decimal_of(c, (Range){ range + 1, close }, &high) &&
        low > high + (token_is_inclusive_dots(isl_tok(a, range)) ? 1 : 0))   /* `a..=b` is [a, b+1) */
        isl_diag3(c, K_DIAG_INVERTED_RANGE_INDEX, name,
              (keel_slice_char){ (size_t)(isl_tok(a, close).ptr - isl_tok(a, open).ptr) - 1, isl_tok(a, open).ptr + 1 },
              (keel_slice_char){0}, (keel_slice_char){0});
}

/* `<type symbol>_<verb><suffix>` for a container and a call of `arity` arguments,
   object included; `adapt` says the object takes an `&`. */
priv bool isl_container_verb_in(const char *prefix, const KType *k, const KAst *home, keel_slice_char verb, size_t arity, Text *tx,
                           bool *adapt) {
    Sig sig = isl_find_verb(home, verb, arity);
    if (!sig.found || !*prefix) return false;
    isl_put_str(tx, prefix);
    isl_put_str(tx, "_");
    isl_put(tx, verb.ptr, verb.len);
    /* the vector accessor (rank suffix) is reached by call_core; the index form of a
       `dim` modifier does not come here (§5.3.1) */
    if (sig.rank_binder >= 0) return false;
    if (sig.overloaded && arity > 1) isl_put_uint(tx, arity - 1);
    if (sig.n && sig.p[0].pointer && k->pointers == 0 && k->lvalue) *adapt = true;
    return true;
}

priv bool isl_container_verb(const KType *k, const KAst *home, keel_slice_char verb, size_t arity, Text *tx,
                           bool *adapt) {
    return isl_container_verb_in(k->symbol, k, home, verb, arity, tx, adapt);
}

/* One bracket group after the path [i, open): the islands of `x[…]`, where the
   container is any expression this pass can type (spec §2.2). An `array` takes
   its indices as they come, in one bracket or several; a modifier's container
   goes through `ptr`, or the verb of range-index. Returns the token after what
   it consumed. */
priv size_t index_group(Ctx *c, size_t i, size_t open, bool *any) {
    KAst *a = c->ast;
    size_t close = isl_close_bracket(a, open, a->tokens.len);
    if (close == SIZE_MAX) return a->tokens.len;
    KToken name = isl_tok(a, i);
    int t = isl_type_of(c, (Range){ i, open });
    if (t < 0) return close + 1;
    const KType *k = isl_kt(c, t);
    if (k->c_rank > 0) return close + 1;         /* C's own index, over an array of containers */
    keel_slice_char path = { (size_t)(isl_tok(a, open - 1).ptr + isl_tok(a, open - 1).len - name.ptr), name.ptr };
    keel_slice_char none = {0};

    size_t commas = 0, range = SIZE_MAX, depth = 0;
    for (size_t j = open + 1; j < close; j++) {
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{")) depth++;
        else if (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}")) depth--;
        else if (depth == 0 && isl_punct(a, j, ",")) commas++;
        else if (depth == 0 && isl_punct(a, j, "..") && range == SIZE_MAX) range = j;
    }

    /* an open end reads the container twice (spec §4.5, item 9): the path before
       it may not hold an index — `x[i][a..]` — for the read would repeat it */
    for (size_t o = close + 1; range == SIZE_MAX && isl_punct(a, o, "["); ) {
        size_t next = isl_close_bracket(a, o, a->tokens.len);
        if (next == SIZE_MAX) break;
        for (size_t j = o + 1, d = 0; j < next; j++) {
            if (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{")) d++;
            else if (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}")) d--;
            else if (d == 0 && isl_punct(a, j, "..") && j > o + 1 && j + 1 == next)
                isl_diag3(c, K_DIAG_OPEN_RANGE_INDEX_ON_COMPLEX_PATH, name,
                      (keel_slice_char){ (size_t)(isl_tok(a, next).ptr - isl_tok(a, o).ptr) + 1, isl_tok(a, o).ptr }, none, none);
        }
        o = next + 1;
    }

    Text tx = { .ok = true };
    if (k->kind == KT_ARRAY) {
        if (range != SIZE_MAX) {
            /* `x[a..b]` over an `array` is the `as_slice` of `keel.array`: the element
               gives the instance, and dimension 0 comes from the table (spec §4.5) */
            check_inverted(c, name, open, range, close);
            const char *elem = isl_kt_symbol(c, k->elem);
            if (commas || !*elem) return close + 1;
            keel_slice_char group = { (size_t)(isl_tok(a, close).ptr - isl_tok(a, open).ptr) + 1, isl_tok(a, open).ptr };
            if (k->rank > 1) {
                isl_diag3(c, K_DIAG_FLAT_VIEW_OF_N_DIM_ARRAY, name, diag_text("as_slice"), group, k->dims);
                return close + 1;
            }
            const KModule *am = isl_module_by_name(a->symbols, "keel.array");
            Sig sig = am && isl_ast_of(c, am) ? isl_find_verb(isl_ast_of(c, am), diag_text("as_slice"), 3) : (Sig){0};
            if (!sig.found) {
                isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, name, path, diag_text("Sliceable"), diag_text("length, as_slice"));
                return close + 1;
            }
            /* the call takes the instance `keel.array <elem>`, as a verb of keel.array does
               (parser/islands.k): its headers belong to the closure, or the .c does not compile */
            int inst = isl_kt_new(c);
            if (inst >= 0) {
                isl_kt(c, inst)->kind = KT_MODIFIER;
                isl_kt(c, inst)->module = am;
                isl_kt(c, inst)->argc = 1;
                isl_kt(c, inst)->arg[0] = k->elem;
                Text own = { .ok = true };
                isl_put_module_prefix(&own, isl_ast_of(c, am));
                isl_put_str(&own, "_");
                isl_put_str(&own, elem);
                if (own.ok && own.n < K_SYMBOL_MAX) {
                    own.s[own.n] = 0;
                    isl_record_seed(c, inst, own.s, K_CLOSURE_INSTANCE, am);
                }
            }
            bool high = range + 1 < close;
            isl_put(&tx, path.ptr, path.len);
            isl_put_str(&tx, " ");
            isl_put_source(&tx, isl_tok(a, open).ptr + 1, isl_tok(a, close).ptr);
            isl_put_str(&tx, " \xe2\x86\x92 ");
            isl_put_module_prefix(&tx, isl_ast_of(c, am));
            isl_put_str(&tx, "_");
            isl_put_str(&tx, elem);
            isl_put_str(&tx, sig.overloaded ? "_as_slice2" : "_as_slice");
            if (!high) isl_put_str(&tx, " core");         /* the limit is keel.length(x) */
            isl_put_str(&tx, " dim:1");
            *any = isl_emit(c, K_ISLAND_RANGE_INDEX, i, &tx) || *any;
            return close + 1;
        }
        Range idx[8];
        size_t indices = 0, last = close;
        for (size_t o = open; isl_punct(a, o, "[") && indices < (size_t)k->rank; ) {
            size_t cl = isl_close_bracket(a, o, a->tokens.len);
            if (cl == SIZE_MAX) break;
            size_t st = o + 1, d = 0;
            for (size_t m = o + 1; m <= cl; m++) {
                if (isl_punct(a, m, "(") || isl_punct(a, m, "[") || isl_punct(a, m, "{")) d++;
                else if (m < cl && (isl_punct(a, m, ")") || isl_punct(a, m, "]") || isl_punct(a, m, "}"))) d--;
                else if (m == cl || (d == 0 && isl_punct(a, m, ","))) {
                    if (indices < 8) idx[indices] = (Range){ st, m };
                    indices++;
                    st = m + 1;
                }
            }
            last = cl;
            o = cl + 1;
        }
        isl_put(&tx, path.ptr, path.len);
        isl_put_str(&tx, " rank ");
        isl_put_uint(&tx, indices);
        if (indices < (size_t)k->rank) isl_diag3(c, K_DIAG_PARTIAL_ARRAY_INDEX, name, k->dims, none, none);
        long dims[8];
        size_t known = isl_dims_of(c, k->dims, dims);
        for (size_t n = 0; n < indices && n < known && n < 8; n++) {
            long v;
            if (dims[n] >= 0 && isl_decimal_of(c, idx[n], &v) && v >= dims[n])
                isl_diag3(c, K_DIAG_ARRAY_INDEX_ABOVE_DIMENSION, isl_tok(a, idx[n].first), isl_range_text(a, idx[n]), k->dims, none);
        }
        *any = isl_emit(c, K_ISLAND_ARRAY_INDEX, i, &tx) || *any;
        return last + 1;
    }

    if (k->kind != KT_MODIFIER || !k->module) return close + 1;
    const KAst *home = isl_ast_of(c, k->module);
    if (!home || close == open + 1) return close + 1;
    /* full-rank accessor: §5.3.1. A range-index has one dimension whatever the module's
       `dim` (spec §4.5), and its verb is `as_slice`; an index over a `dim` module is the
       full-rank accessor: `x[i, j]` is `*ptr_N(x, (size_t[N]){i, j})`, and a lone index
       stays aside (its brackets are C's) */
    const KAstNode *hm = isl_module_node(home);
    size_t dims = 0;
    for (size_t j = hm->dim_first; j < hm->dim_end; j++)
        if (isl_ident(home, j) && !isl_word(home, j, "dim")) dims++;
    if (range == SIZE_MAX && dims && !commas) return close + 1;
    keel_slice_char text = { (size_t)(isl_tok(a, close).ptr - isl_tok(a, open).ptr) + 1, isl_tok(a, open).ptr };
    bool adapt = false;
    /* a container declared by the name of a `typedef`: its verbs are the first module of the chain of
       names that declares the whole protocol (spec §5.1, rule 3) */
    IslChain ch = { .home = home };
    const char *prefix = k->symbol;
    if (!dims && k->via) {
        static const char *const idx[] = { "IndexPtr" }, *const slc[] = { "Sliceable" };
        int r = isl_chain_search(c, k->via, t, range == SIZE_MAX ? idx : slc, 1, (Range){ i, open }, &ch);
        if (r < 0) return close + 1;
        if (r > 0) { prefix = ch.verbs; home = ch.home; }
    }
    isl_put(&tx, path.ptr, path.len);
    if (range == SIZE_MAX && dims) {
        /* the vector accessor `ptr(x, size_t idx[static N])`, N the instance's `dim` and the
           number of indices written (spec §4.5, item 1; the symbol takes the rank suffix) */
        Sig sig = isl_find_verb(home, diag_text("ptr"), 2);
        isl_put_str(&tx, " \xe2\x86\x92 ");
        isl_put_str(&tx, k->symbol);
        isl_put_str(&tx, "_ptr");
        /* the suffix is `_<N>`, N the value of the instance's dimension that sizes the vector:
           the indices written must be as many */
        Text sfx = { .ok = true };
        size_t rank = 0, digits = 0;
        bool fits = sig.found && sig.rank_binder >= 0 && *k->symbol && isl_put_verb_suffix(c, k, &sig, 2, &sfx) && sfx.ok;
        for (size_t d = 1; fits && d < sfx.n; d++, digits++) rank = rank * 10 + (size_t)(sfx.s[d] - '0');
        if (!fits || !digits || rank != commas + 1) {
            isl_diag3(c, K_DIAG_NO_PTR_FOR_ARITY, name, path, text, none);
            return close + 1;
        }
        isl_put(&tx, sfx.s, sfx.n);
        if (sig.n && sig.p[0].pointer && k->pointers == 0 && k->lvalue) adapt = true;
    } else if (range == SIZE_MAX) {
        /* x[i] is *ptr(x, i); x[i, j] is *ptr(x, idx) with a vector of indices, and a
           module with no `dim` declares none (spec §4.5, item 1) */
        isl_put_str(&tx, " \xe2\x86\x92 ");
        if (commas || !isl_container_verb_in(prefix, k, home, diag_text("ptr"), 2, &tx, &adapt)) {
            isl_diag3(c, K_DIAG_NO_PTR_FOR_ARITY, name, path, text, none);
            return close + 1;
        }
    } else {
        /* x[a..b] is as_slice(x, a, b) of the module of the container's type, and the
           open ends read `length` (spec §4.5, items 5 and 6) */
        if (commas) return close + 1;
        check_inverted(c, name, open, range, close);
        bool high = range + 1 < close;
        isl_put_str(&tx, " ");
        isl_put_source(&tx, isl_tok(a, open).ptr + 1, isl_tok(a, close).ptr);
        isl_put_str(&tx, " \xe2\x86\x92 ");
        bool ignored = false;
        if (!isl_container_verb_in(prefix, k, home, diag_text("as_slice"), 3, &tx, &adapt) ||
            (!high && (isl_put_str(&tx, " "), !isl_container_verb_in(prefix, k, home, diag_text("length"), 1, &tx, &ignored)))) {
            isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, name, path, diag_text("Sliceable"), diag_text("length, as_slice"));
            return close + 1;
        }
    }
    if (adapt) isl_put_str(&tx, " &1");
    /* the verb is the container's instance's, which the file may never write: a field of a type of
       another module, or a container of a generic's instance */
    if (k->kind == KT_MODIFIER && *k->symbol) isl_record_seed(c, t, k->symbol, K_CLOSURE_INSTANCE, k->module);
    *any = isl_emit(c, range == SIZE_MAX ? K_ISLAND_INDEX : K_ISLAND_RANGE_INDEX, i, &tx) || *any;
    return close + 1;
}

/* `x[`, `x.f[`, `x->f[i][j]`: every index or range-index over a container this
   pass can type is an island, even when the emission is the written text (spec
   §2.3). True when one was printed. */
priv bool isl_path_forms(Ctx *c, size_t i) {
    KAst *a = c->ast;
    const Local *head = isl_find_local(c, isl_tok(a, i));
    if (!head || head->decl_at == i) return false;      /* not ours, or the declarator's own brackets */
    return path_groups(c, i, i + 1);
}

/* the bracket groups of the path that starts at token i, from token j on: the name, or the call, is before it */
priv bool path_groups(Ctx *c, size_t i, size_t j) {
    KAst *a = c->ast;
    bool any = false;
    for (;;) {
        if ((isl_punct(a, j, ".") || isl_punct(a, j, "->")) && isl_ident(a, j + 1)) { j += 2; continue; }
        if (!isl_punct(a, j, "[")) break;
        isl_resolution_begin(c);
        size_t past = isl_column_access(c, i, j, &any);
        j = past ? past : index_group(c, i, j, &any);
        isl_resolution_end(c);
    }
    return any;
}

priv bool isl_signature_of(const KAstNode *n, size_t i) {
    return n->body_first != SIZE_MAX ? i < n->body_first : n->kind == K_AST_FUNCTION;
}

/* `constexpr T NAME = value;` in a block: the name is the identifier just before
   the `=` (spec §4.2), and the value is what keel reads if it needs the number */
priv void isl_block_constexpr(Ctx *c, size_t i) {
    const KAst *a = c->ast;
    for (size_t j = i + 1; j < a->tokens.len && !isl_punct(a, j, ";"); j++) {
        if (!isl_punct(a, j, "=") || !isl_ident(a, j - 1)) continue;
        size_t end = j + 1;
        while (end < a->tokens.len && !isl_punct(a, end, ";")) end++;
        isl_add_local(c, (Local){ .name = isl_tok(a, j - 1), .decl_at = j - 1, .is_constexpr = true,
                              .value = isl_range_text(a, (Range){ j + 1, end }) });
        return;
    }
}

priv bool isl_assignment_op(const KAst *a, size_t i) {
    static const char *const ops[] = { "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "++", "--" };
    for (size_t k = 0; k < sizeof ops / sizeof *ops; k++)
        if (isl_punct(a, i, ops[k])) return true;
    return false;
}

/* an operand ends before token `i`: a name, a number, or a closing bracket */
priv bool isl_after_operand(const KAst *a, size_t i) {
    return i > 0 && (isl_ident(a, i - 1) || token_is_number(isl_tok(a, i - 1)) || isl_punct(a, i - 1, ")") || isl_punct(a, i - 1, "]"));
}

/* the uses a constant and a `ref` do not take (spec §4.2, items 13 and 15) */
priv void isl_check_uses(Ctx *c, size_t i) {
    const KAst *a = c->ast;
    KToken name = isl_tok(a, i);
    const Local *l = isl_find_local(c, name);
    if (l && l->decl_at == i) return;
    bool constant = l ? l->is_constexpr : false;
    if (!l) {
        const KSymbol *sym = names_resolve(a->symbols, name);
        constant = sym && sym->kind == K_SYM_CONSTANT && sym->origin;
    }
    bool address = i > 0 && isl_punct(a, i - 1, "&") && !isl_after_operand(a, i - 1);
    if (constant && (address || isl_assignment_op(a, i + 1) || (i > 0 && (isl_punct(a, i - 1, "++") || isl_punct(a, i - 1, "--")))))
        isl_diag3(c, K_DIAG_CONSTEXPR_AS_LVALUE, name, name, (keel_slice_char){0}, (keel_slice_char){0});
    if (l && l->is_ref) {
        bool before = i > 0 && (isl_punct(a, i - 1, "++") || isl_punct(a, i - 1, "--") ||
                                ((isl_punct(a, i - 1, "+") || isl_punct(a, i - 1, "-")) && isl_after_operand(a, i - 1)));
        bool after = isl_punct(a, i + 1, "+") || isl_punct(a, i + 1, "-") || isl_punct(a, i + 1, "+=") || isl_punct(a, i + 1, "-=") ||
                     isl_punct(a, i + 1, "++") || isl_punct(a, i + 1, "--") || isl_punct(a, i + 1, "[");
        if (before || after) isl_diag3(c, K_DIAG_REF_ARITHMETIC, name, name, (keel_slice_char){0}, (keel_slice_char){0});
    }
}

