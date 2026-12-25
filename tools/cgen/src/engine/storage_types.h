/*
   FILE: storage_types.h
   DESC: The C view of the storage types and of their buffers
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/storage_types.h — the types of storage.k and their buffers under the short names the C bodies
 * of the engine use. The functions behind them are the real base's (base/keel/buffer.k), so an index
 * past the length stops at KEEL_CHECK. The cast is the one thing the bridge adds: the verbs of
 * `buffer` take a `buffer *`, and most of the engine reads through a `const KAst *`. It goes away
 * module by module, as the bodies come to call `buffer.ptr` themselves (cgen-em-keel §5, level 2). */
#ifndef CGEN_STORAGE_TYPES_H
#define CGEN_STORAGE_TYPES_H
#include "engine/storage_kinds.h"
#include "tree.type.h"
#include "keel/keel_buffer_char.h"
#include "keel/keel_buffer_storage_KSymbol.h"
#include "keel/keel_buffer_storage_KLexeme.h"
#include "keel/keel_buffer_storage_KAstNode.h"
#include "keel/keel_buffer_storage_KInstanceUse.h"
#include "keel/keel_buffer_storage_KClosure.h"
#include "keel/keel_buffer_storage_KUnavailable.h"
#include "keel/keel_buffer_storage_KTraversal.h"
#include "keel/keel_buffer_storage_KIsland.h"

#define K_STORAGE_BUFFER(T) \
    typedef storage_##T T; \
    typedef keel_buffer_storage_##T keel_buffer_##T; \
    static inline keel_buffer_##T keel_buffer_##T##_from(T *p, size_t cap) { \
        return keel_buffer_storage_##T##_from(p, cap); \
    } \
    static inline keel_buffer_##T keel_buffer_##T##_of(T *p, size_t n) { \
        return keel_buffer_storage_##T##_of(p, n); \
    } \
    static inline T *keel_buffer_##T##_ptr(const keel_buffer_##T *b, size_t i) { \
        return keel_buffer_storage_##T##_ptr1((keel_buffer_##T *)b, i); \
    }
K_STORAGE_BUFFER(KSymbol)
K_STORAGE_BUFFER(KLexeme)
K_STORAGE_BUFFER(KAstNode)
K_STORAGE_BUFFER(KInstanceUse)
K_STORAGE_BUFFER(KClosure)
K_STORAGE_BUFFER(KUnavailable)
K_STORAGE_BUFFER(KTraversal)
K_STORAGE_BUFFER(KIsland)
#undef K_STORAGE_BUFFER

/* the text at offset `at` of a pool of strings (KAst.island_text, KAst.closure_text). Not an element but
 * where a text begins: an empty one written last begins at the length. */
static inline const char *k_text_at(const keel_buffer_char *b, size_t at) {
    KEEL_CHECK(at <= b->len, "index-out-of-length");
    return b->ptr + at;
}

#endif
