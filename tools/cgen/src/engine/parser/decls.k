/*
   FILE: decls.k
   DESC: Parser: file-level declarations
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module parser.decls;
import_c "engine/parser/parser_types.h";
import_c <stdint.h>;
import lexer;
import token;
import parser.scan;
import parser.declarator;


/* ---- decl_keel ---- */

pub bool decl_keel(KLexer *lx, KToken first, KSymbolTable *symtab,
                       KKeelDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    if (!parser.declarator.known_type(lx, first, symtab, &out->spec, next_out, next_pp_kind_out))
        return false;
    if (out->spec.kind == K_SPEC_NONE) return false;

    out->name_count = 0;
    for (;;) {
        /* The whole `declarator`, not just its head: `arena a[4];` ends
           its declarator at the ']', and reading only `{ '*' } IDENT`
           left *next_out on the '4' inside the brackets — reported as a
           success, which is the failure mode that matters. */
        KDeclarator declarator;
        if (!parser.declarator.scan(lx, *next_out, &declarator, next_out, next_pp_kind_out))
            return false;
        if (out->name_count == 8) return false;
        out->names[out->name_count++].name = declarator.name;
        if (!k_symtab_insert(symtab, declarator.name, K_SYM_VARIABLE, 0)) return false;

        if (token.is_punct(*next_out, "=")) {
            KToken init_first = lexer.next(lx, next_pp_kind_out);
            static const char *const terms[] = { ",", ";" };
            size_t idx;
            parser.scan.opaque_until(lx, init_first, terms, 2, &idx, next_out, next_pp_kind_out);
        }

        if (token.is_punct(*next_out, ",")) {
            *next_out = lexer.next(lx, next_pp_kind_out);
            continue;
        }
        if (!token.is_punct(*next_out, ";")) return false;
        break;
    }

    *next_out = lexer.next(lx, next_pp_kind_out);
    return true;
}

/* ---- decl_constexpr ---- */

pub bool decl_constexpr(KLexer *lx, KSymbolTable *symtab,
                           KConstexprDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    bool has_prev = false;
    KToken prev = {0};
    KToken cur = lexer.next(lx, next_pp_kind_out);
    int depth = 0;

    while (true) {
        if (!cur.len) return false;
        if (depth == 0 && token.is_punct(cur, "=")) {
            if (!has_prev || !token.is_ident(prev)) {
                return false;
            }
            out->has_name = true;
            out->name = prev;
            if (!k_symtab_insert(symtab, prev, K_SYM_CONSTANT, 0)) return false;
            KToken init_first = lexer.next(lx, next_pp_kind_out);
            static const char *terms[] = { ";" };
            size_t idx;
            parser.scan.opaque_until(lx, init_first, terms, 1, &idx, next_out, next_pp_kind_out);
            if (!token.is_punct(*next_out, ";")) return false;
            *next_out = lexer.next(lx, next_pp_kind_out);
            return true;
        } else if (depth == 0 && token.is_punct(cur, ";")) {
            out->has_name = false;
            out->name = (keel_slice_char){0};
            *next_out = lexer.next(lx, next_pp_kind_out);
            return true;
        } else {
            if (cur.ptr[0] == '(' || cur.ptr[0] == '[' || cur.ptr[0] == '{') {
                depth++;
            } else if (cur.ptr[0] == ')' || cur.ptr[0] == ']' || cur.ptr[0] == '}') {
                depth--;
            }
            prev = cur;
            has_prev = true;
            cur = lexer.next(lx, next_pp_kind_out);
        }
    }
}

/* the capacity a scanner ran into, for the diagnostic: a scan that fails on a cap refuses the declaration, and the
   caller says which limit (implementation-limit) instead of a syntax error. Read once, then cleared. */
static const char *scan_limit;
priv bool set_limit(const char *what) { scan_limit = what; return false; }
/* the limit the last failed scan ran into (a phrase), or NULL; clears it */
pub const char *limit_hit(void) { const char *w = scan_limit; scan_limit = NULL; return w; }
#define PROTOCOL_ITEMS "a `protocol` with more than 16 verbs, associated types or composed protocols (16 of each kind): the cgen holds 16; split the protocol"

/* ---- decl_typedef ---- */

/* decl-typedef (keel-spec §2.2):

     decl-typedef ::= 'typedef' ( specifier | struct-spec |
                                  <opaque-no-parens> )
                      ( declarator [ 'byref' ] | declarator { ',' declarator } ) ';'

   The specifier is shared and opaque to this production: it is only
   walked past, and `parser.declarator.find_start` says where it ends. Each
   declarator's own name is what gets registered, so
   `typedef int a[4], *b;` registers both `a` and `b`. */
pub bool decl_typedef(KLexer *lx, KToken typedef_kw, KSymbolTable *symtab,
                          KTypedefDecl *out, KToken *next_out,
                          TKPpKind *next_pp_kind_out) {
    (void)typedef_kw;
    out->name_count = 0;

    KToken tok = lexer.next(lx, next_pp_kind_out);
    KToken spec_first = tok;

    KToken start = parser.declarator.find_start(lx, tok, NULL);
    if (start.len == 0) return false;

    /* The specifier is opaque to this production, so it is only walked
       past — by the caller's lx, not the scout's, so its diagnostics
       are the ones that reach the sink. */
    while (tok.len != 0 && tok.ptr < start.ptr) tok = lexer.next(lx, next_pp_kind_out);
    if (tok.len == 0) return false;

    /* the specifier as written, kept when it opens with a modifier and has an argument: `buffer u8` */
    keel_slice_char alias = {0};
    if (spec_first.len && spec_first.ptr + spec_first.len < start.ptr && token.is_ident(spec_first)) {
        const KSymbol *m = k_symtab_lookup(symtab, spec_first);
        const char *end = start.ptr;
        while (end > spec_first.ptr && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) end--;
        if (m && (m->kind == K_SYM_MODIFIER || m->kind == K_SYM_MODULE)) alias = (keel_slice_char){ (size_t)(end - spec_first.ptr), (char *)spec_first.ptr };
    }

    for (;;) {
        KDeclarator declarator;
        KToken after;
        if (!parser.declarator.scan(lx, tok, &declarator, &after, next_pp_kind_out))
            return false;
        if (out->name_count >= K_TYPEDEF_MAX_NAMES) return false;
        out->names[out->name_count++] = declarator.name;
        if (!k_symtab_insert(symtab, declarator.name, K_SYM_TYPE, 0)) return false;
        if (alias.len && out->name_count == 1 && !token.is_punct(after, ",") && !declarator.pointer_depth &&
            !declarator.parenthesized && !declarator.has_array_suffix && !declarator.has_function_suffix)
            keel_buffer_KSymbol_ptr(symtab, symtab->len - 1)->alias = alias;

        if (token.is_punct(after, ",")) {
            /* the specifier is shared, so the next declarator starts at
               the very next token — no second lookahead */
            tok = lexer.next(lx, next_pp_kind_out);
            continue;
        }
        if (out->name_count == 1 && token.spelled(after, "byref")) {
            after = lexer.next(lx, next_pp_kind_out);
            if (!token.is_punct(after, ";")) return false;
        }
        if (token.is_punct(after, ";")) {
            *next_out = lexer.next(lx, next_pp_kind_out);
            return true;
        }
        return false;
    }
}

/* ---- decl_array ---- */

/* Written by the local model (task m2-parser-decl-array of the harness retired on
   2026-10-22), then
   finished by hand: the run blocked at 5 attempts, with the same three
   faults in every one — the stars looked for after the name instead of
   before it, the lx never advanced past the name, and `*next_out`
   left standing on the ';'. The shape below, and the bracket-depth walk
   over the dimensions, are as delivered. */

pub bool decl_array(KLexer *lx, KToken array_kw, KSymbolTable *symtab,
                        KArrayDecl *out, KToken *next_out,
                        TKPpKind *next_pp_kind_out) {
    (void)array_kw;
    KToken tok = lexer.next(lx, next_pp_kind_out);
    if (!parser.declarator.argument(lx, tok, symtab, &out->element, &tok, next_pp_kind_out))
        return false;

    out->name_count = 0;

    for (;;) {
        if (out->name_count >= K_ARRAY_MAX_NAMES) return set_limit("more than 8 declarators in one `array` declaration: the cgen holds 8; split the declaration");
        size_t at = out->name_count;

        /* decl-array-1 ::= { '*' } IDENT dimensions [ '=' <opaque> ]
           — every star comes BEFORE the name. */
        out->pointer_depth[at] = 0;
        while (token.is_punct(tok, "*")) {
            out->pointer_depth[at]++;
            tok = lexer.next(lx, next_pp_kind_out);
        }
        if (!token.is_ident(tok)) return false;
        out->names[at] = tok;
        tok = lexer.next(lx, next_pp_kind_out);

        /* `dimensions` is required, and its two spellings — `[2,3,4]`
           and `[2][3][4]` — are one run of bracket groups either way, so
           one depth counter walks both, and `[a[b]]` with it. */
        if (!token.is_punct(tok, "[")) return false;
        const char *dims_from = tok.ptr;
        const char *dims_to = NULL;
        size_t depth = 0;
        for (;;) {
            if (token.is_punct(tok, "[")) {
                depth++;
            } else if (token.is_punct(tok, "]")) {
                depth--;
                if (depth == 0) {
                    dims_to = tok.ptr + tok.len;
                    tok = lexer.next(lx, next_pp_kind_out);
                    if (!token.is_punct(tok, "[")) break;
                    continue;
                }
            }
            tok = lexer.next(lx, next_pp_kind_out);
            if (tok.len == 0) return false;
        }
        out->dims[at] = (keel_slice_char){ (size_t)(dims_to - dims_from),
                                           (char *)dims_from };

        if (!k_symtab_insert(symtab, out->names[at], K_SYM_VARIABLE, 0)) return false;
        out->name_count++;

        if (token.is_punct(tok, "=")) {
            static const char *const terms[] = { ",", ";" };
            size_t which;
            parser.scan.opaque_until(lx, tok, terms, 2, &which, &tok, next_pp_kind_out);
        }
        if (token.is_punct(tok, ",")) {
            tok = lexer.next(lx, next_pp_kind_out);
            continue;
        }
        if (!token.is_punct(tok, ";")) return false;
        *next_out = lexer.next(lx, next_pp_kind_out);
        return true;
    }
}

/* ---- struct_decl ---- */

pub bool struct_decl(KLexer *lx, KToken struct_or_union_kw, KSymbolTable *symtab,
                         KStructDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    out->is_union = token.is_c_word_named(struct_or_union_kw, "union");
    out->name_count = 0;
    KToken tok = lexer.next(lx, next_pp_kind_out);

    if (token.is_ident(tok)) {
        out->tag_name = tok;
        tok = lexer.next(lx, next_pp_kind_out);
    } else {
        out->tag_name = (keel_slice_char){0};
    }

    if (!token.is_punct(tok, "{")) return false;
    out->body = parser.scan.braced_opaque(lx, tok, &tok, next_pp_kind_out);

    bool ok = true;
    if (out->tag_name.len != 0)
        ok = k_symtab_insert(symtab, out->tag_name, K_SYM_TYPE, 0);

    /* [ declarator { ',' declarator } ] ';' — each declarator declares an
       object of this type, which is why they are variables and the tag
       is the type. */
    while (!token.is_punct(tok, ";")) {
        if (tok.len == 0) return false;
        if (out->name_count >= K_STRUCT_MAX_NAMES) return false;
        KDeclarator declarator;
        if (!parser.declarator.scan(lx, tok, &declarator, &tok, next_pp_kind_out))
            return false;
        out->names[out->name_count] = declarator.name;
        out->pointer_depth[out->name_count] = declarator.pointer_depth;
        out->name_count++;
        if (!k_symtab_insert(symtab, declarator.name, K_SYM_VARIABLE, 0)) ok = false;
        if (token.is_punct(tok, ",")) {
            tok = lexer.next(lx, next_pp_kind_out);
            continue;
        }
        if (!token.is_punct(tok, ";")) return false;
    }

    *next_out = lexer.next(lx, next_pp_kind_out);
    return ok;
}

/* ---- tags_decl ---- */

pub bool tags_decl(KLexer *lx, KToken tags_kw, KSymbolTable *symtab,
                       KTagsDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    (void)tags_kw;
    out->name = lexer.next(lx, next_pp_kind_out);
    out->item_count = 0;
    out->has_values = false;
    out->all_values = true;
    out->over_limit = false;

    KToken tok = lexer.next(lx, next_pp_kind_out);
    if (!token.is_punct(tok, "[")) return false;
    tok = lexer.next(lx, next_pp_kind_out);

    while (!token.is_punct(tok, "]")) {
        if (tok.len == 0 || !token.is_ident(tok)) return false;
        if (out->item_count >= K_TAGS_MAX_ITEMS) { out->over_limit = true; return false; }
        size_t at = out->item_count++;
        out->items[at] = tok;
        out->values[at] = (keel_slice_char){ 0, NULL };

        tok = lexer.next(lx, next_pp_kind_out);
        if (token.is_punct(tok, "=")) {
            /* tag-value ::= [ '-' ] ( NUM | qualified-name ) */
            out->has_values = true;
            tok = lexer.next(lx, next_pp_kind_out);
            const char *from = tok.ptr;
            const char *to;
            if (token.is_punct(tok, "-")) tok = lexer.next(lx, next_pp_kind_out);
            if (token.is_ident(tok)) {
                keel_slice_char name = parser.scan.qualified_name(lx, tok, &tok,
                                                             next_pp_kind_out);
                to = name.ptr + name.len;
            } else if (token.is_number(tok)) {
                to = tok.ptr + tok.len;
                tok = lexer.next(lx, next_pp_kind_out);
            } else {
                return false;
            }
            out->values[at] = (keel_slice_char){ (size_t)(to - from), (char *)from };
        } else {
            out->all_values = false;
        }

        if (token.is_punct(tok, ",")) {
            tok = lexer.next(lx, next_pp_kind_out);
            continue;
        }
        if (!token.is_punct(tok, "]")) return false;
    }

    tok = lexer.next(lx, next_pp_kind_out);
    if (!token.is_punct(tok, ";")) return false;
    *next_out = lexer.next(lx, next_pp_kind_out);
    return k_symtab_insert(symtab, out->name, K_SYM_TAGS, 0);
}

/* ---- modifier_decl ---- */

pub bool modifier_decl(KLexer *lx, int module_arity,
                          KSymbolTable *symtab, KModifierDecl *out,
                          KToken *next_out, TKPpKind *next_pp_kind_out) {
    out->name = lexer.next(lx, next_pp_kind_out);
    KToken tok = lexer.next(lx, next_pp_kind_out);
    out->byref = false;

    if (token.is_ident_named(tok, "byref")) {
        out->byref = true;
        tok = lexer.next(lx, next_pp_kind_out);
    }

    out->body = parser.scan.braced_opaque(lx, tok, next_out, next_pp_kind_out);
    return k_symtab_insert(symtab, out->name, K_SYM_MODIFIER, module_arity);
}

/* ---- extent_decl ---- */

/* Written by the local model (task m2-parser-extent-decl of the harness retired on
   2026-10-22), then
   finished by hand: the run blocked at 5 attempts on three assertions,
   and only two of them were the code's fault (see below). */

/* extent-dim ::= '[' IDENT ',' ( qualified-name | NUM ) ']'
   `open` is the already-read '['. Leaves *tok on the token after the ']'. */
priv bool scan_dim(KLexer *lx, KExtentDecl *out, KToken *tok, TKPpKind *pp) {
    if (out->dim_count >= K_EXTENT_MAX_DIMS) { out->over_limit = true; return false; }

    *tok = lexer.next(lx, pp);
    if (!token.is_ident(*tok)) return false;
    out->dim_names[out->dim_count] = *tok;

    *tok = lexer.next(lx, pp);
    if (!token.is_punct(*tok, ",")) return false;

    *tok = lexer.next(lx, pp);
    if (token.is_number(*tok)) {
        out->dim_caps[out->dim_count] = *tok;
        *tok = lexer.next(lx, pp);
    } else if (token.is_ident(*tok)) {
        /* a capacity may be a qualified name, not just one IDENT */
        out->dim_caps[out->dim_count] = parser.scan.qualified_name(lx, *tok, tok, pp);
    } else {
        return false;
    }

    if (!token.is_punct(*tok, "]")) return false;
    out->dim_count++;
    *tok = lexer.next(lx, pp);
    return true;
}

pub bool extent_decl(KLexer *lx, KToken extent_kw, KSymbolTable *symtab,
                         KExtentDecl *out, KToken *next_out,
                         TKPpKind *next_pp_kind_out) {
    (void)extent_kw;
    KToken tok = lexer.next(lx, next_pp_kind_out);
    if (!token.is_c_word_named(tok, "struct")) return false;

    tok = lexer.next(lx, next_pp_kind_out);
    if (!token.is_ident(tok)) return false;
    out->name = tok;

    /* the production requires at least one dimension */
    out->dim_count = 0;
    tok = lexer.next(lx, next_pp_kind_out);
    if (!token.is_punct(tok, "[")) return false;
    while (token.is_punct(tok, "[")) {
        if (!scan_dim(lx, out, &tok, next_pp_kind_out)) return false;
    }

    if (!token.is_punct(tok, "{")) return false;
    out->body = parser.scan.braced_opaque(lx, tok, next_out, next_pp_kind_out);

    if (!token.is_punct(*next_out, ";")) return false;
    *next_out = lexer.next(lx, next_pp_kind_out);

    return k_symtab_insert(symtab, out->name, K_SYM_TYPE, 0);
}

/* ---- decl_protocol ---- */

/* decl-protocol (keel-spec §2.2, §5.1): the declaration of a named contract.
   A protocol emits no C; what the parser keeps is what a construction or a
   function over the protocol asks of a type — the verbs, their arity, where
   the receiver sits and the roles the prototype writes. */

/* The role a token spells, or K_ROLE_NONE (keel-spec §4.12). */
pub KRole token_role(KToken t) {
    if (!token.is_ident(t)) return K_ROLE_NONE;
    if (token.spelled(t, "parent")) return K_ROLE_PARENT;
    if (token.spelled(t, "child")) return K_ROLE_CHILD;
    if (token.spelled(t, "invalidates")) return K_ROLE_INVALIDATES;
    if (token.spelled(t, "consumes")) return K_ROLE_CONSUMES;
    return K_ROLE_NONE;
}

/* One prototype, from its first token through the ';'. */
priv bool scan_verb(KLexer *lx, KToken tok, keel_slice_char implementer,
                      KProtocolVerb *v, TKPpKind *pp) {
    *v = (KProtocolVerb){ .receiver = SIZE_MAX };
    if (token_role(tok) == K_ROLE_CHILD) {
        v->result_role = K_ROLE_CHILD;
        tok = lexer.next(lx, pp);
    }
    KToken previous = { 0 };
    while (tok.len != 0 && !token.is_punct(tok, "(")) {
        if (token.is_punct(tok, ";") || token.is_punct(tok, "}")) return false;
        if (token.is_ident(previous)) v->returns = previous;
        previous = tok;
        tok = lexer.next(lx, pp);
    }
    if (tok.len == 0 || !token.is_ident(previous)) return false;
    v->name = previous;

    /* the parameters: a role may lead each one, and the one whose first
       type token is the implementer is the receiver */
    tok = lexer.next(lx, pp);
    if (token.is_punct(tok, ")")) {
        tok = lexer.next(lx, pp);
    } else {
        size_t depth = 0;
        bool lead = true;
        for (;;) {
            if (tok.len == 0) return false;
            if (lead) {
                if (v->arity >= K_PROTOCOL_MAX_PARAMS) return set_limit("a `protocol` verb with more than 8 parameters: the cgen holds 8; split the verb");
                KRole role = token_role(tok);
                v->roles[v->arity] = role;
                if (role != K_ROLE_NONE) {
                    tok = lexer.next(lx, pp);
                    /* a second role of the other axis, in any order, as in a function (spec §4.12, rule 19) */
                    KRole second = token_role(tok);
                    if (second != K_ROLE_NONE) {
                        bool a_inv = role == K_ROLE_INVALIDATES || role == K_ROLE_CONSUMES;
                        bool b_inv = second == K_ROLE_INVALIDATES || second == K_ROLE_CONSUMES;
                        if (a_inv != b_inv) {
                            v->roles[v->arity] = a_inv ? second : role;
                            v->roles_inv[v->arity] = a_inv ? role : second;
                        }
                        tok = lexer.next(lx, pp);
                    }
                }
                if (token.spelled(tok, "void")) {
                    KToken after = lexer.next(lx, pp);
                    if (token.is_punct(after, ")") && v->arity == 0) { tok = lexer.next(lx, pp); break; }
                    tok = after;
                    v->arity++;
                    lead = false;
                    continue;
                }
                if (implementer.len && k_symtab_same_name(tok, implementer) && v->receiver == SIZE_MAX)
                    v->receiver = v->arity;
                v->arity++;
                lead = false;
            }
            if (token.is_punct(tok, "(") || token.is_punct(tok, "[")) depth++;
            else if (depth && (token.is_punct(tok, ")") || token.is_punct(tok, "]"))) depth--;
            else if (!depth && token.is_punct(tok, ",")) lead = true;
            else if (!depth && token.is_punct(tok, ")")) { tok = lexer.next(lx, pp); break; }
            tok = lexer.next(lx, pp);
        }
    }
    return token.is_punct(tok, ";");
}

/* decl-protocol (keel-spec §2.2, §5.1):
 *   decl-protocol ::= 'protocol' IDENT 'type' IDENT '{' { proto-item } '}'
 *                   | 'protocol' IDENT '[' qualified-name { ',' qualified-name } ']' ';'
 *   proto-item    ::= 'type' IDENT ';' | return-type fn-declarator ';'
 * `protocol_kw` is the already-consumed 'protocol' token. The braced form
 * reads the implementer, the associated types and, for each prototype, its
 * name, its arity, the position of the parameter that names the implementer
 * (the receiver) and the roles written before each parameter and before the
 * return type (keel-spec §4.12). The composition form reads the component
 * names. Registers `out->name` as K_SYM_PROTOCOL.
 *
 * Returns false on anything that does not fit, or past K_PROTOCOL_MAX_ITEMS
 * items or K_PROTOCOL_MAX_PARAMS parameters. Consumes through the closing
 * '}' (and a ';' after it, when written) or the ';' of the composition form,
 * and hands back the token after it. */
pub bool decl_protocol(KLexer *lx, KToken protocol_kw, KSymbolTable *symtab,
                          KProtocolDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    (void)protocol_kw;
    *out = (KProtocolDecl){ 0 };
    out->name = lexer.next(lx, next_pp_kind_out);
    if (!token.is_ident(out->name)) return false;
    KToken tok = lexer.next(lx, next_pp_kind_out);

    if (token.is_punct(tok, "[")) {
        tok = lexer.next(lx, next_pp_kind_out);
        while (!token.is_punct(tok, "]")) {
            if (!token.is_ident(tok) || out->component_count >= K_PROTOCOL_MAX_ITEMS) return set_limit(PROTOCOL_ITEMS);
            out->components[out->component_count++] =
                parser.scan.qualified_name(lx, tok, &tok, next_pp_kind_out);
            if (token.is_punct(tok, ",")) tok = lexer.next(lx, next_pp_kind_out);
            else if (!token.is_punct(tok, "]")) return false;
        }
        tok = lexer.next(lx, next_pp_kind_out);
        if (!token.is_punct(tok, ";")) return false;
        *next_out = lexer.next(lx, next_pp_kind_out);
        return k_symtab_insert(symtab, out->name, K_SYM_PROTOCOL, 0);
    }

    if (!token.spelled(tok, "type")) return false;
    out->implementer = lexer.next(lx, next_pp_kind_out);
    if (!token.is_ident(out->implementer)) return false;
    tok = lexer.next(lx, next_pp_kind_out);
    if (!token.is_punct(tok, "{")) return false;
    tok = lexer.next(lx, next_pp_kind_out);
    while (!token.is_punct(tok, "}")) {
        if (tok.len == 0) return false;
        if (token.spelled(tok, "type")) {
            KToken name = lexer.next(lx, next_pp_kind_out);
            if (!token.is_ident(name) || out->assoc_count >= K_PROTOCOL_MAX_ITEMS) return set_limit(PROTOCOL_ITEMS);
            out->assoc[out->assoc_count++] = name;
            tok = lexer.next(lx, next_pp_kind_out);
            if (!token.is_punct(tok, ";")) return false;
        } else {
            if (out->verb_count >= K_PROTOCOL_MAX_ITEMS) return set_limit(PROTOCOL_ITEMS);
            if (!scan_verb(lx, tok, out->implementer, &out->verbs[out->verb_count++], next_pp_kind_out))
                return false;
        }
        tok = lexer.next(lx, next_pp_kind_out);
    }
    tok = lexer.next(lx, next_pp_kind_out);
    if (token.is_punct(tok, ";")) tok = lexer.next(lx, next_pp_kind_out);
    *next_out = tok;
    return k_symtab_insert(symtab, out->name, K_SYM_PROTOCOL, 0);
}

/* ---- extern_c ---- */

pub void extern_c_decl(KLexer *lx, KExternCDecl *out,
                     KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken tok = lexer.next(lx, next_pp_kind_out);
    out->has_type_h = false;

    if (token.is_punct(tok, "[")) {
        out->has_type_h = true;
        lexer.next(lx, next_pp_kind_out); // type_h
        lexer.next(lx, next_pp_kind_out); // ]
        tok = lexer.next(lx, next_pp_kind_out);
    }

    out->body = parser.scan.braced_opaque(lx, tok, next_out, next_pp_kind_out);
}
