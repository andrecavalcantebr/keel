/* storage.type.h — generated from storage.k by cgen, C11 profile. */
#ifndef STORAGE_TYPE_H
#define STORAGE_TYPE_H

#include "keel.type.h"
#include "keel/keel_slice_char.type.h"

#line 14 "storage.k"
#include "engine/storage_kinds.h"
#line 16 "storage.k"
typedef struct storage_KSymbol {
    keel_slice_char name;
    KSymKind kind;
    int arity;






    const struct KModule *origin;
    int dim_arity;
    bool published_import;
    keel_slice_char value;
    keel_slice_char alias;

} storage_KSymbol;
#line 34 "storage.k"
typedef struct storage_KLexeme {
    KToken token;
    TKPpKind pp_kind;
    bool directive;
} storage_KLexeme;
#line 40 "storage.k"
typedef struct storage_KAstNode {
    KAstKind kind;
    size_t first, end;
    size_t anchor;
    size_t name_first, name_end;
    size_t body_first, body_end;
    size_t dim_first, dim_end;
    size_t tags_first, tags_end;
    size_t type_first, type_end;
    size_t alias;
    bool has_types;
    bool clause_swapped;
    bool is_public;
    bool is_inline;
    bool is_draft;
} storage_KAstNode;
#line 58 "storage.k"
typedef struct storage_KInstanceUse {
    size_t first, end;
    char symbol[K_INSTANCE_NAME_CAP];
    size_t symbol_len;
} storage_KInstanceUse;
#line 69 "storage.k"
typedef struct storage_KClosure {
    KClosureKind kind;
    char symbol[K_INSTANCE_NAME_CAP];
    size_t symbol_len;
    const struct KModule *module;
    const struct KModule *proto_concrete_module;

    keel_slice_char modifier;

    size_t argc;
    size_t arg_text[K_CLOSURE_ARGS], arg_len[K_CLOSURE_ARGS];


    size_t arg_spell[K_CLOSURE_ARGS], arg_spell_len[K_CLOSURE_ARGS];
    int arg_instance[K_CLOSURE_ARGS];
    KClosureOrigin origin;
    int from;
    keel_slice_char verb;
    size_t arity;
    size_t unavailable_first, unavailable_count;
} storage_KClosure;
#line 92 "storage.k"
typedef struct storage_KUnavailable {
    keel_slice_char verb;
    size_t arity;
    size_t cause_text, cause_len;
} storage_KUnavailable;
#line 98 "storage.k"
typedef struct storage_KTraversal {
    KTravContainer container;

    size_t sym, sym_len;
    size_t verbs, verbs_len;
    bool chain;

    bool by_pointer;
    bool by_value;
    bool is_const;
    bool ptr_overloaded;
} storage_KTraversal;
#line 113 "storage.k"
typedef struct storage_KIsland {
    KIslandKind kind;
    uint32_t trav;
    size_t anchor;
    size_t text, text_len;
} storage_KIsland;

#endif /* STORAGE_TYPE_H */
