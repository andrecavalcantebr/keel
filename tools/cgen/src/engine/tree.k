/*
   FILE: tree.k
   DESC: The tables of a module: its symbols and its syntax tree
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module tree;
/* engine/tree.k — the containers of the types of storage.k, and with them the instances of the base
 * the engine is built against. Source and token storage outlive the tree; the caller gives both. */
import keel.slice as slice;
import keel.buffer as buffer;
import storage types;
import_c <stddef.h>;

/* [P2] Ordered by insertion, not by hash — the emission order is the
 * declaration order (codegen §6), and iteration here is that order. */
pub typedef buffer.buffer KSymbol KSymbolTable;

pub typedef struct KAst {
    slice.slice char source;
    buffer.buffer KLexeme tokens;
    buffer.buffer KAstNode nodes;
    size_t module;              /* index of K_AST_MODULE */
    KSymbolTable *symbols; /* caller-owned, retained collection environment */
    size_t error_token;
    bool error_is_capacity;    /* error_token's failure is a capacity, not a syntax error */
    bool error_is_extent_limit; /* error_token is an `extent` with more than K_EXTENT_MAX_DIMS groups */
    bool error_is_tags_limit;  /* error_token is a `tags` set with more than K_TAGS_MAX_ITEMS items */
    bool imports_or_declares_drafts;
    buffer.buffer KInstanceUse instances;
    buffer.buffer KIsland islands;   /* pass 3, sorted by anchor */
    buffer.buffer char island_text;  /* the islands' detail columns */
    buffer.buffer KTraversal traversals; /* what each `foreach` and `walk` island goes over */
    buffer.buffer KClosure closure;      /* the closed set of instances (stage 4i) */
    buffer.buffer KUnavailable unavailable;  /* the verbs each of them loses */
    buffer.buffer char closure_text; /* the closure's strings: arguments, causes */
    size_t *decl_slots;        /* ast.index_decls: a hash of the declared names, NULL when not built (the emitter then scans the nodes) */
    size_t decl_slots_n;       /* its slots, a power of two */
} KAst;
