/*
   FILE: parser_types.h
   DESC: The parser's first recognizers, built directly on top of
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/parser/parser.h — the parser's first recognizers, built directly on top of
 * the lexer (parser-design §3.2, etapa 1: header). No KParserCtx yet — this
 * header grows one production at a time, the same way lexer.h grew through
 * M1's recognizers. */
#ifndef CGEN_ENGINE_PARSER_TYPES_H
#define CGEN_ENGINE_PARSER_TYPES_H

#include "engine/lexer/lexer.h"
#include "engine/symtab.h"

/* decl-module (keel-spec §2.2):
 *   'module' module-name [dim-binder] [tags-binder] [type-binder] ';'
 * The 'module' token is already consumed by the caller. The three binders
 * are each optional and, when present, appear in this exact order.
 * Consumes through the terminating ';' and hands back the token after it,
 * same lookahead convention as parser_scan_qualified_name. */
typedef struct {
    keel_slice_char module_name;
    KToken dims[8];  size_t dim_count;
    KToken tags[8];  size_t tag_count;
    KToken types[8]; size_t type_count;
} KModuleHeader;

/* import (keel-spec §2.2): 'import' module-name ['as' IDENT] ['types'] ';'
 * The 'import' token is already consumed by the caller. `as` and `types` are
 * each optional and, when present, appear in this order. `alias.len == 0`
 * means no `as` clause was written. Consumes through ';' and hands back the
 * token after it. */
typedef struct {
    keel_slice_char module_name;
    keel_slice_char alias;
    bool has_types;
    bool swapped;               /* `types as A`: read, so import-clause-order can name it */
} KImportDecl;

/* import_c (keel-spec §2.2): 'import_c' (system-header | STRING) ';'
 * The 'import_c' token is already consumed by the caller. `header` is the
 * raw text of whichever form was written, delimiters included:
 * `<stdio.h>` or `"foo.h"`. Consumes through ';' and hands back the token
 * after it. */
typedef struct { keel_slice_char header; } KImportCDecl;

/* extern-c (keel-spec §2.2): [ 'pub' | 'priv' ] 'extern_c' [ '[' 'type_h' ']' ] '{' <opaque> '}'
 * The 'extern_c' token, and any 'pub'/'priv' before it, are already consumed
 * by the caller, same convention as the declarations above; this function
 * does not read either. `body` is exactly what `parser_scan_braced_opaque` returns. Consumes
 * through the closing '}' and hands back the token after it. */
typedef struct {
    bool has_type_h;
    keel_slice_char body;
} KExternCDecl;

/* decl-modifier (keel-spec §2.2): 'modifier' IDENT ['byref'] '{' <opaque> '}'
 * — the first recognizer of etapa 2 ("coleta", parser-design §3.2): it
 * registers a symbol, not just recognizes syntax. The 'modifier' token
 * (and any 'pub'/'priv' before it) is already consumed by the caller, same
 * convention as the declarations above. `module_arity` is the sum of the declaring module's own
 * dim/tags/type binder counts (`KModuleHeader.dim_count + tag_count +
 * type_count` from parser_header_module_decl) — every modifier of a module
 * shares that one arity (keel-spec §4.3: "a assinatura do módulo fixa a
 * quantidade... de todos os seus modificadores"), so this function does
 * not need to look inside the modifier's own body to know it.
 *
 * Registers `out->name` into `symtab` as K_SYM_MODIFIER with that arity,
 * and returns what k_symtab_insert returns (false only if the table is
 * full — this function still finishes scanning the declaration either
 * way, so the caller's next_out stays correct even on that failure).
 * `out->body` is exactly what parser_scan_braced_opaque returns for the
 * modifier's body — kept for a later pass, not interpreted here. Consumes
 * through the closing '}' and hands back the token after it. */
typedef struct {
    keel_slice_char name;
    bool byref;
    keel_slice_char body;
} KModifierDecl;

/* decl-tags (keel-spec §2.2), the whole production:
 *   decl-tags ::= 'tags' IDENT tags-list ';'
 *   tags-list ::= '[' tag-item { ',' tag-item } ']'
 *   tag-item  ::= IDENT [ '=' tag-value ]
 *   tag-value ::= [ '-' ] ( NUM | qualified-name )
 * `tags_kw` is the already-consumed 'tags' token (any 'pub'/'priv'
 * before it too — same convention as every `..._kw` above).
 *
 * `values[k]` is `items[k]`'s value exactly as written, sign included,
 * and is empty when the item has none. The spec (§4.9) forbids a set
 * that mixes the two, so `has_values && !all_values` is exactly the
 * `partial-tag-values` condition — recorded here, diagnosed by a later
 * pass. Values are kept unnormalized, as spec §4.9 requires ("valores
 * escritos são conservados sem normalização").
 *
 * Registers `out->name` into `symtab` as K_SYM_TAGS with arity 0
 * (unused for this kind) and returns what k_symtab_insert returns; the
 * tag constants themselves are not registered yet. Returns false,
 * without touching `*next_out`, on anything that does not fit the
 * production, or on more than K_TAGS_MAX_ITEMS items. Consumes through
 * the closing ';' and hands back the token after it. */
#define K_TAGS_MAX_ITEMS 128
#define K_TAGS_MAX_ITEMS_TEXT "128"   /* the same number, for the diagnostic */

typedef struct {
    keel_slice_char name;
    KToken items[K_TAGS_MAX_ITEMS];
    keel_slice_char values[K_TAGS_MAX_ITEMS];  /* empty when not written */
    size_t item_count;
    bool has_values;   /* at least one item wrote '=' */
    bool all_values;   /* every item did */
    bool over_limit;   /* the scan failed only because of K_TAGS_MAX_ITEMS */
} KTagsDecl;

/* decl-extent (keel-spec §2.2, §4.11):
 *   decl-extent ::= 'extent' 'struct' IDENT extent-dim { extent-dim }
 *                   '{' { extent-field } '}' ';'
 *   extent-dim  ::= '[' IDENT ',' ( qualified-name | NUM ) ']'
 * `extent_kw` is the already-consumed 'extent' token (any 'pub'/'priv'
 * before it too — same convention as every `..._kw` in this file).
 *
 * Only the declaration's own shape: the body is kept opaque, exactly as
 * parser_scan_braced_opaque returns it, and `extent-field`/`extent-column`
 * are a later etapa (parser-design §3.2, 4h). Registers `out->name`
 * into `symtab` as K_SYM_TYPE with arity 0 and returns what
 * k_symtab_insert returns.
 *
 * Returns false, without touching `*next_out`, on anything that does
 * not fit the production — no 'struct' after 'extent', no dimension at
 * all (the production requires at least one), more than
 * K_EXTENT_MAX_DIMS of them, or no ';' after the body.
 *
 * Consumes through the ';' and hands back the token after it. */
#define K_EXTENT_MAX_DIMS 4
#define K_EXTENT_MAX_DIMS_TEXT "4"   /* the same number, for the diagnostic */

typedef struct {
    keel_slice_char name;                         /* the IDENT after 'struct' */
    KToken dim_names[K_EXTENT_MAX_DIMS];          /* each dimension's binder */
    keel_slice_char dim_caps[K_EXTENT_MAX_DIMS];  /* its capacity, as written */
    size_t dim_count;
    keel_slice_char body;                         /* between '{' and '}' */
    bool over_limit;                              /* the scan failed only because of K_EXTENT_MAX_DIMS */
} KExtentDecl;

/* decl-struct (keel-spec §2.2, declaradores desde 2026-09-27), with its
 * fields left opaque for now (a later task interprets keel fields inside
 * — spec §4.2: "struct-spec registra os campos keel... os demais campos
 * são opacos"):
 *   decl-struct ::= struct-spec [ declarator { ',' declarator } ] ';'
 *   struct-spec ::= ( 'struct' | 'union' ) [ IDENT ] '{' { field } '}'
 * `struct_or_union_kw` is the already-consumed 'struct'/'union' token
 * (any 'pub'/'priv' before it too). `is_union` comes from that token's
 * own spelling.
 *
 * `out->tag_name.len == 0` when the aggregate is anonymous — only a tag
 * name is registered (as K_SYM_TYPE), and its absence is not a failure.
 *
 * The declarators, when written, declare **objects** of that type, one
 * each, and are registered as K_SYM_VARIABLE:
 * `struct Foo { i32 x; } a, *b;` registers the type `Foo` and the two
 * objects `a` and `b`. Until 2026-09-27 the production had no
 * declarators at all, and this function silently swallowed them — it
 * read one token past the '}' assuming it was the ';'.
 *
 * Consumes through the ';' and hands back the token after it. Returns
 * false on a missing '{' or ';', on more than K_STRUCT_MAX_NAMES
 * declarators, or on a declarator that does not parse. */
#define K_STRUCT_MAX_NAMES 8

typedef struct {
    keel_slice_char tag_name;
    bool is_union;
    keel_slice_char body;
    keel_slice_char names[K_STRUCT_MAX_NAMES];   /* declared objects */
    int pointer_depth[K_STRUCT_MAX_NAMES];
    size_t name_count;
} KStructDecl;

/* specifier (keel-spec §2.2), the whole of it:
 *   specifier   ::= known-type | tagged-type
 *   known-type  ::= modifier argument { argument } | named-type
 *   named-type  ::= qualified-name
 *   modifier    ::= qualified-name [ '(' dim-value { ',' dim-value } ')' ]
 *   dim-value   ::= NUM | qualified-name
 *   argument    ::= { qual-arg } ( known-type | tagged-type | base-type
 *                                | 'void' ) { qual-arg }
 *   tagged-type ::= ( 'struct' | 'union' | 'enum' ) qualified-name
 *   base-type   ::= 'char' | 'bool'
 *   qual-arg    ::= 'const' | 'volatile' | '_Atomic'
 * `first` is already read (an IDENT); nothing beyond it is read unless a
 * specifier is recognized.
 *
 * **An argument is a span, not a token.** `slice const char` has one
 * argument, `const char`, and `buffer slice i32` has one argument that
 * is itself a whole known-type. Reading one token per argument — what
 * this function did until 2026-09-27 — took `const` for the argument of
 * `slice const char` and left `*next_out` on `char`, reported as a
 * success. Each `args[k]` is now the argument exactly as written,
 * leading and trailing `qual-arg` included (keel-spec §2.2 accepts them
 * "dos dois lados do tipo"; canonical identity is the type contract's
 * job, not this function's). `text` is the whole specifier the same way.
 *
 * `k_symtab_lookup(symtab, first)` decides which outcome applies:
 *
 *  - Not found, or found as a kind that is neither type nor modifier:
 *    `out->kind = K_SPEC_NONE`, nothing consumed beyond `first`, and
 *    `*next_out` is left untouched — the caller treats `first` as the
 *    start of opaque C, exactly where the lexer already is.
 *  - `K_SYM_TYPE` or `K_SYM_TAGS`: `K_SPEC_NAMED_TYPE`, `type_name`
 *    is `first`, one more token read into `*next_out`.
 *  - `K_SYM_MODIFIER`: `K_SPEC_MODIFIER`. Reads the optional
 *    parenthesized `dim-value` list into `dims[0..dim_count)`, then
 *    exactly `sym->arity` arguments — the count comes from the declaring
 *    module, not from free repetition — then leaves `*next_out` on the
 *    declarator's own first token.
 *
 * Returns false, with `*next_out` unspecified, on an argument that fits
 * none of the alternatives (including an identifier that is in no symbol
 * table — keel-spec §2.2: `named-type` "só casa um nome registrado como
 * tipo"), on more than K_SPEC_MAX_ARGS arguments or K_SPEC_MAX_DIMS
 * dimensions, or on nesting past K_SPEC_MAX_DEPTH. */
#define K_SPEC_MAX_ARGS 4
#define K_SPEC_MAX_DIMS 4
#define K_SPEC_MAX_DEPTH 8

typedef enum { K_SPEC_NONE, K_SPEC_MODIFIER, K_SPEC_NAMED_TYPE } KSpecifierKind;

typedef struct {
    KSpecifierKind kind;
    keel_slice_char modifier_name;   /* meaningful when kind == K_SPEC_MODIFIER */
    keel_slice_char dims[K_SPEC_MAX_DIMS];
    size_t dim_count;
    keel_slice_char args[K_SPEC_MAX_ARGS];   /* each one as written */
    size_t arg_count;
    keel_slice_char type_name;       /* meaningful when kind == K_SPEC_NAMED_TYPE */
    keel_slice_char text;            /* the whole specifier, as written */
} KSpecifier;

/* The whole of keel-spec §2.2's `declarator`, suffixes and nesting
 * included:
 *   declarator        ::= { '*' { qual-c } } direct-declarator
 *   direct-declarator ::= IDENT { suffix } | '(' declarator ')' { suffix }
 *   suffix            ::= '[' [ <opaque> ] ']' | '(' [ <opaque> ] ')'
 *   qual-c            ::= 'const' | 'volatile' | 'restrict' | '_Atomic' | 'ref'
 * `first` is already read: the leading '*', the '(' or the IDENT itself.
 *
 * `out->name` is the IDENT of the *innermost* direct-declarator — the
 * declared name, which is why `typedef int (*fp)(void);` names `fp` and
 * `typedef int Vec[TAM];` names `Vec`. Reading the last IDENT before the
 * ';' instead gets `void` and `TAM`; the grammar never meant that.
 *
 * The other fields describe the outermost level only, so a caller can
 * tell the shapes apart without re-reading tokens: `f(void)` has
 * has_function_suffix and not parenthesized (a function), while
 * `(*fp)(void)` has both (a pointer to function).
 *
 * Returns false, having consumed an unspecified number of tokens, when
 * there is no IDENT to find — an abstract-declarator (keel-spec §2.2, in
 * `param`) or malformed input — and likewise when the nesting exceeds
 * K_DECLARATOR_MAX_DEPTH. `out->name.len` is 0 in that case.
 *
 * Consumes one token past the declarator and hands it back via
 * next_out/next_pp_kind_out, same convention as every recognizer in this
 * file. That token is the ',' or ';' of the enclosing declaration, or the
 * ')' closing an enclosing declarator. If the source ends inside a
 * suffix, it is the empty token. */
#define K_DECLARATOR_MAX_DEPTH 16

typedef struct {
    int pointer_depth;           /* leading '*' of the outermost level */
    keel_slice_char name;        /* the innermost direct-declarator's IDENT */
    bool parenthesized;          /* the direct-declarator is '(' declarator ')' */
    bool has_array_suffix;       /* some outermost suffix is '[' ... ']' */
    bool has_function_suffix;    /* some outermost suffix is '(' ... ')' */
} KDeclarator;

/* decl-typedef (keel-spec §2.2, comma-separated list since 2026-09-27):
 *   'typedef' ( specifier | struct-spec | <opaque-no-parens> )
 *   declarator { ',' declarator } ';'
 * `typedef_kw` is the already-consumed 'typedef' token. The specifier is
 * shared by every declarator and is not analysed here — only walked
 * past; each declarator's own name is what this production registers, as
 * K_SYM_TYPE with arity 0. So `typedef int a[4], *b;` registers both `a`
 * and `b`.
 *
 * Returns false, having consumed an unspecified number of tokens, when
 * the declaration does not fit the production: no name to be found, more
 * than K_TYPEDEF_MAX_NAMES of them, a full symtab, or anything but ','
 * or ';' after a declarator. The caller then treats the declaration as
 * `<opaque>`, which is what `top-decl` already allows for everything it
 * does not recognize.
 *
 * Consumes through the ';' and hands back the token after it, same
 * convention as every recognizer in this file. */
#define K_TYPEDEF_MAX_NAMES 8

typedef struct {
    keel_slice_char names[K_TYPEDEF_MAX_NAMES];
    size_t name_count;
} KTypedefDecl;

/* A first decl-keel (keel-spec §2.2):
 *   specifier init-decl { ',' init-decl } ';'
 *   init-decl ::= declarator [ '=' <opaque> ]
 * — the common case: no `spec-c` prefix (`inline`/`static`/...), no
 * `array`/`constexpr` alternative forms, no `else`-tail — all later
 * tasks. `first` is already read (the specifier's own first token).
 *
 * Calls `parser_declarator_known_type` first: if it comes back `K_SPEC_NONE`, this
 * function is not applicable either — return `false` immediately,
 * without reading anything beyond `first` and without touching
 * `*next_out`, exactly like `parser_declarator_known_type` itself does in that case.
 * Otherwise, for each `init-decl` (there is always at least one):
 * `parser_declarator_scan` gets the name — the whole production, not just
 * its head: `arena a[4];` ends its declarator at the ']', and reading
 * only `{ '*' } IDENT` used to leave `*next_out` on the '4' inside the
 * brackets while still returning true. Register the name into `symtab` as
 * `K_SYM_VARIABLE` (arity 0); if an `'='` follows, skip the initializer
 * with `parser_scan_opaque_until(lexer, ..., (const char *[]){ ",", ";" }, 2,
 * ...)`; a `','` means another `init-decl` follows, a `';'` ends the
 * declaration. Consumes through that `';'` and hands back the token
 * after it. Returns `false`, without registering anything further, if
 * there are more than 8 comma-separated names — never happens in
 * well-formed keel source seen so far, but must not write out of
 * bounds. */
typedef struct { keel_slice_char name; } KKeelDeclName;

typedef struct {
    KSpecifier spec;
    KKeelDeclName names[8];
    size_t name_count;
} KKeelDecl;

/* decl-array (keel-spec §2.2, §4.2):
 *   decl-array   ::= { spec-c } 'array' argument decl-array-1
 *                    { ',' decl-array-1 } ';'
 *   decl-array-1 ::= { '*' } IDENT dimensions [ '=' <opaque> ]
 *   dimensions   ::= '[' [ <opaque> { ',' <opaque> } ] ']'
 *                  | '[' [ <opaque> ] ']' { '[' <opaque> ']' }
 * `array_kw` is the already-consumed 'array' token; any `spec-c` before
 * it (`static`, `alignas(64)`, ...) was consumed by the caller too.
 *
 * `element` is the one `argument` after the marker, as written.
 * `dims[k]` is that name's whole dimension part exactly as written,
 * brackets included — `[2,3,4]` and `[2][3]` come back as those seven
 * and six bytes. Both spellings are the same rank; keeping the text is
 * what lets a later pass tell them apart without re-reading tokens.
 *
 * Each name is registered as K_SYM_VARIABLE with arity 0. Returns false
 * on more than K_ARRAY_MAX_NAMES names, on a name with no dimensions
 * (the production requires them), on an element that is not an
 * argument, or on anything but ',' or ';' after a name. Consumes
 * through the ';' and hands back the token after it. */
#define K_ARRAY_MAX_NAMES 8

typedef struct {
    keel_slice_char element;
    keel_slice_char names[K_ARRAY_MAX_NAMES];
    int pointer_depth[K_ARRAY_MAX_NAMES];
    keel_slice_char dims[K_ARRAY_MAX_NAMES];
    size_t name_count;
} KArrayDecl;

/* decl-constexpr (keel-spec §2.2, revised 2026-09-26):
 *   'constexpr' <opaque> [ IDENT '=' <opaque> ] ';'
 * `constexpr_kw` is the already-consumed 'constexpr' token. The optional
 * `IDENT '='` only applies when a top-level '=' exists before the ';'
 * that closes the declaration — and there is at most one, so `IDENT` is
 * exactly the token immediately before it, never a choice among
 * candidates (the note right after this production in keel-spec.md
 * §2.2). Without a top-level '=', the whole declaration is opaque and
 * nothing is registered — not a failure (keel-spec §4.2: it "segue para
 * o compilador C e não registra constante utilizável pela tradução").
 *
 * No pushback needed: track the current token and the one right before
 * it as you scan (each is a cheap `keel_slice_char` copy) — when the
 * current token is, at depth 0, '=' or ';', the one you were already
 * holding is either the required name (stopped at '=') or ordinary
 * opaque content (stopped at ';' with no '=' found at all).
 *
 * Success, with a name: `out->has_name = true`, `out->name` is that
 * identifier, registered into `symtab` as `K_SYM_CONSTANT`; the
 * initializer after '=' is skipped with `parser_scan_opaque_until` (already
 * accepted), terminator `";"` only.
 * Success, without a name: `out->has_name = false`, `out->name` is
 * `(keel_slice_char){0}`; nothing registered.
 * Failure (`constexpr-name-missing`, keel-spec §4.2 — this function only
 * detects the condition; a diagnostic sink isn't wired in yet): a
 * top-level '=' was found but there was no token before it, or the token
 * right before it is not an `IDENT` (checked with `token_is_ident`).
 * Returns `false` immediately, without registering anything and without
 * touching `*next_out` — same convention as `parser_declarator_known_type`'s
 * `K_SPEC_NONE` case.
 *
 * Either success path consumes through the closing ';' and hands back
 * the token after it. */
typedef struct {
    bool has_name;
    keel_slice_char name;
} KConstexprDecl;

#define K_PROTOCOL_MAX_ITEMS 16
#define K_PROTOCOL_MAX_PARAMS 8

typedef enum { K_ROLE_NONE, K_ROLE_PARENT, K_ROLE_CHILD, K_ROLE_INVALIDATES, K_ROLE_CONSUMES } KRole;

typedef struct {
    keel_slice_char name;
    size_t arity;
    size_t receiver;                       /* parameter index of the implementer; SIZE_MAX if none */
    KRole result_role;                     /* K_ROLE_CHILD when written */
    keel_slice_char returns;               /* the last name of the return type: an associated type, or a C type */
    KRole roles[K_PROTOCOL_MAX_PARAMS];
    KRole roles_inv[K_PROTOCOL_MAX_PARAMS]; /* the second role of a position, of `invalidates`/`consumes` (rule 19) */
} KProtocolVerb;

typedef struct {
    keel_slice_char name, implementer;     /* implementer empty in the composition form */
    keel_slice_char assoc[K_PROTOCOL_MAX_ITEMS];
    size_t assoc_count;
    KProtocolVerb verbs[K_PROTOCOL_MAX_ITEMS];
    size_t verb_count;
    keel_slice_char components[K_PROTOCOL_MAX_ITEMS];
    size_t component_count;
} KProtocolDecl;

#endif /* CGEN_ENGINE_PARSER_TYPES_H */
