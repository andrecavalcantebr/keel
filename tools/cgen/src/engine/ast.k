/*
   FILE: ast.k
   DESC: The retained file-level AST and its storage
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module ast;
import_c "engine/ast_types.h";
import_c "engine/parser/parser.h";
import_c <stdint.h>;
import_c <string.h>;
import lexer;
import token;
import group_depth;
import parser.header;
import parser.scan;
import parser.declarator;
import parser.decls;
/* engine/ast.k — the file-level syntax tree: the declarations of a module, its imports, and the index
 * of the names it declares (keel-spec §2.2). Level 1: the C bodies are the same, the names are the
 * module's. k_lexemes stays C, in a `priv extern_c` block (keel-spec §2.3: its content is not
 * translated). */

priv bool named(const KAst *a, size_t i, const char *s) {
    return i < a->tokens.len && token.spelled(keel_buffer_KLexeme_ptr(&a->tokens, i)->token, s);
}

priv bool punct(const KAst *a, size_t i, const char *s) {
    return i < a->tokens.len && token.is_punct(keel_buffer_KLexeme_ptr(&a->tokens, i)->token, s);
}

priv extern_c {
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
}

priv size_t balanced(const KAst *a, size_t i, const char *open, const char *close) {
    /* the braces of a body, counted per alternative of a conditional group (spec §2.4);
       the other pairs keep the plain count */
    if (strcmp(open, "{") == 0) {
        KGroupDepth gd;
        group_depth.init(&gd, K_GROUP_KIND_BRACE);
        for (size_t j = i; j < a->tokens.len; j++) {
            const KLexeme *l = keel_buffer_KLexeme_ptr(&a->tokens, j);
            group_depth.feed(&gd, l->token, l->pp_kind);
            if (gd.depth == 0 && gd.groups == 0 && (punct(a, j, close) || l->pp_kind == TK_PP_ENDIF)) return j + 1;
        }
        return SIZE_MAX;
    }
    size_t depth = 0;
    for (size_t j = i; j < a->tokens.len; j++) {
        if (punct(a, j, open)) depth++;
        if (punct(a, j, close) && --depth == 0) return j + 1;
    }
    return SIZE_MAX;
}

/* Stop at a file-level semicolon or after a braced definition. Only reached
   for function and variable declarations (below), and for a typedef that
   parser.decls.decl_typedef turned down — every other kind has a complete
   recognizer in engine/parser/parser.h now, and consumes its own terminator
   (parser.decls.decl_keel does not yet handle a function's parameter group —
   parser.h's own note on it: "no trailing suffix ... yet" — so a declarator
   followed by '(' still has to be found this way). */
priv size_t declaration_end(const KAst *a, size_t i, size_t *body_first,
                              size_t *body_end) {
    size_t paren = 0, bracket = 0;
    bool initializer = false;
    *body_first = *body_end = SIZE_MAX;
    for (size_t j = i; j < a->tokens.len; j++) {
        if (punct(a, j, "(")) paren++;
        else if (punct(a, j, ")") && paren) paren--;
        else if (punct(a, j, "[")) bracket++;
        else if (punct(a, j, "]") && bracket) bracket--;
        else if (!paren && !bracket && punct(a, j, "=")) initializer = true;
        else if (!paren && !bracket && punct(a, j, "{")) {
            size_t after = balanced(a, j, "{", "}");
            if (after == SIZE_MAX) return SIZE_MAX;
            *body_first = j + 1;
            *body_end = after > j ? after - 1 : j;
            if (named(a, i, "typedef") || initializer) {
                j = after - 1;
                continue;
            }
            return punct(a, after, ";") ? after + 1 : after;
        } else if (!paren && !bracket && punct(a, j, ";")) return j + 1;
    }
    return SIZE_MAX;
}

priv bool append(KAst *a, KAstNode n) {
    return keel_buffer_storage_KAstNode_push1(&a->nodes, n) != NULL;
}

/* Re-enters the token stream at (*keel_buffer_KLexeme_ptr(&a->tokens, i)), through a throwaway lx, so
   the recognizers of engine/parser/parser.h — each written against a live KLexer,
   one lexer_next call at a time — can be called from here without
   re-lexing the file from its start. Diagnostics are NOT re-emitted through
   it (NULL sink): the whole file was already lexed once, with the real
   sink, before ast.parse ever runs (tool/stop_parse.k) — this second,
   local lex, over the tail of the same source buffer, would just repeat
   them. Returns keel_buffer_KLexeme_ptr(&a->tokens, i)->token itself, read as the recognizers expect
   ("first" already consumed), with `lx` positioned right after it. */
priv child KToken reenter(const KAst *a, size_t i, parent KLexer *lx, TKPpKind *pp) {
    KToken t = keel_buffer_KLexeme_ptr(&a->tokens, i)->token;
    keel_slice_char rest = { (size_t)((a->source.ptr + a->source.len) - t.ptr), t.ptr };
    lexer.init(lx, rest, NULL);
    return lexer.next(lx, pp);
}

/* The index, searching from `from`, of the first token whose spelling
   begins at or after `ptr` — converts a recognizer's keel_slice_char result
   back into the token-index pairs every KAstNode field already uses. Also
   correct for an empty span (parser.scan.braced_opaque's empty body): `ptr` then
   names a byte position between two tokens, not the start of any real one,
   and this returns the token right after it — the same index for both ends,
   exactly the empty-range convention this file already used. */
priv size_t index_at(const KAst *a, size_t from, const char *ptr) {
    size_t k = from;
    while (k < a->tokens.len && keel_buffer_KLexeme_ptr(&a->tokens, k)->token.ptr < ptr) k++;
    return k;
}

priv bool scan_file(KAst *a,
                  KSymbolTable *symbols, bool headers_only) {
    a->nodes.len = 0;
    a->module = 0;
    a->error_token = 0;
    a->error_is_capacity = false;
    a->error_is_tags_limit = false;
    a->error_is_extent_limit = false;
    size_t i = 0, n = a->tokens.len;
    while (i < n && keel_buffer_KLexeme_ptr(&a->tokens, i)->directive) i++;
    if (i >= n || !named(a, i, "module")) return false;

    KLexer lx;
    TKPpKind pp;
    reenter(a, i, &lx, &pp);
    KModuleHeader header;
    KToken next;
    TKPpKind next_pp;
    bool capacity_hit;
    if (!parser.header.module_decl(&lx, &header, &next, &next_pp, &capacity_hit)) {
        a->error_token = i;
        a->error_is_capacity = capacity_hit;
        return false;
    }
    int module_arity = (int)(header.dim_count + header.tag_count + header.type_count);

    KAstNode mod = { .kind = K_AST_MODULE, .first = i, .anchor = i,
                     .alias = SIZE_MAX, .body_first = SIZE_MAX, .body_end = SIZE_MAX };
    mod.name_first = index_at(a, i, header.module_name.ptr);
    mod.name_end = index_at(a, mod.name_first, header.module_name.ptr + header.module_name.len);
    mod.dim_first = mod.dim_end = mod.tags_first = mod.tags_end =
        mod.type_first = mod.type_end = mod.name_end;
    if (header.dim_count > 0) {
        mod.dim_first = index_at(a, mod.name_end, header.dims[0].ptr);
        KToken last = header.dims[header.dim_count - 1];
        mod.dim_end = index_at(a, mod.dim_first, last.ptr + last.len);
    }
    if (header.tag_count > 0) {
        mod.tags_first = index_at(a, mod.name_end, header.tags[0].ptr);
        KToken last = header.tags[header.tag_count - 1];
        mod.tags_end = index_at(a, mod.tags_first, last.ptr + last.len);
    }
    if (header.type_count > 0) {
        mod.type_first = index_at(a, mod.name_end, header.types[0].ptr);
        KToken last = header.types[header.type_count - 1];
        mod.type_end = index_at(a, mod.type_first, last.ptr + last.len);
    }
    mod.end = index_at(a, mod.name_end, next.ptr);
    if (mod.end <= i) return false;
    if (!append(a, mod)) return false;
    i = mod.end;

    /* The declaring module's own symbols (locally-declared types, modifiers,
       tags and constants) — engine/symtab.h: "the caller gives the
       storage", same as `nodes` above. 256 is an arbitrary limit, well past
       any keel module seen so far. */
    KSymbol symtab_storage[256];
    KSymbolTable local;
    k_symtab_init(&local, symtab_storage, 256);
    KSymbolTable *symtab = symbols ? symbols : &local;
    /* The module's own name is the qualifier of its own symbols (spec §2.5): an entry without `origin`,
       which only `names.resolve` reads, so `own.mat(C, R)` inside module `own` is the modifier. */
    k_symtab_insert(symtab, header.module_name, K_SYM_MODULE, 0);

    while (i < n) {
        if (keel_buffer_KLexeme_ptr(&a->tokens, i)->directive) {
            /* a file-level preprocessor line is opaque C: the type header carries it */
            size_t end = i;
            while (end < n && keel_buffer_KLexeme_ptr(&a->tokens, end)->directive) end++;
            if (!headers_only) {
                KAstNode d = { .kind = K_AST_OPAQUE, .first = i, .end = end, .anchor = i, .alias = SIZE_MAX,
                               .body_first = SIZE_MAX, .body_end = SIZE_MAX, .is_public = true };
                if (!append(a, d)) return false;
            }
            i = end;
            continue;
        }
        size_t start = i;
        a->error_token = i;
        KAstNode node = { .first = start, .anchor = start, .alias = SIZE_MAX,
                          .body_first = SIZE_MAX, .body_end = SIZE_MAX,
                          .is_public = true };
        if (named(a, i, "pub") || named(a, i, "priv")) {
            node.is_public = named(a, i, "pub");
            i++;
        }
        if (named(a, i, "inline")) { node.is_inline = true; i++; }
        if (i >= n) return false;
        node.anchor = start;

        if (named(a, i, "import") || named(a, i, "import_c")) {
            bool c = named(a, i, "import_c");
            reenter(a, i, &lx, &pp);
            if (c) {
                KImportCDecl imp;
                if (!parser.header.import_c_decl(&lx, &imp, &next, &next_pp)) return false;
                node.kind = K_AST_IMPORT_C;
                node.name_first = index_at(a, i, imp.header.ptr);
                node.name_end = index_at(a, node.name_first, imp.header.ptr + imp.header.len);
            } else {
                KImportDecl imp;
                if (!parser.header.import_decl(&lx, &imp, &next, &next_pp)) return false;
                if (named(a, start, "priv") || node.is_inline) return false;
                node.kind = K_AST_IMPORT;
                node.is_public = named(a, start, "pub");
                node.name_first = index_at(a, i, imp.module_name.ptr);
                node.name_end = index_at(a, node.name_first, imp.module_name.ptr + imp.module_name.len);
                node.has_types = imp.has_types;
                node.clause_swapped = imp.swapped;
                node.alias = imp.alias.len ? index_at(a, node.name_end, imp.alias.ptr) : SIZE_MAX;
            }
            node.end = index_at(a, node.name_end, next.ptr);
        } else if (headers_only) {
            node.kind = K_AST_OPAQUE;
            node.end = declaration_end(a, i, &node.body_first, &node.body_end);
            if (node.end > n) return false;
        } else if (named(a, i, "extern_c")) {
            reenter(a, i, &lx, &pp);
            KExternCDecl ext;
            parser.decls.extern_c_decl(&lx, &ext, &next, &next_pp);
            node.kind = K_AST_EXTERN_C;
            node.body_first = index_at(a, i, ext.body.ptr);
            node.body_end = index_at(a, node.body_first, ext.body.ptr + ext.body.len);
            node.end = index_at(a, node.body_end, next.ptr);
        } else if (named(a, i, "modifier")) {
            reenter(a, i, &lx, &pp);
            KModifierDecl mdef;
            if (!parser.decls.modifier_decl(&lx, module_arity, symtab, &mdef, &next, &next_pp))
                return false;
            keel_buffer_KSymbol_ptr(symtab, symtab->len-1)->dim_arity=(int)header.dim_count;
            node.kind = K_AST_MODIFIER;
            node.name_first = index_at(a, i, mdef.name.ptr);
            node.name_end = index_at(a, node.name_first, mdef.name.ptr + mdef.name.len);
            node.body_first = index_at(a, node.name_end, mdef.body.ptr);
            node.body_end = index_at(a, node.body_first, mdef.body.ptr + mdef.body.len);
            node.end = index_at(a, node.body_end, next.ptr);
        } else if (named(a, i, "tags") && punct(a, i + 1, "[")) {
            /* `tags [ ... ];` names no set: kept as an unnamed node, so the
               collection can say unnamed-tags instead of failing the parse */
            node.end = declaration_end(a, i, &node.body_first, &node.body_end);
            if (node.end <= start || node.end > n) return false;
            node.kind = K_AST_TAGS;
            node.name_first = node.name_end = i + 1;
        } else if (named(a, i, "tags")) {
            KToken kw = reenter(a, i, &lx, &pp);
            KTagsDecl tdef;
            if (!parser.decls.tags_decl(&lx, kw, symtab, &tdef, &next, &next_pp)) {
                if (tdef.over_limit) { a->error_token = i + 1; a->error_is_tags_limit = true; }
                return false;
            }
            node.kind = K_AST_TAGS;
            node.name_first = index_at(a, i, tdef.name.ptr);
            node.name_end = index_at(a, node.name_first, tdef.name.ptr + tdef.name.len);
            node.end = index_at(a, node.name_end, next.ptr);
        } else if ((named(a, i, "struct") || named(a, i, "union")) &&
                   (punct(a,i+1,"{") || punct(a,i+2,"{"))) {
            KToken kw = reenter(a, i, &lx, &pp);
            KStructDecl sdef;
            if (!parser.decls.struct_decl(&lx, kw, symtab, &sdef, &next, &next_pp)) return false;
            size_t after_name = i;
            if (sdef.tag_name.len != 0) {
                node.kind = K_AST_TYPE;
                node.name_first = index_at(a, i, sdef.tag_name.ptr);
                node.name_end = index_at(a, node.name_first, sdef.tag_name.ptr + sdef.tag_name.len);
                after_name = node.name_end;
            } else {
                node.kind = K_AST_OPAQUE;
            }
            node.body_first = index_at(a, after_name, sdef.body.ptr);
            node.body_end = index_at(a, node.body_first, sdef.body.ptr + sdef.body.len);
            node.end = index_at(a, node.body_end, next.ptr);
            for(size_t k=0;k<sdef.name_count;k++) {
                if(!append(a,node))return false;
                node.kind=K_AST_VARIABLE;
                node.name_first=index_at(a,i,sdef.names[k].ptr);
                node.name_end=index_at(a,node.name_first,sdef.names[k].ptr+sdef.names[k].len);
            }
        } else if (named(a, i, "array") && symbols) {
            KToken kw=reenter(a,i,&lx,&pp);
            KArrayDecl decl;
            if(!parser.decls.decl_array(&lx,kw,symtab,&decl,&next,&next_pp))return false;
            node.kind=K_AST_VARIABLE;
            node.end=index_at(a,i,next.ptr);
            for(size_t k=0;k<decl.name_count;k++) {
                node.name_first=index_at(a,i,decl.names[k].ptr);
                node.name_end=index_at(a,node.name_first,decl.names[k].ptr+decl.names[k].len);
                node.dim_first=index_at(a,node.name_end,decl.dims[k].ptr);
                node.dim_end=index_at(a,node.dim_first,decl.dims[k].ptr+decl.dims[k].len);
                if(k+1<decl.name_count&&!append(a,node))return false;
            }
        } else if (named(a, i, "constexpr")) {
            reenter(a, i, &lx, &pp);
            KConstexprDecl cdef;
            node.kind = K_AST_CONSTEXPR;
            if (!parser.decls.decl_constexpr(&lx, symtab, &cdef, &next, &next_pp)) {
                /* `=` at the top with no name before it: kept unnamed, so the
                   collection can say why (constexpr-name-missing, nonscalar-constexpr) */
                node.end = declaration_end(a, i, &node.body_first, &node.body_end);
                if (node.end <= start || node.end > n) return false;
                node.body_first = node.body_end = SIZE_MAX;
            } else {
                if (cdef.has_name) {
                    node.name_first = index_at(a, i, cdef.name.ptr);
                    node.name_end = index_at(a, node.name_first, cdef.name.ptr + cdef.name.len);
                }
                node.end = index_at(a, i, next.ptr);
            }
        } else if (named(a, i, "extent")) {
            KToken kw = reenter(a, i, &lx, &pp);
            KExtentDecl edef;
            if (parser.decls.extent_decl(&lx, kw, symtab, &edef, &next, &next_pp)) {
                /* `extent struct X [...] {...};` declares the type X
                   (keel-spec §4.11); without this branch it fell to the
                   generic path and came out as a variable. */
                node.kind = K_AST_TYPE;
                node.dim_first=index_at(a,i,edef.dim_names[0].ptr);
                node.dim_end=index_at(a,node.dim_first,edef.body.ptr);
                node.name_first = index_at(a, i, edef.name.ptr);
                node.name_end = index_at(a, node.name_first,
                                         edef.name.ptr + edef.name.len);
                node.body_first = index_at(a, node.name_end, edef.body.ptr);
                node.body_end = index_at(a, node.body_first,
                                         edef.body.ptr + edef.body.len);
                node.end = index_at(a, node.body_end, next.ptr);
            } else {
                if (edef.over_limit) { a->error_token = i + 2; a->error_is_extent_limit = true; return false; }
                node.end = declaration_end(a, i, &node.body_first, &node.body_end);
                if (node.end <= start || node.end > n) return false;
                node.kind = K_AST_OPAQUE;
            }
        } else if (named(a, i, "protocol") && i + 2 < n &&
                   token.is_ident(keel_buffer_KLexeme_ptr(&a->tokens, i + 1)->token) &&
                   (named(a, i + 2, "type") || punct(a, i + 2, "["))) {
            /* decl-protocol (keel-spec §2.2, §5.1): `protocol` is contextual,
               so only `protocol NAME type` or `protocol NAME [` opens one */
            KToken kw = reenter(a, i, &lx, &pp);
            KProtocolDecl pdef;
            if (!parser.decls.decl_protocol(&lx, kw, symtab, &pdef, &next, &next_pp)) return false;
            node.kind = K_AST_PROTOCOL;
            node.name_first = index_at(a, i, pdef.name.ptr);
            node.name_end = index_at(a, node.name_first, pdef.name.ptr + pdef.name.len);
            node.end = index_at(a, node.name_end, next.ptr);
        } else if (named(a, i, "instance") && i + 1 < n &&
                   token.is_ident(keel_buffer_KLexeme_ptr(&a->tokens, i + 1)->token)) {
            /* decl-instance (keel-spec §2.2, §4.3): `instance known-type ;`
               names no symbol; the span of the type is what the node keeps */
            node.end = declaration_end(a, i, &node.body_first, &node.body_end);
            if (node.end <= start || node.end > n) return false;
            node.kind = K_AST_INSTANCE;
            node.name_first = i + 1;
            node.name_end = node.end;
            while (node.name_end > node.name_first && punct(a, node.name_end - 1, ";")) node.name_end--;
        } else if (named(a, i, "typedef")) {
            KToken kw = reenter(a, i, &lx, &pp);
            KTypedefDecl tdef;
            if (parser.decls.decl_typedef(&lx, kw, symtab, &tdef, &next, &next_pp) &&
                tdef.name_count > 0) {
                node.kind = K_AST_TYPE;
                node.end = index_at(a, i, next.ptr);
                /* One declaration, several declared types (keel-spec §2.2's
                   comma list): a node each, in declaration order, sharing
                   the span and the anchor — they are one declaration. The
                   last name is the node the loop appends below. */
                for (size_t k = 0; k + 1 < tdef.name_count; k++) {
                    KAstNode extra = node;
                    extra.name_first = index_at(a, i, tdef.names[k].ptr);
                    extra.name_end = index_at(a, extra.name_first,
                                              tdef.names[k].ptr + tdef.names[k].len);
                    if (!append(a, extra)) return false;
                }
                keel_slice_char last = tdef.names[tdef.name_count - 1];
                node.name_first = index_at(a, i, last.ptr);
                node.name_end = index_at(a, node.name_first, last.ptr + last.len);
            } else {
                /* top-decl's own `<opaque>` alternative: a typedef that does
                   not fit the production is preserved, not rejected. */
                node.end = declaration_end(a, i, &node.body_first, &node.body_end);
                if (node.end <= start || node.end > n) return false;
                node.kind = K_AST_OPAQUE;
            }
        } else {
            node.end = declaration_end(a, i, &node.body_first, &node.body_end);
            if (node.end <= start || node.end > n) return false;
            node.kind = K_AST_OPAQUE;

            /* decl-function and decl-keel (keel-spec §2.2) share a shape:
               a specifier, then a declarator. Only the declarator's own
               suffixes say which — a parameter group straight on the name
               is a function, anything else declares an object. Reading
               the last IDENT before the ';' instead dropped every name
               ending in a suffix: `const char *NAMES[3]` and
               `array Person people[4]` named nothing at all, and a node
               with no name is skipped by the dump. */
            KToken kw = reenter(a, i, &lx, &pp);
            const char *limit = node.end < n ? keel_buffer_KLexeme_ptr(&a->tokens, node.end)->token.ptr
                                             : a->source.ptr + a->source.len;
            KToken begin = parser.declarator.find_start(&lx, kw, limit);
            /* Prefer the imported/local signature over the C fallback:
               a modifier may consume several arguments before its declarator. */
            KLexer typed=lx; KToken type_first=kw,type_next={0};
            while(token.spelled(type_first,"const")||token.spelled(type_first,"volatile")||
                  token.spelled(type_first,"static")||token.spelled(type_first,"extern"))
                type_first=lexer.next(&typed,&pp);
            KSpecifier spec;
            bool type_ok=parser.declarator.known_type(&typed,type_first,symtab,&spec,&type_next,&pp);
            /* Inside a generic, its own modifier can omit its arguments;
               the declarator fallback preserves that template signature. */
            if(type_ok && spec.kind!=K_SPEC_NONE)begin=type_next;
            if (begin.len != 0) {
                KToken tok = kw;
                while (tok.len != 0 && tok.ptr < begin.ptr)
                    tok = lexer.next(&lx, &pp);
                KDeclarator declarator;
                while (tok.len != 0 &&
                    parser.declarator.scan(&lx, tok, &declarator, &next, &next_pp) &&
                    declarator.name.len != 0) {
                    size_t name_first = index_at(a, i, declarator.name.ptr);
                    size_t name_end = index_at(a, name_first,
                                               declarator.name.ptr + declarator.name.len);
                    if (name_end <= node.end) {
                        node.kind = declarator.has_function_suffix &&
                                    !declarator.parenthesized
                                    ? K_AST_FUNCTION : K_AST_VARIABLE;
                        node.name_first = name_first;
                        node.name_end = name_end;
                    }
                    if(node.kind==K_AST_FUNCTION)break;
                    if(token.is_punct(next,"=")) {
                        static const char *const terms[]={",",";"}; size_t which;
                        KToken value=lexer.next(&lx,&next_pp);
                        parser.scan.opaque_until(&lx,value,terms,2,&which,&next,&next_pp);
                    }
                    if(!token.is_punct(next,","))break;
                    if(!append(a,node))return false;
                    tok=lexer.next(&lx,&next_pp);
                }
            }
        }
        /* `static` without `pub` is `priv` (spec §4.1, rule 4): internal linkage is not interface */
        if ((node.kind == K_AST_FUNCTION || node.kind == K_AST_VARIABLE) && !node.is_inline &&
            node.is_public && !named(a, start, "pub") && node.name_first != node.name_end) {
            for (size_t j = start; j < node.name_first; j++)
                if (named(a, j, "static")) { node.is_public = false; break; }
        }
        if (node.end <= start) return false;
        if (!append(a, node)) return false;
        i = node.end;
    }
    return true;
}

pub bool parse_headers(KAst *a) {
    return scan_file(a, NULL, true);
}
pub bool collect(KAst *a, KSymbolTable *symbols) {
    a->symbols = symbols;
    return scan_file(a, symbols, false);
}
/* Caller supplies nodes via ast->nodes; each parse resets its length.
 * Returns false on malformed/truncated input or insufficient capacity. */
pub bool parse(KAst *a) {
    return scan_file(a, NULL, false);
}

/* ---- the index of declared names (emit.shared.declared_at) ---- */

priv bool is_decl_node(const KAstNode *d) {
    return (d->kind == K_AST_TYPE || d->kind == K_AST_TAGS || d->kind == K_AST_FUNCTION ||
            d->kind == K_AST_VARIABLE || d->kind == K_AST_CONSTEXPR) && d->name_first < d->name_end;
}

priv size_t name_hash(const char *p, size_t len) {
    size_t h = 1469598103934665603u;
    for (size_t i = 0; i < len; i++) h = (h ^ (unsigned char)p[i]) * 1099511628211u;
    return h;
}

/* The slots ast.decl_slots needs for `a` (a power of two, at least twice the nodes). */
pub size_t decl_slots(const KAst *a) {
    size_t n = 8;
    while (n < 2 * (a->nodes.len + 1)) n *= 2;
    return n;
}

/* Open addressing, entries are node index + 1 (0 is empty). Nodes are inserted in order, and equal
 * names follow one probe sequence, so a lookup meets the lowest node first. */
/* Indexes the declared names (types, tags, values) of the nodes in `slots`, ast.decl_slots(a)
 * zeroed entries: emit.shared.declared_at then finds a name without scanning every node. */
pub void index_decls(KAst *a, size_t *slots, size_t n) {
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&a->nodes, k);
        if (!is_decl_node(d)) continue;
        keel_slice_char name = keel_buffer_KLexeme_ptr(&a->tokens, d->name_first)->token;
        size_t s = name_hash(name.ptr, name.len) & (n - 1);
        while (slots[s]) s = (s + 1) & (n - 1);
        slots[s] = k + 1;
    }
    a->decl_slots = slots;
    a->decl_slots_n = n;
}

/* The first declaration, in node order, named like `name`; NULL when there is none. */
pub const KAstNode *decl_named(const KAst *a, const char *name, size_t len) {
    size_t n = a->decl_slots_n;
    for (size_t s = name_hash(name, len) & (n - 1); a->decl_slots[s]; s = (s + 1) & (n - 1)) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&a->nodes, a->decl_slots[s] - 1);
        keel_slice_char t = keel_buffer_KLexeme_ptr(&a->tokens, d->name_first)->token;
        if (t.len == len && memcmp(t.ptr, name, len) == 0) return d;
    }
    return NULL;
}
