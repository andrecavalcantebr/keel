/*
   FILE: storage_kinds.h
   DESC: The enums and limits of the engine's storage types
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/storage_kinds.h — what the fields of storage.k need from C: the kinds, whose constants keep
 * their C names, and the limits that size a field. The types themselves are keel (storage.k). */
#ifndef CGEN_STORAGE_KINDS_H
#define CGEN_STORAGE_KINDS_H
#include "engine/lexer/lexer_types.h"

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

typedef enum {
    K_AST_MODULE, K_AST_IMPORT, K_AST_IMPORT_C, K_AST_EXTERN_C,
    K_AST_MODIFIER, K_AST_TAGS, K_AST_TYPE, K_AST_CONSTEXPR,
    K_AST_FUNCTION, K_AST_VARIABLE, K_AST_PROTOCOL, K_AST_INSTANCE, K_AST_OPAQUE
} KAstKind;

#define K_INSTANCE_NAME_CAP 256 /* the buffer: K_GENERATED_NAME_MAX plus room for what the checks need, and the zero */
#define K_GENERATED_NAME_MAX 215 /* the longest generated name (backend §2.4): it is also a file name, and the file systems take 255 */

#define K_CLOSURE_ARGS 4
typedef enum { K_CLOSURE_WRITTEN, K_CLOSURE_CALL, K_CLOSURE_VERB } KClosureOrigin;
typedef enum { K_CLOSURE_INSTANCE, K_CLOSURE_PROTOCOL_FUNCTION } KClosureKind;

/* Islands (parser-design §2.3, cgen-tool §5.2): what pass 3 recognizes in
 * signatures and bodies. */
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
    K_TRAV_TYPED                /* a container whose type pass 3 knows: a local, a field, an element, a view, a call */
} KTravContainer;

struct KModule;

#endif
