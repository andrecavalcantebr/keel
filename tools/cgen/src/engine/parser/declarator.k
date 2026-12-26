/*
   FILE: declarator.k
   DESC: Parser: C declarators
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module parser.declarator;
import_c "engine/parser/parser_types.h";
import_c "engine/names.h";
import lexer;
import token;
import names;
import parser.scan;


/* ---- scan ---- */

/* qual-c (keel-spec §2.2). All but `ref` are C words, so they are not
   idents for token_is_ident's purposes and need token_is_c_word_named. */
priv bool is_qual_c(KToken t) {
    return token.is_c_word_named(t, "const") ||
           token.is_c_word_named(t, "volatile") ||
           token.is_c_word_named(t, "restrict") ||
           token.is_c_word_named(t, "_Atomic") ||
           token.is_ident_named(t, "ref");
}

/* Skips a whole `suffix` body, from just after its opener through its
   matching `closer`, and returns the token after it — or the empty token
   if the source ended first. */
priv child KToken skip_suffix(parent KLexer *lx, const char *closer, TKPpKind *pp) {
    const char *const terminators[1] = { closer };
    size_t which;
    KToken inside = lexer.next(lx, pp);
    KToken end;
    parser.scan.opaque_until(lx, inside, terminators, 1, &which, &end, pp);
    if (end.len == 0) return end;
    return lexer.next(lx, pp);
}

/* One level of `declarator`. Only the outermost level (depth 0) fills the
   shape fields of `*out`: they describe the declarator the caller asked
   for, not the one nested inside its parentheses. `out->name`, in
   contrast, is written by whichever level reaches the IDENT — the
   innermost one, which is the declared name (keel-spec §2.2). */
priv bool level(KLexer *lx, KToken first, KDeclarator *out, int depth,
                 KToken *next_out, TKPpKind *pp) {
    /* A declarator nests only through '(' declarator ')', so this bound is
       reached only by pathological input; without it a long run of '('
       would recurse once per token. */
    if (depth > K_DECLARATOR_MAX_DEPTH) return false;

    KToken tok = first;
    int stars = 0;
    while (token.is_punct(tok, "*")) {
        stars++;
        tok = lexer.next(lx, pp);
        while (is_qual_c(tok)) tok = lexer.next(lx, pp);
    }
    if (depth == 0) out->pointer_depth = stars;

    /* direct-declarator ::= IDENT { suffix } | '(' declarator ')' { suffix }
       At the start of a direct-declarator a '(' can only open a nested
       declarator: a suffix's '(' is never first, it always follows one. */
    if (token.is_punct(tok, "(")) {
        if (depth == 0) out->parenthesized = true;
        KToken inner = lexer.next(lx, pp);
        KToken after;
        if (!level(lx, inner, out, depth + 1, &after, pp)) return false;
        if (!token.is_punct(after, ")")) return false;
        tok = lexer.next(lx, pp);
    } else if (token.is_ident(tok)) {
        out->name = tok;
        tok = lexer.next(lx, pp);
    } else {
        /* No IDENT: an abstract-declarator, or malformed. Either way this
           production does not apply, and nothing was named. */
        return false;
    }

    for (;;) {
        if (token.is_punct(tok, "[")) {
            if (depth == 0) out->has_array_suffix = true;
            tok = skip_suffix(lx, "]", pp);
        } else if (token.is_punct(tok, "(")) {
            if (depth == 0) out->has_function_suffix = true;
            tok = skip_suffix(lx, ")", pp);
        } else {
            break;
        }
        if (tok.len == 0) break;   /* end of source inside the suffix */
    }

    *next_out = tok;
    return true;
}

pub bool scan(KLexer *lx, KToken first, KDeclarator *out,
                        KToken *next_out, TKPpKind *next_pp_kind_out) {
    out->pointer_depth = 0;
    out->name = (keel_slice_char){ 0, NULL };
    out->parenthesized = false;
    out->has_array_suffix = false;
    out->has_function_suffix = false;
    return level(lx, first, out, 0, next_out, next_pp_kind_out);
}

/* Whether a `declarator` starting at `from` parses, names something, and
   stops on a token that can follow one in a declaration. */
/* `byref ;` after a typedef's single declarator (keel-spec §2.2): `t` is the
   token after the declarator, and `lx` stands right after it. */
priv bool byref_tail(const KLexer *lx, KToken t) {
    if (!token.spelled(t, "byref")) return false;
    KLexer peek = *lx;
    TKPpKind pp;
    return token.is_punct(lexer.next(&peek, &pp), ";");
}

priv bool parses_as_declarator(const KLexer *lx, KToken from) {
    keel_slice_char rest = {
        (size_t)((lx->source.ptr + lx->source.len) - from.ptr), from.ptr
    };
    KLexer scout;
    TKPpKind pp;
    lexer.init(&scout, rest, NULL);

    KDeclarator declarator;
    KToken next;
    if (!scan(&scout, lexer.next(&scout, &pp), &declarator, &next, &pp))
        return false;
    if (declarator.name.len == 0) return false;
    return token.is_punct(next, ";") || token.is_punct(next, ",") ||
           token.is_punct(next, "=") || token.is_punct(next, "{") ||
           byref_tail(&scout, next);
}

/* Where the `declarator` of a declaration begins — the one thing no
 * token marks. Every declaration of keel-spec §2.2 that has a declarator
 * (`decl-typedef`, `decl-function`, `decl-keel`) puts a specifier in
 * front of it, and the specifier's own end is what this finds. `first`
 * is the declaration's first token after any `pub`/`priv`/`inline`, and
 * `limit` bounds the search (NULL: to the end of the source); the search
 * also stops at the first top-level ';', ',' or '='.
 *
 * The rule is the grammar's: the specifier is maximal, so of two starts
 * that both parse as a declarator reaching a ';', ',', '=' or '{', the
 * declarator is the later one. That single rule separates the two shapes
 * a first '(' can have, which is what nothing simpler manages:
 *
 *   T foo(void);      `foo(void)` parses, `(void)` does not — foo wins,
 *                     and the '(' is foo's own parameter-group suffix
 *   T (*fp)(void);    `(*fp)(void)` parses and is later than `T` (which
 *                     also parses, reading the two groups as suffixes)
 *                     — fp wins, and the '(' opens a nested declarator
 *
 * One group is never a later start: the one after a nested declarator is its
 * parameters, even when they read as a name in parentheses
 *
 *   T (*fp)(i32);     `(i32)` parses, naming `i32` — fp wins
 *
 * Returns the empty token when nothing in range parses; the caller then
 * has a declaration this production does not describe. */
pub KToken find_start(const KLexer *lx, KToken first, const char *limit) {
    keel_slice_char rest = {
        (size_t)((lx->source.ptr + lx->source.len) - first.ptr), first.ptr
    };
    KLexer scout;
    TKPpKind pp;
    lexer.init(&scout, rest, NULL);

    KToken tok = lexer.next(&scout, &pp);
    KToken best = { 0, NULL };
    int depth = 0;
    bool pointer_group = false;   /* `best` opens a nested declarator, `(*fp)` */

    while (tok.len != 0 && (limit == NULL || tok.ptr < limit)) {
        if (depth == 0) {
            /* Nothing after these can still be the declarator: the ';'
               ends the declaration, the ',' hands the rest to the next
               declarator, and the '=' opens an initializer — whose own
               identifiers would otherwise look like later candidates
               (`int x = y;` must name x, not y). */
            if (token.is_punct(tok, ";") || token.is_punct(tok, ",") ||
                token.is_punct(tok, "=") || byref_tail(&scout, tok)) break;
            /* Latest wins: the specifier is maximal, so of two starts
               that both parse, the declarator is the later one. */
            bool group = token.is_punct(tok, "(");
            if (!(group && pointer_group) && parses_as_declarator(lx, tok)) {
                best = tok;
                KLexer peek = scout;
                pointer_group = group && token.is_punct(lexer.next(&peek, &pp), "*");
            }
        }
        if (token.is_punct(tok, "(") || token.is_punct(tok, "[") ||
            token.is_punct(tok, "{")) depth++;
        else if (token.is_punct(tok, ")") || token.is_punct(tok, "]") ||
                 token.is_punct(tok, "}")) depth--;
        tok = lexer.next(&scout, &pp);
    }
    return best;
}

/* ---- known_type ---- */

/* qual-arg (keel-spec §2.2). All three are C words. */
priv bool is_qual_arg(KToken t) {
    return token.is_c_word_named(t, "const") ||
           token.is_c_word_named(t, "volatile") ||
           token.is_c_word_named(t, "_Atomic");
}

priv bool scan_known_type(KLexer *lx, KToken first, const KSymbolTable *symtab,
                             KSpecifier *out, int depth, bool *too_deep,
                             KToken *next_out, TKPpKind *pp);

/* One `argument`:
     argument    ::= { qual-arg } ( known-type | tagged-type | base-type
                                  | 'void' ) { qual-arg }
     tagged-type ::= ( 'struct' | 'union' | 'enum' ) qualified-name
     base-type   ::= c-word { c-word }   (* 'char' | 'bool' | the words of one C arithmetic type *)
   An argument is several tokens far more often than one — `const char`,
   `struct Person`, and a whole nested `known-type` are all one argument.
   `*tok` is the argument's first token, already read, and is left on the
   token after the argument. The span returned runs from the first
   qualifier to the last, both sides included: keel-spec §2.2 accepts them
   "dos dois lados do tipo", and the canonical identity is a later
   contract's job, so what is recorded here is what was written.

   `depth` is the nesting depth of the *modifier that owns this argument*,
   not a fresh level by itself: scanning an argument costs nothing extra
   unless the argument is itself a nested modifier (keel-spec §4.4 regra
   16), in which case the recursive `scan_known_type` below is the one
   that charges the next level. `*too_deep`, when given, is set once if
   this call fails specifically because `depth` ran past
   K_SPEC_MAX_DEPTH — distinct from failing because the text simply isn't
   a known type. */
priv bool scan_argument(KLexer *lx, const KSymbolTable *symtab, int depth,
                           bool *too_deep,
                           KToken *tok, keel_slice_char *out, TKPpKind *pp) {
    if (depth > K_SPEC_MAX_DEPTH) { if (too_deep) *too_deep = true; return false; }
    if (tok->len == 0) return false;

    const char *from = tok->ptr;
    const char *to;

    while (is_qual_arg(*tok)) {
        *tok = lexer.next(lx, pp);
        if (tok->len == 0) return false;
    }

    if (token.is_c_word_named(*tok, "struct") ||
        token.is_c_word_named(*tok, "union") ||
        token.is_c_word_named(*tok, "enum")) {
        *tok = lexer.next(lx, pp);
        if (!token.is_ident(*tok)) return false;
        keel_slice_char name = parser.scan.qualified_name(lx, *tok, tok, pp);
        to = name.ptr + name.len;
    } else if (names.c_arith_word(*tok) || token.is_c_word_named(*tok, "char")) {
        /* base-type: the C words that make one type, `unsigned char`, `long long` (a run with no keel type,
           like `long`, is no argument) */
        KToken run[8];
        size_t n = 0;
        to = tok->ptr;
        while (n < 8 && (names.c_arith_word(*tok) || token.is_c_word_named(*tok, "char"))) {
            run[n++] = *tok;
            to = tok->ptr + tok->len;
            *tok = lexer.next(lx, pp);
        }
        if (!names.c_words_primitive(run, n)) return false;
    } else if (token.is_c_word_named(*tok, "bool") ||
               token.is_c_word_named(*tok, "void")) {
        to = tok->ptr + tok->len;
        *tok = lexer.next(lx, pp);
    } else if (token.is_ident(*tok)) {
        KLexer look=*lx; KToken after; TKPpKind look_pp;
        keel_slice_char qualified=parser.scan.qualified_name(&look,*tok,&after,&look_pp);
        const KSymbol *sym = names.resolve(symtab, qualified);
        const char *primitive=names.primitive(qualified);
        if (!sym && primitive) { *lx=look; *tok=after; *pp=look_pp;
            to=qualified.ptr+qualified.len; goto trailing; }
        if (sym == NULL) return false;   /* not a keel argument */
        if (sym->kind == K_SYM_MODIFIER) {
            KSpecifier inner;
            if (!scan_known_type(lx, *tok, symtab, &inner, depth + 1, too_deep, tok, pp))
                return false;
            if (inner.kind != K_SPEC_MODIFIER) return false;
            to = inner.text.ptr + inner.text.len;
        } else if (sym->kind == K_SYM_TYPE || sym->kind == K_SYM_TAGS) {
            keel_slice_char name = parser.scan.qualified_name(lx, *tok, tok, pp);
            to = name.ptr + name.len;
        } else {
            return false;
        }
    } else {
        return false;
    }

trailing:
    while (is_qual_arg(*tok)) {
        to = tok->ptr + tok->len;
        *tok = lexer.next(lx, pp);
    }

    *out = (keel_slice_char){ (size_t)(to - from), (char *)from };
    return true;
}

priv bool scan_known_type(KLexer *lx, KToken first, const KSymbolTable *symtab,
                             KSpecifier *out, int depth, bool *too_deep,
                             KToken *next_out, TKPpKind *pp) {
    if (depth > K_SPEC_MAX_DEPTH) { if (too_deep) *too_deep = true; return false; }

    out->kind = K_SPEC_NONE;
    out->arg_count = 0;
    out->dim_count = 0;
    out->text = (keel_slice_char){ 0, NULL };

    KLexer look=*lx; KToken after; TKPpKind look_pp;
    keel_slice_char qualified=parser.scan.qualified_name(&look,first,&after,&look_pp);
    const KSymbol *sym = names.resolve(symtab, qualified);
    if (sym == NULL) return true;   /* nothing consumed; *next_out untouched */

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

    /* modifier ::= qualified-name [ '(' dim-value { ',' dim-value } ')' ]
       dim-value ::= NUM | qualified-name */
    if (token.is_punct(tok, "(")) {
        for (;;) {
            tok = lexer.next(lx, pp);
            if (tok.len == 0) return false;
            if (out->dim_count >= K_SPEC_MAX_DIMS) return false;
            if (token.is_number(tok)) {
                out->dims[out->dim_count++] = tok;
                tok = lexer.next(lx, pp);
            } else if (token.is_ident(tok)) {
                out->dims[out->dim_count++] =
                    parser.scan.qualified_name(lx, tok, &tok, pp);
            } else {
                return false;
            }
            if (token.is_punct(tok, ",")) continue;
            if (token.is_punct(tok, ")")) break;
            return false;
        }
        to = tok.ptr + tok.len;             /* through the ')' */
        tok = lexer.next(lx, pp);
    }

    /* known-type ::= modifier argument { argument } — the count is the
       declaring module's arity, from the symbol table, not a free
       repetition (keel-spec §2.2: "o número de argumentos de um
       modificador é determinado pelo módulo declarado"). */
    for (int i = 0; i < sym->arity - sym->dim_arity; i++) {
        if (out->arg_count >= K_SPEC_MAX_ARGS) return false;
        keel_slice_char arg;
        /* `depth`, not `depth + 1`: an argument is the same nesting level
           as the modifier that takes it, and only a nested modifier found
           inside it (above, where scan_argument re-enters scan_known_type)
           charges a level. Charging here too counted every level twice,
           capping real usable nesting at K_SPEC_MAX_DEPTH/2. */
        if (!scan_argument(lx, symtab, depth, too_deep, &tok, &arg, pp)) return false;
        out->args[out->arg_count++] = arg;
        to = arg.ptr + arg.len;
    }

    out->text = (keel_slice_char){ (size_t)(to - first.ptr), first.ptr };
    *next_out = tok;
    return true;
}

pub bool known_type(KLexer *lx, KToken first, const KSymbolTable *symtab,
                        KSpecifier *out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    return scan_known_type(lx, first, symtab, out, 0, NULL, next_out, next_pp_kind_out);
}

/* Same as parser.declarator.known_type, but on a failure caused specifically by
 * nesting past K_SPEC_MAX_DEPTH, sets `*too_deep` to true (it is never
 * set to false: initialize it before the call). Callers that must tell
 * "too deep" apart from "not a known type at all" — to emit
 * `instance-depth` (keel-spec §4.4 regra 16, §4.14) instead of silently
 * treating the text as not an instance — use this instead. */
pub bool known_type_checked(KLexer *lx, KToken first, const KSymbolTable *symtab,
                                KSpecifier *out, bool *too_deep,
                                KToken *next_out, TKPpKind *next_pp_kind_out) {
    return scan_known_type(lx, first, symtab, out, 0, too_deep, next_out, next_pp_kind_out);
}

/* One `argument` of keel-spec §2.2, on its own — the same production
 * parser.declarator.known_type reads after a modifier, exported because
 * `decl-array` needs exactly one of them after the `array` marker:
 *   decl-array ::= { spec-c } 'array' argument decl-array-1 { ',' ... } ';'
 * `first` is the argument's first token, already read. `*out` is the
 * argument exactly as written, leading and trailing `qual-arg`
 * included. Returns false when what follows is not an argument. */
pub bool argument(KLexer *lx, KToken first, const KSymbolTable *symtab,
                      keel_slice_char *out, KToken *next_out,
                      TKPpKind *next_pp_kind_out) {
    KToken tok = first;
    if (!scan_argument(lx, symtab, 0, NULL, &tok, out, next_pp_kind_out)) return false;
    *next_out = tok;
    return true;
}
