/*
   FILE: storage.k
   DESC: The element types of the engine's tables
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module storage;
/* engine/storage.k — the eight types the engine keeps in a `buffer`. They are keel's, and not of an
 * `import_c`, because only a type keel knows forms an instance (keel-spec §4.2, `unknown-argument-type`).
 * The tables of them are in tree.k: a type and a container of it by value cannot share a module yet
 * (achados/README.md, H). C code sees them by their short names through storage_types.h. */
import keel.slice as slice;
import_c "engine/storage_kinds.h";

pub typedef struct {
    slice.slice char name;   /* the keel name, as spelled */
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
    slice.slice char value; /* explicit constexpr initializer, if present */
    slice.slice char alias; /* K_SYM_TYPE: the specifier of `typedef M T name;`, as written, when it may be an instance
                              of a modifier (the name stands for that instance, spec §4.2, `known-type`) */
} KSymbol;

pub typedef struct {
    KToken token;
    TKPpKind pp_kind;
    bool directive;
} KLexeme;

pub typedef struct {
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

/* Direct, concrete uses only; transitive generic instantiation is a later pass. */
pub typedef struct KInstanceUse {
    size_t first, end;
    char symbol[K_INSTANCE_NAME_CAP];
    size_t symbol_len;
} KInstanceUse;

/* The closed set of instances (parser-design §5, codegen §7.3): what the
 * module writes, what its calls take (`keel.array`, functions over a
 * protocol), and what the available verbs of those bring, until nothing new
 * appears. Strings (the arguments' symbols, the causes) live in
 * KAst.closure_text, by offset and length. */
pub typedef struct KClosure {
    KClosureKind kind;
    char symbol[K_INSTANCE_NAME_CAP];
    size_t symbol_len;
    const struct KModule *module;       /* the generic module; the protocol's module for a function */
    const struct KModule *proto_concrete_module;   /* K_CLOSURE_PROTOCOL_FUNCTION over a type that is not
                                           itself a generic instance (spec §4.14): that type's own module */
    slice.slice char modifier;           /* the modifier's name, empty for a module of verbs;
                                            K_CLOSURE_PROTOCOL_FUNCTION over such a type: the function's plain name */
    size_t argc;
    size_t arg_text[K_CLOSURE_ARGS], arg_len[K_CLOSURE_ARGS];   /* each argument's C symbol; K_CLOSURE_PROTOCOL_FUNCTION
                                           over a type that is not a generic instance: arg_text[0]/arg_len[0] is that
                                           type's own C symbol (argc 1), pooled the same way */
    size_t arg_spell[K_CLOSURE_ARGS], arg_spell_len[K_CLOSURE_ARGS];   /* and its C spelling: `const char` for `const_char` */
    int arg_instance[K_CLOSURE_ARGS];   /* the closure entry of an argument that is an instance, or -1 */
    KClosureOrigin origin;
    int from;                           /* K_CLOSURE_VERB: the entry whose verb, or whose fields (`arity` is SIZE_MAX), brought it */
    slice.slice char verb;               /* that verb, as its module spells it */
    size_t arity;
    size_t unavailable_first, unavailable_count;   /* in KAst.unavailable */
} KClosure;

/* a verb an instance does not keep (spec §4.3, rules 11 to 13) */
pub typedef struct KUnavailable {
    slice.slice char verb;
    size_t arity;
    size_t cause_text, cause_len;       /* in KAst.closure_text */
} KUnavailable;

pub typedef struct KTraversal {
    KTravContainer container;
    /* K_TRAV_TYPED, each an offset and a length in island_text: */
    size_t sym, sym_len;        /* the C symbol of the container's type (the instance's, for a `typedef` of one); empty when unnamed */
    size_t verbs, verbs_len;    /* the prefix of its verbs: the instance's symbol, or a module's */
    bool chain;                 /* the prefix is a module's: the one the chain of names stopped at (spec §5.1, rule 3),
                                   or the one that declares a type that is no instance */
    bool by_pointer;            /* the container is a pointer to the object */
    bool by_value;              /* the verbs of the construction take the object by value (backend §5.7, rules 1 and 8) */
    bool is_const;              /* the object is `const`: so is the pointee of its temporary */
    bool ptr_overloaded;        /* the module declares `ptr` in more than one arity: its symbol has the suffix */
} KTraversal;

/* An island of pass 3. The detail column lives in KAst.island_text
 * (`text`, `text_len`), already formatted the way the dump prints it. */
pub typedef struct KIsland {
    KIslandKind kind;
    uint32_t trav;              /* K_ISLAND_FOREACH and K_ISLAND_WALK: its entry in KAst.traversals */
    size_t anchor;              /* token index of the island's anchor (§5.2) */
    size_t text, text_len;      /* detail: offset and length in island_text */
} KIsland;
