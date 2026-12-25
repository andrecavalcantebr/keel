/* ast.c — generated from ast.k by cgen, C11 profile. */
#include "ast.h"
#include "group_depth.h"
#include "lexer.h"
#include "parser/parser_declarator.h"
#include "parser/parser_decls.h"
#include "parser/parser_header.h"
#include "parser/parser_scan.h"
#include "token.h"
#line 1 "ast.k"
























static bool ast_named(const KAst *a, size_t i, const char *s) {
    return i < a->tokens.len && token_spelled(keel_buffer_KLexeme_ptr(&a->tokens, i)->token, s);
}

static bool ast_punct(const KAst *a, size_t i, const char *s) {
    return i < a->tokens.len && token_is_punct(keel_buffer_KLexeme_ptr(&a->tokens, i)->token, s);
}


size_t k_lexemes(keel_slice_char source, KLexeme *out, size_t cap,
                 KDiagnosticSink *diagnostics) {
    KLexer lexer;
    lexer_init(&lexer, source, diagnostics);
    size_t n = 0;
    for (;;) {
        TKPpKind pp;
        KToken token = lexer_next(&lexer, &pp);
        if (token.len == 0) break;
        if (n < cap) out[n] = (KLexeme){token, pp, lexer.directive};
        n++;
    }
    return n;
}


static size_t ast_balanced(const KAst *a, size_t i, const char *open, const char *close) {


    if (strcmp(open, "{") == 0) {
        KGroupDepth gd;
        group_depth_init(&gd, K_GROUP_KIND_BRACE);
        for (size_t j = i; j < a->tokens.len; j++) {
            const KLexeme *l = keel_buffer_KLexeme_ptr(&a->tokens, j);
            group_depth_feed(&gd, l->token, l->pp_kind);
            if (gd.depth == 0 && gd.groups == 0 && (ast_punct(a, j, close) || l->pp_kind == TK_PP_ENDIF)) return j + 1;
        }
        return SIZE_MAX;
    }
    size_t depth = 0;
    for (size_t j = i; j < a->tokens.len; j++) {
        if (ast_punct(a, j, open)) depth++;
        if (ast_punct(a, j, close) && --depth == 0) return j + 1;
    }
    return SIZE_MAX;
}








static size_t ast_declaration_end(const KAst *a, size_t i, size_t *body_first,
                              size_t *body_end) {
    size_t paren = 0, bracket = 0;
    bool initializer = false;
    *body_first = *body_end = SIZE_MAX;
    for (size_t j = i; j < a->tokens.len; j++) {
        if (ast_punct(a, j, "(")) paren++;
        else if (ast_punct(a, j, ")") && paren) paren--;
        else if (ast_punct(a, j, "[")) bracket++;
        else if (ast_punct(a, j, "]") && bracket) bracket--;
        else if (!paren && !bracket && ast_punct(a, j, "=")) initializer = true;
        else if (!paren && !bracket && ast_punct(a, j, "{")) {
            size_t after = ast_balanced(a, j, "{", "}");
            if (after == SIZE_MAX) return SIZE_MAX;
            *body_first = j + 1;
            *body_end = after > j ? after - 1 : j;
            if (ast_named(a, i, "typedef") || initializer) {
                j = after - 1;
                continue;
            }
            return ast_punct(a, after, ";") ? after + 1 : after;
        } else if (!paren && !bracket && ast_punct(a, j, ";")) return j + 1;
    }
    return SIZE_MAX;
}

static bool ast_append(KAst *a, KAstNode n) {
    return keel_buffer_storage_KAstNode_push1(&a->nodes, n) != NULL;
}










static KToken ast_reenter(const KAst *a, size_t i, KLexer *lx, TKPpKind *pp) {
    KToken t = keel_buffer_KLexeme_ptr(&a->tokens, i)->token;
    keel_slice_char rest = { (size_t)((a->source.ptr + a->source.len) - t.ptr), t.ptr };
    lexer_init(lx, rest, NULL);
    return lexer_next(lx, pp);
}








static size_t ast_index_at(const KAst *a, size_t from, const char *ptr) {
    size_t k = from;
    while (k < a->tokens.len && keel_buffer_KLexeme_ptr(&a->tokens, k)->token.ptr < ptr) k++;
    return k;
}

static bool ast_scan_file(KAst *a,
                  KSymbolTable *symbols, bool headers_only) {
    a->nodes.len = 0;
    a->module = 0;
    a->error_token = 0;
    a->error_is_capacity = false;
    a->error_is_tags_limit = false;
    a->error_is_extent_limit = false;
    size_t i = 0, n = a->tokens.len;
    while (i < n && keel_buffer_KLexeme_ptr(&a->tokens, i)->directive) i++;
    if (i >= n || !ast_named(a, i, "module")) return false;

    KLexer lx;
    TKPpKind pp;
    ast_reenter(a, i, &lx, &pp);
    KModuleHeader header;
    KToken next;
    TKPpKind next_pp;
    bool capacity_hit;
    if (!parser_header_module_decl(&lx, &header, &next, &next_pp, &capacity_hit)) {
        a->error_token = i;
        a->error_is_capacity = capacity_hit;
        return false;
    }
    int module_arity = (int)(header.dim_count + header.tag_count + header.type_count);

    KAstNode mod = { .kind = K_AST_MODULE, .first = i, .anchor = i,
                     .alias = SIZE_MAX, .body_first = SIZE_MAX, .body_end = SIZE_MAX };
    mod.name_first = ast_index_at(a, i, header.module_name.ptr);
    mod.name_end = ast_index_at(a, mod.name_first, header.module_name.ptr + header.module_name.len);
    mod.dim_first = mod.dim_end = mod.tags_first = mod.tags_end =
        mod.type_first = mod.type_end = mod.name_end;
    if (header.dim_count > 0) {
        mod.dim_first = ast_index_at(a, mod.name_end, header.dims[0].ptr);
        KToken last = header.dims[header.dim_count - 1];
        mod.dim_end = ast_index_at(a, mod.dim_first, last.ptr + last.len);
    }
    if (header.tag_count > 0) {
        mod.tags_first = ast_index_at(a, mod.name_end, header.tags[0].ptr);
        KToken last = header.tags[header.tag_count - 1];
        mod.tags_end = ast_index_at(a, mod.tags_first, last.ptr + last.len);
    }
    if (header.type_count > 0) {
        mod.type_first = ast_index_at(a, mod.name_end, header.types[0].ptr);
        KToken last = header.types[header.type_count - 1];
        mod.type_end = ast_index_at(a, mod.type_first, last.ptr + last.len);
    }
    mod.end = ast_index_at(a, mod.name_end, next.ptr);
    if (mod.end <= i) return false;
    if (!ast_append(a, mod)) return false;
    i = mod.end;





    KSymbol symtab_storage[256];
    KSymbolTable local;
    k_symtab_init(&local, symtab_storage, 256);
    KSymbolTable *symtab = symbols ? symbols : &local;


    k_symtab_insert(symtab, header.module_name, K_SYM_MODULE, 0);

    while (i < n) {
        if (keel_buffer_KLexeme_ptr(&a->tokens, i)->directive) {

            size_t end = i;
            while (end < n && keel_buffer_KLexeme_ptr(&a->tokens, end)->directive) end++;
            if (!headers_only) {
                KAstNode d = { .kind = K_AST_OPAQUE, .first = i, .end = end, .anchor = i, .alias = SIZE_MAX,
                               .body_first = SIZE_MAX, .body_end = SIZE_MAX, .is_public = true };
                if (!ast_append(a, d)) return false;
            }
            i = end;
            continue;
        }
        size_t start = i;
        a->error_token = i;
        KAstNode node = { .first = start, .anchor = start, .alias = SIZE_MAX,
                          .body_first = SIZE_MAX, .body_end = SIZE_MAX,
                          .is_public = true };
        if (ast_named(a, i, "pub") || ast_named(a, i, "priv")) {
            node.is_public = ast_named(a, i, "pub");
            i++;
        }
        if (ast_named(a, i, "inline")) { node.is_inline = true; i++; }
        if (i >= n) return false;
        node.anchor = start;

        if (ast_named(a, i, "import") || ast_named(a, i, "import_c")) {
            bool c = ast_named(a, i, "import_c");
            ast_reenter(a, i, &lx, &pp);
            if (c) {
                KImportCDecl imp;
                if (!parser_header_import_c_decl(&lx, &imp, &next, &next_pp)) return false;
                node.kind = K_AST_IMPORT_C;
                node.name_first = ast_index_at(a, i, imp.header.ptr);
                node.name_end = ast_index_at(a, node.name_first, imp.header.ptr + imp.header.len);
            } else {
                KImportDecl imp;
                if (!parser_header_import_decl(&lx, &imp, &next, &next_pp)) return false;
                if (ast_named(a, start, "priv") || node.is_inline) return false;
                node.kind = K_AST_IMPORT;
                node.is_public = ast_named(a, start, "pub");
                node.name_first = ast_index_at(a, i, imp.module_name.ptr);
                node.name_end = ast_index_at(a, node.name_first, imp.module_name.ptr + imp.module_name.len);
                node.has_types = imp.has_types;
                node.clause_swapped = imp.swapped;
                node.alias = imp.alias.len ? ast_index_at(a, node.name_end, imp.alias.ptr) : SIZE_MAX;
            }
            node.end = ast_index_at(a, node.name_end, next.ptr);
        } else if (headers_only) {
            node.kind = K_AST_OPAQUE;
            node.end = ast_declaration_end(a, i, &node.body_first, &node.body_end);
            if (node.end > n) return false;
        } else if (ast_named(a, i, "extern_c")) {
            ast_reenter(a, i, &lx, &pp);
            KExternCDecl ext;
            parser_decls_extern_c_decl(&lx, &ext, &next, &next_pp);
            node.kind = K_AST_EXTERN_C;
            node.body_first = ast_index_at(a, i, ext.body.ptr);
            node.body_end = ast_index_at(a, node.body_first, ext.body.ptr + ext.body.len);
            node.end = ast_index_at(a, node.body_end, next.ptr);
        } else if (ast_named(a, i, "modifier")) {
            ast_reenter(a, i, &lx, &pp);
            KModifierDecl mdef;
            if (!parser_decls_modifier_decl(&lx, module_arity, symtab, &mdef, &next, &next_pp))
                return false;
            keel_buffer_KSymbol_ptr(symtab, symtab->len-1)->dim_arity=(int)header.dim_count;
            node.kind = K_AST_MODIFIER;
            node.name_first = ast_index_at(a, i, mdef.name.ptr);
            node.name_end = ast_index_at(a, node.name_first, mdef.name.ptr + mdef.name.len);
            node.body_first = ast_index_at(a, node.name_end, mdef.body.ptr);
            node.body_end = ast_index_at(a, node.body_first, mdef.body.ptr + mdef.body.len);
            node.end = ast_index_at(a, node.body_end, next.ptr);
        } else if (ast_named(a, i, "tags") && ast_punct(a, i + 1, "[")) {


            node.end = ast_declaration_end(a, i, &node.body_first, &node.body_end);
            if (node.end <= start || node.end > n) return false;
            node.kind = K_AST_TAGS;
            node.name_first = node.name_end = i + 1;
        } else if (ast_named(a, i, "tags")) {
            KToken kw = ast_reenter(a, i, &lx, &pp);
            KTagsDecl tdef;
            if (!parser_decls_tags_decl(&lx, kw, symtab, &tdef, &next, &next_pp)) {
                if (tdef.over_limit) { a->error_token = i + 1; a->error_is_tags_limit = true; }
                return false;
            }
            node.kind = K_AST_TAGS;
            node.name_first = ast_index_at(a, i, tdef.name.ptr);
            node.name_end = ast_index_at(a, node.name_first, tdef.name.ptr + tdef.name.len);
            node.end = ast_index_at(a, node.name_end, next.ptr);
        } else if ((ast_named(a, i, "struct") || ast_named(a, i, "union")) &&
                   (ast_punct(a,i+1,"{") || ast_punct(a,i+2,"{"))) {
            KToken kw = ast_reenter(a, i, &lx, &pp);
            KStructDecl sdef;
            if (!parser_decls_struct_decl(&lx, kw, symtab, &sdef, &next, &next_pp)) return false;
            size_t after_name = i;
            if (sdef.tag_name.len != 0) {
                node.kind = K_AST_TYPE;
                node.name_first = ast_index_at(a, i, sdef.tag_name.ptr);
                node.name_end = ast_index_at(a, node.name_first, sdef.tag_name.ptr + sdef.tag_name.len);
                after_name = node.name_end;
            } else {
                node.kind = K_AST_OPAQUE;
            }
            node.body_first = ast_index_at(a, after_name, sdef.body.ptr);
            node.body_end = ast_index_at(a, node.body_first, sdef.body.ptr + sdef.body.len);
            node.end = ast_index_at(a, node.body_end, next.ptr);
            for(size_t k=0;k<sdef.name_count;k++) {
                if(!ast_append(a,node))return false;
                node.kind=K_AST_VARIABLE;
                node.name_first=ast_index_at(a,i,sdef.names[k].ptr);
                node.name_end=ast_index_at(a,node.name_first,sdef.names[k].ptr+sdef.names[k].len);
            }
        } else if (ast_named(a, i, "array") && symbols) {
            KToken kw=ast_reenter(a,i,&lx,&pp);
            KArrayDecl decl;
            if(!parser_decls_decl_array(&lx,kw,symtab,&decl,&next,&next_pp))return false;
            node.kind=K_AST_VARIABLE;
            node.end=ast_index_at(a,i,next.ptr);
            for(size_t k=0;k<decl.name_count;k++) {
                node.name_first=ast_index_at(a,i,decl.names[k].ptr);
                node.name_end=ast_index_at(a,node.name_first,decl.names[k].ptr+decl.names[k].len);
                node.dim_first=ast_index_at(a,node.name_end,decl.dims[k].ptr);
                node.dim_end=ast_index_at(a,node.dim_first,decl.dims[k].ptr+decl.dims[k].len);
                if(k+1<decl.name_count&&!ast_append(a,node))return false;
            }
        } else if (ast_named(a, i, "constexpr")) {
            ast_reenter(a, i, &lx, &pp);
            KConstexprDecl cdef;
            node.kind = K_AST_CONSTEXPR;
            if (!parser_decls_decl_constexpr(&lx, symtab, &cdef, &next, &next_pp)) {


                node.end = ast_declaration_end(a, i, &node.body_first, &node.body_end);
                if (node.end <= start || node.end > n) return false;
                node.body_first = node.body_end = SIZE_MAX;
            } else {
                if (cdef.has_name) {
                    node.name_first = ast_index_at(a, i, cdef.name.ptr);
                    node.name_end = ast_index_at(a, node.name_first, cdef.name.ptr + cdef.name.len);
                }
                node.end = ast_index_at(a, i, next.ptr);
            }
        } else if (ast_named(a, i, "extent")) {
            KToken kw = ast_reenter(a, i, &lx, &pp);
            KExtentDecl edef;
            if (parser_decls_extent_decl(&lx, kw, symtab, &edef, &next, &next_pp)) {



                node.kind = K_AST_TYPE;
                node.dim_first=ast_index_at(a,i,edef.dim_names[0].ptr);
                node.dim_end=ast_index_at(a,node.dim_first,edef.body.ptr);
                node.name_first = ast_index_at(a, i, edef.name.ptr);
                node.name_end = ast_index_at(a, node.name_first,
                                         edef.name.ptr + edef.name.len);
                node.body_first = ast_index_at(a, node.name_end, edef.body.ptr);
                node.body_end = ast_index_at(a, node.body_first,
                                         edef.body.ptr + edef.body.len);
                node.end = ast_index_at(a, node.body_end, next.ptr);
            } else {
                if (edef.over_limit) { a->error_token = i + 2; a->error_is_extent_limit = true; return false; }
                node.end = ast_declaration_end(a, i, &node.body_first, &node.body_end);
                if (node.end <= start || node.end > n) return false;
                node.kind = K_AST_OPAQUE;
            }
        } else if (ast_named(a, i, "protocol") && i + 2 < n &&
                   token_is_ident(keel_buffer_KLexeme_ptr(&a->tokens, i + 1)->token) &&
                   (ast_named(a, i + 2, "type") || ast_punct(a, i + 2, "["))) {


            KToken kw = ast_reenter(a, i, &lx, &pp);
            KProtocolDecl pdef;
            if (!parser_decls_decl_protocol(&lx, kw, symtab, &pdef, &next, &next_pp)) return false;
            node.kind = K_AST_PROTOCOL;
            node.name_first = ast_index_at(a, i, pdef.name.ptr);
            node.name_end = ast_index_at(a, node.name_first, pdef.name.ptr + pdef.name.len);
            node.end = ast_index_at(a, node.name_end, next.ptr);
        } else if (ast_named(a, i, "instance") && i + 1 < n &&
                   token_is_ident(keel_buffer_KLexeme_ptr(&a->tokens, i + 1)->token)) {


            node.end = ast_declaration_end(a, i, &node.body_first, &node.body_end);
            if (node.end <= start || node.end > n) return false;
            node.kind = K_AST_INSTANCE;
            node.name_first = i + 1;
            node.name_end = node.end;
            while (node.name_end > node.name_first && ast_punct(a, node.name_end - 1, ";")) node.name_end--;
        } else if (ast_named(a, i, "typedef")) {
            KToken kw = ast_reenter(a, i, &lx, &pp);
            KTypedefDecl tdef;
            if (parser_decls_decl_typedef(&lx, kw, symtab, &tdef, &next, &next_pp) &&
                tdef.name_count > 0) {
                node.kind = K_AST_TYPE;
                node.end = ast_index_at(a, i, next.ptr);




                for (size_t k = 0; k + 1 < tdef.name_count; k++) {
                    KAstNode extra = node;
                    extra.name_first = ast_index_at(a, i, tdef.names[k].ptr);
                    extra.name_end = ast_index_at(a, extra.name_first,
                                              tdef.names[k].ptr + tdef.names[k].len);
                    if (!ast_append(a, extra)) return false;
                }
                keel_slice_char last = tdef.names[tdef.name_count - 1];
                node.name_first = ast_index_at(a, i, last.ptr);
                node.name_end = ast_index_at(a, node.name_first, last.ptr + last.len);
            } else {


                node.end = ast_declaration_end(a, i, &node.body_first, &node.body_end);
                if (node.end <= start || node.end > n) return false;
                node.kind = K_AST_OPAQUE;
            }
        } else {
            node.end = ast_declaration_end(a, i, &node.body_first, &node.body_end);
            if (node.end <= start || node.end > n) return false;
            node.kind = K_AST_OPAQUE;









            KToken kw = ast_reenter(a, i, &lx, &pp);
            const char *limit = node.end < n ? keel_buffer_KLexeme_ptr(&a->tokens, node.end)->token.ptr
                                             : a->source.ptr + a->source.len;
            KToken begin = parser_declarator_find_start(&lx, kw, limit);


            KLexer typed=lx; KToken type_first=kw,type_next={0};
            while(token_spelled(type_first,"const")||token_spelled(type_first,"volatile")||
                  token_spelled(type_first,"static")||token_spelled(type_first,"extern"))
                type_first=lexer_next(&typed,&pp);
            KSpecifier spec;
            bool type_ok=parser_declarator_known_type(&typed,type_first,symtab,&spec,&type_next,&pp);


            if(type_ok && spec.kind!=K_SPEC_NONE)begin=type_next;
            if (begin.len != 0) {
                KToken tok = kw;
                while (tok.len != 0 && tok.ptr < begin.ptr)
                    tok = lexer_next(&lx, &pp);
                KDeclarator declarator;
                while (tok.len != 0 &&
                    parser_declarator_scan(&lx, tok, &declarator, &next, &next_pp) &&
                    declarator.name.len != 0) {
                    size_t name_first = ast_index_at(a, i, declarator.name.ptr);
                    size_t name_end = ast_index_at(a, name_first,
                                               declarator.name.ptr + declarator.name.len);
                    if (name_end <= node.end) {
                        node.kind = declarator.has_function_suffix &&
                                    !declarator.parenthesized
                                    ? K_AST_FUNCTION : K_AST_VARIABLE;
                        node.name_first = name_first;
                        node.name_end = name_end;
                    }
                    if(node.kind==K_AST_FUNCTION)break;
                    if(token_is_punct(next,"=")) {
                        static const char *const terms[]={",",";"}; size_t which;
                        KToken value=lexer_next(&lx,&next_pp);
                        parser_scan_opaque_until(&lx,value,terms,2,&which,&next,&next_pp);
                    }
                    if(!token_is_punct(next,","))break;
                    if(!ast_append(a,node))return false;
                    tok=lexer_next(&lx,&next_pp);
                }
            }
        }

        if ((node.kind == K_AST_FUNCTION || node.kind == K_AST_VARIABLE) && !node.is_inline &&
            node.is_public && !ast_named(a, start, "pub") && node.name_first != node.name_end) {
            for (size_t j = start; j < node.name_first; j++)
                if (ast_named(a, j, "static")) { node.is_public = false; break; }
        }
        if (node.end <= start) return false;
        if (!ast_append(a, node)) return false;
        i = node.end;
    }
    return true;
}

bool ast_parse_headers(KAst *a) {
    return ast_scan_file(a, NULL, true);
}
bool ast_collect(KAst *a, KSymbolTable *symbols) {
    a->symbols = symbols;
    return ast_scan_file(a, symbols, false);
}


bool ast_parse(KAst *a) {
    return ast_scan_file(a, NULL, false);
}



static bool ast_is_decl_node(const KAstNode *d) {
    return (d->kind == K_AST_TYPE || d->kind == K_AST_TAGS || d->kind == K_AST_FUNCTION ||
            d->kind == K_AST_VARIABLE || d->kind == K_AST_CONSTEXPR) && d->name_first < d->name_end;
}

static size_t ast_name_hash(const char *p, size_t len) {
    size_t h = 1469598103934665603u;
    for (size_t i = 0; i < len; i++) h = (h ^ (unsigned char)p[i]) * 1099511628211u;
    return h;
}


size_t ast_decl_slots(const KAst *a) {
    size_t n = 8;
    while (n < 2 * (a->nodes.len + 1)) n *= 2;
    return n;
}





void ast_index_decls(KAst *a, size_t *slots, size_t n) {
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&a->nodes, k);
        if (!ast_is_decl_node(d)) continue;
        keel_slice_char name = keel_buffer_KLexeme_ptr(&a->tokens, d->name_first)->token;
        size_t s = ast_name_hash(name.ptr, name.len) & (n - 1);
        while (slots[s]) s = (s + 1) & (n - 1);
        slots[s] = k + 1;
    }
    a->decl_slots = slots;
    a->decl_slots_n = n;
}


const KAstNode *ast_decl_named(const KAst *a, const char *name, size_t len) {
    size_t n = a->decl_slots_n;
    for (size_t s = ast_name_hash(name, len) & (n - 1); a->decl_slots[s]; s = (s + 1) & (n - 1)) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&a->nodes, a->decl_slots[s] - 1);
        keel_slice_char t = keel_buffer_KLexeme_ptr(&a->tokens, d->name_first)->token;
        if (t.len == len && memcmp(t.ptr, name, len) == 0) return d;
    }
    return NULL;
}
