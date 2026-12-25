/* tree.type.h — generated from tree.k by cgen, C11 profile. */
#ifndef TREE_TYPE_H
#define TREE_TYPE_H

#include "keel.type.h"
#include "keel/keel_slice_char.type.h"
#include "keel/keel_buffer_storage_KSymbol.type.h"
#include "keel/keel_buffer_storage_KLexeme.type.h"
#include "keel/keel_buffer_storage_KAstNode.type.h"
#include "keel/keel_buffer_storage_KInstanceUse.type.h"
#include "keel/keel_buffer_storage_KIsland.type.h"
#include "keel/keel_buffer_char.type.h"
#include "keel/keel_buffer_storage_KTraversal.type.h"
#include "keel/keel_buffer_storage_KClosure.type.h"
#include "keel/keel_buffer_storage_KUnavailable.type.h"

#line 14 "tree.k"
#include <stddef.h>
#line 18 "tree.k"
typedef keel_buffer_storage_KSymbol tree_KSymbolTable;
#line 20 "tree.k"
typedef struct tree_KAst {
    keel_slice_char source;
    keel_buffer_storage_KLexeme tokens;
    keel_buffer_storage_KAstNode nodes;
    size_t module;
    tree_KSymbolTable *symbols;
    size_t error_token;
    bool error_is_capacity;
    bool error_is_extent_limit;
    bool error_is_tags_limit;
    bool imports_or_declares_drafts;
    keel_buffer_storage_KInstanceUse instances;
    keel_buffer_storage_KIsland islands;
    keel_buffer_char island_text;
    keel_buffer_storage_KTraversal traversals;
    keel_buffer_storage_KClosure closure;
    keel_buffer_storage_KUnavailable unavailable;
    keel_buffer_char closure_text;
    size_t *decl_slots;
    size_t decl_slots_n;
} tree_KAst;

#endif /* TREE_TYPE_H */
