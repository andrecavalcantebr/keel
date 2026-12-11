/*
   FILE: storage_types.h
   DESC: Storage types of the engine (the bootstrap base buffers and slices)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Sep, 2026
   LICENSE: GPL v3
 */
#ifndef CGEN_STORAGE_TYPES_H
#define CGEN_STORAGE_TYPES_H
#include "engine/lexer/lexer.h"
#include <stdint.h>
typedef enum {
    K_SYM_TYPE,        /* typedef, named struct/union/enum, module type                    */
    K_SYM_MODIFIER,    /* arity and kind of each parameter                                 */
    K_SYM_FUNCTION,    /* declared return and arities                                      */
    K_SYM_VARIABLE,
    K_SYM_CONSTANT,    /* constexpr, enum constant                                         */
    K_SYM_TAGS,        /* closed set and its values                                        */
    K_SYM_MODULE,      /* active import alias                                              */
    K_SYM_EXTERN_C,    /* extern_c name: only the variable/function distinction            */
    K_SYM_PROTOCOL     /* named contract (keel-spec §5.1); emits no C                      */
} KSymKind;

struct KModule;

typedef struct {
    keel_slice_char name;   /* the keel name, as spelled */
    KSymKind kind;
    int arity;   /* K_SYM_MODIFIER: the declaring module's own dim+tags+type
                    binder count (parser-design §4.3: "a assinatura do
                    módulo fixa a quantidade... de todos os seus
                    modificadores" — every modifier of a module shares its
                    arity). K_SYM_FUNCTION: parameter count. Unused (0) for
                    the other kinds so far — this grows with later etapas,
                    same way KModuleHeader grew its binders. */
    const struct KModule *origin; /* declaration identity, also alias target */
    int dim_arity;
    bool published_import; /* K_SYM_MODULE: qualifier exported by this file */
    keel_slice_char value; /* explicit constexpr initializer, if present */
    keel_slice_char alias; /* K_SYM_TYPE: the specifier of `typedef M T name;`, as written, when it may be an instance
                              of a modifier (the name stands for that instance, spec §4.2, `known-type`) */
} KSymbol;

typedef struct {
    KToken token;
    TKPpKind pp_kind;
    bool directive;
} KLexeme;

typedef enum {
    K_AST_MODULE, K_AST_IMPORT, K_AST_IMPORT_C, K_AST_EXTERN_C,
    K_AST_MODIFIER, K_AST_TAGS, K_AST_TYPE, K_AST_CONSTEXPR,
    K_AST_FUNCTION, K_AST_VARIABLE, K_AST_PROTOCOL, K_AST_INSTANCE, K_AST_OPAQUE
} KAstKind;

typedef struct {
    KAstKind kind;
    size_t first, end;          /* token span [first, end) */
    size_t anchor;              /* token used for diagnostics and the dump */
    size_t name_first, name_end;/* name/path span [first, end); empty if absent */
    size_t body_first, body_end;/* function/aggregate body, if any */
    size_t dim_first, dim_end;  /* module binders; empty ranges if absent */
    size_t tags_first, tags_end;
    size_t type_first, type_end;
    size_t alias;               /* import alias token; SIZE_MAX if absent */
    bool has_types;             /* import ... types */
    bool clause_swapped;        /* import ... types as A */
    bool is_public;             /* default visibility is public */
    bool is_inline;
    bool is_draft;              /* function declaration without a matching body */
} KAstNode;

#define K_INSTANCE_NAME_CAP 256 /* the buffer: K_GENERATED_NAME_MAX plus room for what the checks need, and the zero */
#define K_GENERATED_NAME_MAX 215 /* the longest generated name (backend §2.4): it is also a file name, and the file systems take 255 */
/* Direct, concrete uses only; transitive generic instantiation is a later pass. */
typedef struct KInstanceUse {
    size_t first, end;
    char symbol[K_INSTANCE_NAME_CAP];
    size_t symbol_len;
} KInstanceUse;

/* The closed set of instances (parser-design §5, codegen §7.3): what the
 * module writes, what its calls take (`keel.array`, functions over a
 * protocol), and what the available verbs of those bring, until nothing new
 * appears. Strings (the arguments' symbols, the causes) live in
 * KAst.closure_text, by offset and length. */
#define K_CLOSURE_ARGS 4
typedef enum { K_CLOSURE_WRITTEN, K_CLOSURE_CALL, K_CLOSURE_VERB } KClosureOrigin;
typedef enum { K_CLOSURE_INSTANCE, K_CLOSURE_PROTOCOL_FUNCTION } KClosureKind;
typedef struct KClosure {
    KClosureKind kind;
    char symbol[K_INSTANCE_NAME_CAP];
    size_t symbol_len;
    const struct KModule *module;       /* the generic module; the protocol's module for a function */
    const struct KModule *proto_concrete_module;   /* K_CLOSURE_PROTOCOL_FUNCTION over a type that is not
                                           itself a generic instance (spec §4.14): that type's own module */
    keel_slice_char modifier;           /* the modifier's name, empty for a module of verbs;
                                            K_CLOSURE_PROTOCOL_FUNCTION over such a type: the function's plain name */
    size_t argc;
    size_t arg_text[K_CLOSURE_ARGS], arg_len[K_CLOSURE_ARGS];   /* each argument's C symbol; K_CLOSURE_PROTOCOL_FUNCTION
                                           over a type that is not a generic instance: arg_text[0]/arg_len[0] is that
                                           type's own C symbol (argc 1), pooled the same way */
    size_t arg_spell[K_CLOSURE_ARGS], arg_spell_len[K_CLOSURE_ARGS];   /* and its C spelling: `const char` for `const_char` */
    int arg_instance[K_CLOSURE_ARGS];   /* the closure entry of an argument that is an instance, or -1 */
    KClosureOrigin origin;
    int from;                           /* K_CLOSURE_VERB: the entry whose verb brought it */
    keel_slice_char verb;               /* that verb, as its module spells it */
    size_t arity;
    size_t unavailable_first, unavailable_count;   /* in KAst.unavailable */
} KClosure;

/* a verb an instance does not keep (spec §4.3, rules 11 to 13) */
typedef struct KUnavailable {
    keel_slice_char verb;
    size_t arity;
    size_t cause_text, cause_len;       /* in KAst.closure_text */
} KUnavailable;

/* Islands (parser-design §2.3, cgen-tool §5.2): what pass 3 recognizes in
 * signatures and bodies. The detail column lives in KAst.island_text
 * (`text`, `text_len`), already formatted the way the dump prints it. */
typedef enum {
    K_ISLAND_TYPE, K_ISLAND_NAME, K_ISLAND_CALL,
    K_ISLAND_REF, K_ISLAND_DEFER, K_ISLAND_IMPLICIT_INIT,
    K_ISLAND_FOREACH, K_ISLAND_MATCH, K_ISLAND_INDEX,
    K_ISLAND_RANGE_INDEX, K_ISLAND_ARRAY, K_ISLAND_ARRAY_INDEX, K_ISLAND_WALK,
    K_ISLAND_PARALLEL, K_ISLAND_WORKER_EXIT, K_ISLAND_ELSE, K_ISLAND_EXTENT,
    K_ISLAND_COLUMN
} KIslandKind;

/* What a `foreach` or `walk` goes over (spec §4.7), as pass 3 resolved it: the
 * emitter reads this, and never the detail column, which is only for the dump. */
typedef enum {
    K_TRAV_UNTYPED,             /* a name with no keel type pass 3 knows: an `array`, or not keel's */
    K_TRAV_RANGE_LITERAL,       /* `a..b` */
    K_TRAV_TYPED                /* a local of a declared type */
} KTravContainer;

typedef struct KTraversal {
    KTravContainer container;
    /* K_TRAV_TYPED, each an offset and a length in island_text: */
    size_t type, type_len;      /* the type as written: `buffer i32`, `range`, `fv.vec f32` */
    size_t sym, sym_len;        /* its C symbol (the instance's, for a `typedef` of one); empty when unnamed */
    size_t verbs, verbs_len;    /* the prefix of its verbs: the symbol, or the module the chain of
                                   names found them in (spec §5.1, rule 3) */
    bool chain;                 /* the verbs come from that chain, and so their prefix is a module's */
} KTraversal;

typedef struct KIsland {
    KIslandKind kind;
    uint32_t trav;              /* K_ISLAND_FOREACH and K_ISLAND_WALK: its entry in KAst.traversals */
    size_t anchor;              /* token index of the island's anchor (§5.2) */
    size_t text, text_len;      /* detail: offset and length in island_text */
} KIsland;

#endif
