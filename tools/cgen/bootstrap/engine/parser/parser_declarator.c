/* parser/parser_declarator.c — generated from parser/declarator.k by cgen, C11 profile. */
#include "parser/parser_declarator.h"
#include "lexer.h"
#include "names.h"
#include "parser/parser_scan.h"
#include "token.h"
#line 1 "parser/declarator.k"




















static bool parser_declarator_is_qual_c(KToken t) {
    return token_is_c_word_named(t, "const") ||
           token_is_c_word_named(t, "volatile") ||
           token_is_c_word_named(t, "restrict") ||
           token_is_c_word_named(t, "_Atomic") ||
           token_is_ident_named(t, "ref");
}




static KToken parser_declarator_skip_suffix(KLexer *lx, const char *closer, TKPpKind *pp) {
    const char *const terminators[1] = { closer };
    size_t which;
    KToken inside = lexer_next(lx, pp);
    KToken end;
    parser_scan_opaque_until(lx, inside, terminators, 1, &which, &end, pp);
    if (end.len == 0) return end;
    return lexer_next(lx, pp);
}






static bool parser_declarator_level(KLexer *lx, KToken first, KDeclarator *out, int depth,
                 KToken *next_out, TKPpKind *pp) {



    if (depth > K_DECLARATOR_MAX_DEPTH) return false;

    KToken tok = first;
    int stars = 0;
    while (token_is_punct(tok, "*")) {
        stars++;
        tok = lexer_next(lx, pp);
        while (parser_declarator_is_qual_c(tok)) tok = lexer_next(lx, pp);
    }
    if (depth == 0) out->pointer_depth = stars;




    if (token_is_punct(tok, "(")) {
        if (depth == 0) out->parenthesized = true;
        KToken inner = lexer_next(lx, pp);
        KToken after;
        if (!parser_declarator_level(lx, inner, out, depth + 1, &after, pp)) return false;
        if (!token_is_punct(after, ")")) return false;
        tok = lexer_next(lx, pp);
    } else if (token_is_ident(tok)) {
        out->name = tok;
        tok = lexer_next(lx, pp);
    } else {


        return false;
    }

    for (;;) {
        if (token_is_punct(tok, "[")) {
            if (depth == 0) out->has_array_suffix = true;
            tok = parser_declarator_skip_suffix(lx, "]", pp);
        } else if (token_is_punct(tok, "(")) {
            if (depth == 0) out->has_function_suffix = true;
            tok = parser_declarator_skip_suffix(lx, ")", pp);
        } else {
            break;
        }
        if (tok.len == 0) break;
    }

    *next_out = tok;
    return true;
}

bool parser_declarator_scan(KLexer *lx, KToken first, KDeclarator *out,
                        KToken *next_out, TKPpKind *next_pp_kind_out) {
    out->pointer_depth = 0;
    out->name = (keel_slice_char){ 0, NULL };
    out->parenthesized = false;
    out->has_array_suffix = false;
    out->has_function_suffix = false;
    return parser_declarator_level(lx, first, out, 0, next_out, next_pp_kind_out);
}





static bool parser_declarator_byref_tail(const KLexer *lx, KToken t) {
    if (!token_spelled(t, "byref")) return false;
    KLexer peek = *lx;
    TKPpKind pp;
    return token_is_punct(lexer_next(&peek, &pp), ";");
}

static bool parser_declarator_parses_as_declarator(const KLexer *lx, KToken from) {
    keel_slice_char rest = {
        (size_t)((lx->source.ptr + lx->source.len) - from.ptr), from.ptr
    };
    KLexer scout;
    TKPpKind pp;
    lexer_init(&scout, rest, NULL);

    KDeclarator declarator;
    KToken next;
    if (!parser_declarator_scan(&scout, lexer_next(&scout, &pp), &declarator, &next, &pp))
        return false;
    if (declarator.name.len == 0) return false;
    return token_is_punct(next, ";") || token_is_punct(next, ",") ||
           token_is_punct(next, "=") || token_is_punct(next, "{") ||
           parser_declarator_byref_tail(&scout, next);
}



























KToken parser_declarator_find_start(const KLexer *lx, KToken first, const char *limit) {
    keel_slice_char rest = {
        (size_t)((lx->source.ptr + lx->source.len) - first.ptr), first.ptr
    };
    KLexer scout;
    TKPpKind pp;
    lexer_init(&scout, rest, NULL);

    KToken tok = lexer_next(&scout, &pp);
    KToken best = { 0, NULL };
    int depth = 0;
    bool pointer_group = false;

    while (tok.len != 0 && (limit == NULL || tok.ptr < limit)) {
        if (depth == 0) {





            if (token_is_punct(tok, ";") || token_is_punct(tok, ",") ||
                token_is_punct(tok, "=") || parser_declarator_byref_tail(&scout, tok)) break;


            bool group = token_is_punct(tok, "(");
            if (!(group && pointer_group) && parser_declarator_parses_as_declarator(lx, tok)) {
                best = tok;
                KLexer peek = scout;
                pointer_group = group && token_is_punct(lexer_next(&peek, &pp), "*");
            }
        }
        if (token_is_punct(tok, "(") || token_is_punct(tok, "[") ||
            token_is_punct(tok, "{")) depth++;
        else if (token_is_punct(tok, ")") || token_is_punct(tok, "]") ||
                 token_is_punct(tok, "}")) depth--;
        tok = lexer_next(&scout, &pp);
    }
    return best;
}




static bool parser_declarator_is_qual_arg(KToken t) {
    return token_is_c_word_named(t, "const") ||
           token_is_c_word_named(t, "volatile") ||
           token_is_c_word_named(t, "_Atomic");
}

static bool parser_declarator_scan_known_type(KLexer *lx, KToken first, const KSymbolTable *symtab,
                             KSpecifier *out, int depth, bool *too_deep,
                             KToken *next_out, TKPpKind *pp);






















static bool parser_declarator_scan_argument(KLexer *lx, const KSymbolTable *symtab, int depth,
                           bool *too_deep,
                           KToken *tok, keel_slice_char *out, TKPpKind *pp) {
    if (depth > K_SPEC_MAX_DEPTH) { if (too_deep) *too_deep = true; return false; }
    if (tok->len == 0) return false;

    const char *from = tok->ptr;
    const char *to;

    while (parser_declarator_is_qual_arg(*tok)) {
        *tok = lexer_next(lx, pp);
        if (tok->len == 0) return false;
    }

    if (token_is_c_word_named(*tok, "struct") ||
        token_is_c_word_named(*tok, "union") ||
        token_is_c_word_named(*tok, "enum")) {
        *tok = lexer_next(lx, pp);
        if (!token_is_ident(*tok)) return false;
        keel_slice_char name = parser_scan_qualified_name(lx, *tok, tok, pp);
        to = name.ptr + name.len;
    } else if (names_c_arith_word(*tok) || token_is_c_word_named(*tok, "char")) {


        KToken run[8];
        size_t n = 0;
        to = tok->ptr;
        while (n < 8 && (names_c_arith_word(*tok) || token_is_c_word_named(*tok, "char"))) {
            run[n++] = *tok;
            to = tok->ptr + tok->len;
            *tok = lexer_next(lx, pp);
        }
        if (!names_c_words_primitive(run, n)) return false;
    } else if (token_is_c_word_named(*tok, "bool") ||
               token_is_c_word_named(*tok, "void")) {
        to = tok->ptr + tok->len;
        *tok = lexer_next(lx, pp);
    } else if (token_is_ident(*tok)) {
        KLexer look=*lx; KToken after; TKPpKind look_pp;
        keel_slice_char qualified=parser_scan_qualified_name(&look,*tok,&after,&look_pp);
        const KSymbol *sym = names_resolve(symtab, qualified);
        const char *primitive=names_primitive(qualified);
        if (!sym && primitive) { *lx=look; *tok=after; *pp=look_pp;
            to=qualified.ptr+qualified.len; goto trailing; }
        if (sym == NULL) return false;
        if (sym->kind == K_SYM_MODIFIER) {
            KSpecifier inner;
            if (!parser_declarator_scan_known_type(lx, *tok, symtab, &inner, depth + 1, too_deep, tok, pp))
                return false;
            if (inner.kind != K_SPEC_MODIFIER) return false;
            to = inner.text.ptr + inner.text.len;
        } else if (sym->kind == K_SYM_TYPE || sym->kind == K_SYM_TAGS) {
            keel_slice_char name = parser_scan_qualified_name(lx, *tok, tok, pp);
            to = name.ptr + name.len;
        } else {
            return false;
        }
    } else {
        return false;
    }

trailing:
    while (parser_declarator_is_qual_arg(*tok)) {
        to = tok->ptr + tok->len;
        *tok = lexer_next(lx, pp);
    }

    *out = (keel_slice_char){ (size_t)(to - from), (char *)from };
    return true;
}

static bool parser_declarator_scan_known_type(KLexer *lx, KToken first, const KSymbolTable *symtab,
                             KSpecifier *out, int depth, bool *too_deep,
                             KToken *next_out, TKPpKind *pp) {
    if (depth > K_SPEC_MAX_DEPTH) { if (too_deep) *too_deep = true; return false; }

    out->kind = K_SPEC_NONE;
    out->arg_count = 0;
    out->dim_count = 0;
    out->text = (keel_slice_char){ 0, NULL };

    KLexer look=*lx; KToken after; TKPpKind look_pp;
    keel_slice_char qualified=parser_scan_qualified_name(&look,first,&after,&look_pp);
    const KSymbol *sym = names_resolve(symtab, qualified);
    if (sym == NULL) return true;

    if (sym->kind == K_SYM_TYPE || sym->kind == K_SYM_TAGS) {
        out->kind = K_SPEC_NAMED_TYPE;
        out->type_name = qualified;
        out->text = qualified;
        *lx=look; *next_out=after; *pp=look_pp;
        return true;
    }
    if (sym->kind != K_SYM_MODIFIER) return true;

    out->kind = K_SPEC_MODIFIER;
    out->modifier_name = qualified;
    const char *to = qualified.ptr + qualified.len;
    *lx=look; *pp=look_pp;
    KToken tok = after;



    if (token_is_punct(tok, "(")) {
        for (;;) {
            tok = lexer_next(lx, pp);
            if (tok.len == 0) return false;
            if (out->dim_count >= K_SPEC_MAX_DIMS) return false;
            if (token_is_number(tok)) {
                out->dims[out->dim_count++] = tok;
                tok = lexer_next(lx, pp);
            } else if (token_is_ident(tok)) {
                out->dims[out->dim_count++] =
                    parser_scan_qualified_name(lx, tok, &tok, pp);
            } else {
                return false;
            }
            if (token_is_punct(tok, ",")) continue;
            if (token_is_punct(tok, ")")) break;
            return false;
        }
        to = tok.ptr + tok.len;
        tok = lexer_next(lx, pp);
    }





    for (int i = 0; i < sym->arity - sym->dim_arity; i++) {
        if (out->arg_count >= K_SPEC_MAX_ARGS) return false;
        keel_slice_char arg;





        if (!parser_declarator_scan_argument(lx, symtab, depth, too_deep, &tok, &arg, pp)) return false;
        out->args[out->arg_count++] = arg;
        to = arg.ptr + arg.len;
    }

    out->text = (keel_slice_char){ (size_t)(to - first.ptr), first.ptr };
    *next_out = tok;
    return true;
}

bool parser_declarator_known_type(KLexer *lx, KToken first, const KSymbolTable *symtab,
                        KSpecifier *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    return parser_declarator_scan_known_type(lx, first, symtab, out, 0, NULL, next_out, next_pp_kind_out);
}







bool parser_declarator_known_type_checked(KLexer *lx, KToken first, const KSymbolTable *symtab,
                                KSpecifier *out, bool *too_deep,
                                KToken *next_out, TKPpKind *next_pp_kind_out) {
    return parser_declarator_scan_known_type(lx, first, symtab, out, 0, too_deep, next_out, next_pp_kind_out);
}








bool parser_declarator_argument(KLexer *lx, KToken first, const KSymbolTable *symtab,
                      keel_slice_char *out, KToken *next_out,
                      TKPpKind *next_pp_kind_out) {
    KToken tok = first;
    if (!parser_declarator_scan_argument(lx, symtab, 0, NULL, &tok, out, next_pp_kind_out)) return false;
    *next_out = tok;
    return true;
}
