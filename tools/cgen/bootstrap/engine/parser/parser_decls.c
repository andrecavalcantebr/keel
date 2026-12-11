/* parser/parser_decls.c — generated from parser/decls.k by cgen, C11 profile. */
#include "parser/parser_decls.h"
#include "lexer.h"
#include "parser/parser_declarator.h"
#include "parser/parser_scan.h"
#include "token.h"
#line 1 "parser/decls.k"


















bool parser_decls_decl_keel(KLexer *lx, KToken first, KSymbolTable *symtab,
                       KKeelDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    if (!parser_declarator_known_type(lx, first, symtab, &out->spec, next_out, next_pp_kind_out))
        return false;
    if (out->spec.kind == K_SPEC_NONE) return false;

    out->name_count = 0;
    for (;;) {




        KDeclarator declarator;
        if (!parser_declarator_scan(lx, *next_out, &declarator, next_out, next_pp_kind_out))
            return false;
        if (out->name_count == 8) return false;
        out->names[out->name_count++].name = declarator.name;
        if (!k_symtab_insert(symtab, declarator.name, K_SYM_VARIABLE, 0)) return false;

        if (token_is_punct(*next_out, "=")) {
            KToken init_first = lexer_next(lx, next_pp_kind_out);
            static const char *const terms[] = { ",", ";" };
            size_t idx;
            parser_scan_opaque_until(lx, init_first, terms, 2, &idx, next_out, next_pp_kind_out);
        }

        if (token_is_punct(*next_out, ",")) {
            *next_out = lexer_next(lx, next_pp_kind_out);
            continue;
        }
        if (!token_is_punct(*next_out, ";")) return false;
        break;
    }

    *next_out = lexer_next(lx, next_pp_kind_out);
    return true;
}



bool parser_decls_decl_constexpr(KLexer *lx, KSymbolTable *symtab,
                           KConstexprDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    bool has_prev = false;
    KToken prev = {0};
    KToken cur = lexer_next(lx, next_pp_kind_out);
    int depth = 0;

    while (true) {
        if (!cur.len) return false;
        if (depth == 0 && token_is_punct(cur, "=")) {
            if (!has_prev || !token_is_ident(prev)) {
                return false;
            }
            out->has_name = true;
            out->name = prev;
            if (!k_symtab_insert(symtab, prev, K_SYM_CONSTANT, 0)) return false;
            KToken init_first = lexer_next(lx, next_pp_kind_out);
            static const char *terms[] = { ";" };
            size_t idx;
            parser_scan_opaque_until(lx, init_first, terms, 1, &idx, next_out, next_pp_kind_out);
            if (!token_is_punct(*next_out, ";")) return false;
            *next_out = lexer_next(lx, next_pp_kind_out);
            return true;
        } else if (depth == 0 && token_is_punct(cur, ";")) {
            out->has_name = false;
            out->name = (keel_slice_char){0};
            *next_out = lexer_next(lx, next_pp_kind_out);
            return true;
        } else {
            if (cur.ptr[0] == '(' || cur.ptr[0] == '[' || cur.ptr[0] == '{') {
                depth++;
            } else if (cur.ptr[0] == ')' || cur.ptr[0] == ']' || cur.ptr[0] == '}') {
                depth--;
            }
            prev = cur;
            has_prev = true;
            cur = lexer_next(lx, next_pp_kind_out);
        }
    }
}



static const char *parser_decls_scan_limit;
static bool parser_decls_set_limit(const char *what) { parser_decls_scan_limit = what; return false; }

const char *parser_decls_limit_hit(void) { const char *w = parser_decls_scan_limit; parser_decls_scan_limit = NULL; return w; }














bool parser_decls_decl_typedef(KLexer *lx, KToken typedef_kw, KSymbolTable *symtab,
                          KTypedefDecl *out, KToken *next_out,
                          TKPpKind *next_pp_kind_out) {
    (void)typedef_kw;
    out->name_count = 0;

    KToken tok = lexer_next(lx, next_pp_kind_out);
    KToken spec_first = tok;

    KToken start = parser_declarator_find_start(lx, tok, NULL);
    if (start.len == 0) return false;




    while (tok.len != 0 && tok.ptr < start.ptr) tok = lexer_next(lx, next_pp_kind_out);
    if (tok.len == 0) return false;


    keel_slice_char alias = {0};
    if (spec_first.len && spec_first.ptr + spec_first.len < start.ptr && token_is_ident(spec_first)) {
        const KSymbol *m = k_symtab_lookup(symtab, spec_first);
        const char *end = start.ptr;
        while (end > spec_first.ptr && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) end--;
        if (m && (m->kind == K_SYM_MODIFIER || m->kind == K_SYM_MODULE)) alias = (keel_slice_char){ (size_t)(end - spec_first.ptr), (char *)spec_first.ptr };
    }

    for (;;) {
        KDeclarator declarator;
        KToken after;
        if (!parser_declarator_scan(lx, tok, &declarator, &after, next_pp_kind_out))
            return false;
        if (out->name_count >= K_TYPEDEF_MAX_NAMES) return false;
        out->names[out->name_count++] = declarator.name;
        if (!k_symtab_insert(symtab, declarator.name, K_SYM_TYPE, 0)) return false;
        if (alias.len && out->name_count == 1 && !token_is_punct(after, ",") && !declarator.pointer_depth &&
            !declarator.parenthesized && !declarator.has_array_suffix && !declarator.has_function_suffix)
            keel_buffer_KSymbol_ptr(symtab, symtab->len - 1)->alias = alias;

        if (token_is_punct(after, ",")) {


            tok = lexer_next(lx, next_pp_kind_out);
            continue;
        }
        if (out->name_count == 1 && token_spelled(after, "byref")) {
            after = lexer_next(lx, next_pp_kind_out);
            if (!token_is_punct(after, ";")) return false;
        }
        if (token_is_punct(after, ";")) {
            *next_out = lexer_next(lx, next_pp_kind_out);
            return true;
        }
        return false;
    }
}











bool parser_decls_decl_array(KLexer *lx, KToken array_kw, KSymbolTable *symtab,
                        KArrayDecl *out, KToken *next_out,
                        TKPpKind *next_pp_kind_out) {
    (void)array_kw;
    KToken tok = lexer_next(lx, next_pp_kind_out);
    if (!parser_declarator_argument(lx, tok, symtab, &out->element, &tok, next_pp_kind_out))
        return false;

    out->name_count = 0;

    for (;;) {
        if (out->name_count >= K_ARRAY_MAX_NAMES) return parser_decls_set_limit("more than 8 declarators in one `array` declaration: the cgen holds 8; split the declaration");
        size_t at = out->name_count;



        out->pointer_depth[at] = 0;
        while (token_is_punct(tok, "*")) {
            out->pointer_depth[at]++;
            tok = lexer_next(lx, next_pp_kind_out);
        }
        if (!token_is_ident(tok)) return false;
        out->names[at] = tok;
        tok = lexer_next(lx, next_pp_kind_out);




        if (!token_is_punct(tok, "[")) return false;
        const char *dims_from = tok.ptr;
        const char *dims_to = NULL;
        size_t depth = 0;
        for (;;) {
            if (token_is_punct(tok, "[")) {
                depth++;
            } else if (token_is_punct(tok, "]")) {
                depth--;
                if (depth == 0) {
                    dims_to = tok.ptr + tok.len;
                    tok = lexer_next(lx, next_pp_kind_out);
                    if (!token_is_punct(tok, "[")) break;
                    continue;
                }
            }
            tok = lexer_next(lx, next_pp_kind_out);
            if (tok.len == 0) return false;
        }
        out->dims[at] = (keel_slice_char){ (size_t)(dims_to - dims_from),
                                           (char *)dims_from };

        if (!k_symtab_insert(symtab, out->names[at], K_SYM_VARIABLE, 0)) return false;
        out->name_count++;

        if (token_is_punct(tok, "=")) {
            static const char *const terms[] = { ",", ";" };
            size_t which;
            parser_scan_opaque_until(lx, tok, terms, 2, &which, &tok, next_pp_kind_out);
        }
        if (token_is_punct(tok, ",")) {
            tok = lexer_next(lx, next_pp_kind_out);
            continue;
        }
        if (!token_is_punct(tok, ";")) return false;
        *next_out = lexer_next(lx, next_pp_kind_out);
        return true;
    }
}



bool parser_decls_struct_decl(KLexer *lx, KToken struct_or_union_kw, KSymbolTable *symtab,
                         KStructDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    out->is_union = token_is_c_word_named(struct_or_union_kw, "union");
    out->name_count = 0;
    KToken tok = lexer_next(lx, next_pp_kind_out);

    if (token_is_ident(tok)) {
        out->tag_name = tok;
        tok = lexer_next(lx, next_pp_kind_out);
    } else {
        out->tag_name = (keel_slice_char){0};
    }

    if (!token_is_punct(tok, "{")) return false;
    out->body = parser_scan_braced_opaque(lx, tok, &tok, next_pp_kind_out);

    bool ok = true;
    if (out->tag_name.len != 0)
        ok = k_symtab_insert(symtab, out->tag_name, K_SYM_TYPE, 0);




    while (!token_is_punct(tok, ";")) {
        if (tok.len == 0) return false;
        if (out->name_count >= K_STRUCT_MAX_NAMES) return false;
        KDeclarator declarator;
        if (!parser_declarator_scan(lx, tok, &declarator, &tok, next_pp_kind_out))
            return false;
        out->names[out->name_count] = declarator.name;
        out->pointer_depth[out->name_count] = declarator.pointer_depth;
        out->name_count++;
        if (!k_symtab_insert(symtab, declarator.name, K_SYM_VARIABLE, 0)) ok = false;
        if (token_is_punct(tok, ",")) {
            tok = lexer_next(lx, next_pp_kind_out);
            continue;
        }
        if (!token_is_punct(tok, ";")) return false;
    }

    *next_out = lexer_next(lx, next_pp_kind_out);
    return ok;
}



bool parser_decls_tags_decl(KLexer *lx, KToken tags_kw, KSymbolTable *symtab,
                       KTagsDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    (void)tags_kw;
    out->name = lexer_next(lx, next_pp_kind_out);
    out->item_count = 0;
    out->has_values = false;
    out->all_values = true;
    out->over_limit = false;

    KToken tok = lexer_next(lx, next_pp_kind_out);
    if (!token_is_punct(tok, "[")) return false;
    tok = lexer_next(lx, next_pp_kind_out);

    while (!token_is_punct(tok, "]")) {
        if (tok.len == 0 || !token_is_ident(tok)) return false;
        if (out->item_count >= K_TAGS_MAX_ITEMS) { out->over_limit = true; return false; }
        size_t at = out->item_count++;
        out->items[at] = tok;
        out->values[at] = (keel_slice_char){ 0, NULL };

        tok = lexer_next(lx, next_pp_kind_out);
        if (token_is_punct(tok, "=")) {

            out->has_values = true;
            tok = lexer_next(lx, next_pp_kind_out);
            const char *from = tok.ptr;
            const char *to;
            if (token_is_punct(tok, "-")) tok = lexer_next(lx, next_pp_kind_out);
            if (token_is_ident(tok)) {
                keel_slice_char name = parser_scan_qualified_name(lx, tok, &tok,
                                                             next_pp_kind_out);
                to = name.ptr + name.len;
            } else if (token_is_number(tok)) {
                to = tok.ptr + tok.len;
                tok = lexer_next(lx, next_pp_kind_out);
            } else {
                return false;
            }
            out->values[at] = (keel_slice_char){ (size_t)(to - from), (char *)from };
        } else {
            out->all_values = false;
        }

        if (token_is_punct(tok, ",")) {
            tok = lexer_next(lx, next_pp_kind_out);
            continue;
        }
        if (!token_is_punct(tok, "]")) return false;
    }

    tok = lexer_next(lx, next_pp_kind_out);
    if (!token_is_punct(tok, ";")) return false;
    *next_out = lexer_next(lx, next_pp_kind_out);
    return k_symtab_insert(symtab, out->name, K_SYM_TAGS, 0);
}



bool parser_decls_modifier_decl(KLexer *lx, int module_arity,
                          KSymbolTable *symtab, KModifierDecl *out,
                          KToken *next_out, TKPpKind *next_pp_kind_out) {
    out->name = lexer_next(lx, next_pp_kind_out);
    KToken tok = lexer_next(lx, next_pp_kind_out);
    out->byref = false;

    if (token_is_ident_named(tok, "byref")) {
        out->byref = true;
        tok = lexer_next(lx, next_pp_kind_out);
    }

    out->body = parser_scan_braced_opaque(lx, tok, next_out, next_pp_kind_out);
    return k_symtab_insert(symtab, out->name, K_SYM_MODIFIER, module_arity);
}










static bool parser_decls_scan_dim(KLexer *lx, KExtentDecl *out, KToken *tok, TKPpKind *pp) {
    if (out->dim_count >= K_EXTENT_MAX_DIMS) { out->over_limit = true; return false; }

    *tok = lexer_next(lx, pp);
    if (!token_is_ident(*tok)) return false;
    out->dim_names[out->dim_count] = *tok;

    *tok = lexer_next(lx, pp);
    if (!token_is_punct(*tok, ",")) return false;

    *tok = lexer_next(lx, pp);
    if (token_is_number(*tok)) {
        out->dim_caps[out->dim_count] = *tok;
        *tok = lexer_next(lx, pp);
    } else if (token_is_ident(*tok)) {

        out->dim_caps[out->dim_count] = parser_scan_qualified_name(lx, *tok, tok, pp);
    } else {
        return false;
    }

    if (!token_is_punct(*tok, "]")) return false;
    out->dim_count++;
    *tok = lexer_next(lx, pp);
    return true;
}

bool parser_decls_extent_decl(KLexer *lx, KToken extent_kw, KSymbolTable *symtab,
                         KExtentDecl *out, KToken *next_out,
                         TKPpKind *next_pp_kind_out) {
    (void)extent_kw;
    KToken tok = lexer_next(lx, next_pp_kind_out);
    if (!token_is_c_word_named(tok, "struct")) return false;

    tok = lexer_next(lx, next_pp_kind_out);
    if (!token_is_ident(tok)) return false;
    out->name = tok;


    out->dim_count = 0;
    tok = lexer_next(lx, next_pp_kind_out);
    if (!token_is_punct(tok, "[")) return false;
    while (token_is_punct(tok, "[")) {
        if (!parser_decls_scan_dim(lx, out, &tok, next_pp_kind_out)) return false;
    }

    if (!token_is_punct(tok, "{")) return false;
    out->body = parser_scan_braced_opaque(lx, tok, next_out, next_pp_kind_out);

    if (!token_is_punct(*next_out, ";")) return false;
    *next_out = lexer_next(lx, next_pp_kind_out);

    return k_symtab_insert(symtab, out->name, K_SYM_TYPE, 0);
}









KRole parser_decls_token_role(KToken t) {
    if (!token_is_ident(t)) return K_ROLE_NONE;
    if (token_spelled(t, "parent")) return K_ROLE_PARENT;
    if (token_spelled(t, "child")) return K_ROLE_CHILD;
    if (token_spelled(t, "invalidates")) return K_ROLE_INVALIDATES;
    if (token_spelled(t, "consumes")) return K_ROLE_CONSUMES;
    return K_ROLE_NONE;
}


static bool parser_decls_scan_verb(KLexer *lx, KToken tok, keel_slice_char implementer,
                      KProtocolVerb *v, TKPpKind *pp) {
    *v = (KProtocolVerb){ .receiver = SIZE_MAX };
    if (parser_decls_token_role(tok) == K_ROLE_CHILD) {
        v->result_role = K_ROLE_CHILD;
        tok = lexer_next(lx, pp);
    }
    KToken previous = { 0 };
    while (tok.len != 0 && !token_is_punct(tok, "(")) {
        if (token_is_punct(tok, ";") || token_is_punct(tok, "}")) return false;
        if (token_is_ident(previous)) v->returns = previous;
        previous = tok;
        tok = lexer_next(lx, pp);
    }
    if (tok.len == 0 || !token_is_ident(previous)) return false;
    v->name = previous;



    tok = lexer_next(lx, pp);
    if (token_is_punct(tok, ")")) {
        tok = lexer_next(lx, pp);
    } else {
        size_t depth = 0;
        bool lead = true;
        for (;;) {
            if (tok.len == 0) return false;
            if (lead) {
                if (v->arity >= K_PROTOCOL_MAX_PARAMS) return parser_decls_set_limit("a `protocol` verb with more than 8 parameters: the cgen holds 8; split the verb");
                KRole role = parser_decls_token_role(tok);
                v->roles[v->arity] = role;
                if (role != K_ROLE_NONE) {
                    tok = lexer_next(lx, pp);

                    KRole second = parser_decls_token_role(tok);
                    if (second != K_ROLE_NONE) {
                        bool a_inv = role == K_ROLE_INVALIDATES || role == K_ROLE_CONSUMES;
                        bool b_inv = second == K_ROLE_INVALIDATES || second == K_ROLE_CONSUMES;
                        if (a_inv != b_inv) {
                            v->roles[v->arity] = a_inv ? second : role;
                            v->roles_inv[v->arity] = a_inv ? role : second;
                        }
                        tok = lexer_next(lx, pp);
                    }
                }
                if (token_spelled(tok, "void")) {
                    KToken after = lexer_next(lx, pp);
                    if (token_is_punct(after, ")") && v->arity == 0) { tok = lexer_next(lx, pp); break; }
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
            if (token_is_punct(tok, "(") || token_is_punct(tok, "[")) depth++;
            else if (depth && (token_is_punct(tok, ")") || token_is_punct(tok, "]"))) depth--;
            else if (!depth && token_is_punct(tok, ",")) lead = true;
            else if (!depth && token_is_punct(tok, ")")) { tok = lexer_next(lx, pp); break; }
            tok = lexer_next(lx, pp);
        }
    }
    return token_is_punct(tok, ";");
}
















bool parser_decls_decl_protocol(KLexer *lx, KToken protocol_kw, KSymbolTable *symtab,
                          KProtocolDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    (void)protocol_kw;
    *out = (KProtocolDecl){ 0 };
    out->name = lexer_next(lx, next_pp_kind_out);
    if (!token_is_ident(out->name)) return false;
    KToken tok = lexer_next(lx, next_pp_kind_out);

    if (token_is_punct(tok, "[")) {
        tok = lexer_next(lx, next_pp_kind_out);
        while (!token_is_punct(tok, "]")) {
            if (!token_is_ident(tok) || out->component_count >= K_PROTOCOL_MAX_ITEMS) return parser_decls_set_limit(PROTOCOL_ITEMS);
            out->components[out->component_count++] =
                parser_scan_qualified_name(lx, tok, &tok, next_pp_kind_out);
            if (token_is_punct(tok, ",")) tok = lexer_next(lx, next_pp_kind_out);
            else if (!token_is_punct(tok, "]")) return false;
        }
        tok = lexer_next(lx, next_pp_kind_out);
        if (!token_is_punct(tok, ";")) return false;
        *next_out = lexer_next(lx, next_pp_kind_out);
        return k_symtab_insert(symtab, out->name, K_SYM_PROTOCOL, 0);
    }

    if (!token_spelled(tok, "type")) return false;
    out->implementer = lexer_next(lx, next_pp_kind_out);
    if (!token_is_ident(out->implementer)) return false;
    tok = lexer_next(lx, next_pp_kind_out);
    if (!token_is_punct(tok, "{")) return false;
    tok = lexer_next(lx, next_pp_kind_out);
    while (!token_is_punct(tok, "}")) {
        if (tok.len == 0) return false;
        if (token_spelled(tok, "type")) {
            KToken name = lexer_next(lx, next_pp_kind_out);
            if (!token_is_ident(name) || out->assoc_count >= K_PROTOCOL_MAX_ITEMS) return parser_decls_set_limit(PROTOCOL_ITEMS);
            out->assoc[out->assoc_count++] = name;
            tok = lexer_next(lx, next_pp_kind_out);
            if (!token_is_punct(tok, ";")) return false;
        } else {
            if (out->verb_count >= K_PROTOCOL_MAX_ITEMS) return parser_decls_set_limit(PROTOCOL_ITEMS);
            if (!parser_decls_scan_verb(lx, tok, out->implementer, &out->verbs[out->verb_count++], next_pp_kind_out))
                return false;
        }
        tok = lexer_next(lx, next_pp_kind_out);
    }
    tok = lexer_next(lx, next_pp_kind_out);
    if (token_is_punct(tok, ";")) tok = lexer_next(lx, next_pp_kind_out);
    *next_out = tok;
    return k_symtab_insert(symtab, out->name, K_SYM_PROTOCOL, 0);
}



void parser_decls_extern_c_decl(KLexer *lx, KExternCDecl *out,
                     KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken tok = lexer_next(lx, next_pp_kind_out);
    out->has_type_h = false;

    if (token_is_punct(tok, "[")) {
        out->has_type_h = true;
        lexer_next(lx, next_pp_kind_out);
        lexer_next(lx, next_pp_kind_out);
        tok = lexer_next(lx, next_pp_kind_out);
    }

    out->body = parser_scan_braced_opaque(lx, tok, next_out, next_pp_kind_out);
}
