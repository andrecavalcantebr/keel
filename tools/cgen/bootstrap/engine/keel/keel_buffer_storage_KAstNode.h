/* keel/keel_buffer_storage_KAstNode.h — generated from keel/buffer.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_BUFFER_STORAGE_KASTNODE_H
#define KEEL_KEEL_BUFFER_STORAGE_KASTNODE_H

#include "keel/keel_buffer_storage_KAstNode.type.h"
#include "keel/keel_buffer.type.h"
#include "keel/keel_slice_storage_KAstNode.type.h"
#include "keel/keel_outcome_storage_KAstNode.type.h"
#include "keel/keel_outcome_keel_buffer_storage_KAstNode.type.h"
#include "keel/keel_range.type.h"
#include "storage.type.h"

typedef struct keel_arena keel_arena;
#line 26 "keel/buffer.k"
static inline keel_buffer_storage_KAstNode keel_buffer_storage_KAstNode_from(storage_KAstNode *p, size_t n);
#line 31 "keel/buffer.k"
static inline keel_buffer_storage_KAstNode keel_buffer_storage_KAstNode_of(storage_KAstNode *p, size_t n);
#line 38 "keel/buffer.k"
static inline size_t keel_buffer_storage_KAstNode_length(const keel_buffer_storage_KAstNode *b);
static inline size_t keel_buffer_storage_KAstNode_capacity(const keel_buffer_storage_KAstNode *b);
static inline storage_KAstNode      keel_buffer_storage_KAstNode_get(const keel_buffer_storage_KAstNode *b, size_t i);
static inline void   keel_buffer_storage_KAstNode_set(keel_buffer_storage_KAstNode *b, size_t i, storage_KAstNode v);
static inline storage_KAstNode     *keel_buffer_storage_KAstNode_ptr(const keel_buffer_storage_KAstNode *b);
static inline storage_KAstNode     *keel_buffer_storage_KAstNode_ptr1(const keel_buffer_storage_KAstNode *b, size_t i);
#line 45 "keel/buffer.k"
static inline storage_KAstNode *keel_buffer_storage_KAstNode_push(keel_buffer_storage_KAstNode *b);
#line 50 "keel/buffer.k"
static inline storage_KAstNode *keel_buffer_storage_KAstNode_push1(keel_buffer_storage_KAstNode *b, storage_KAstNode v);
#line 56 "keel/buffer.k"
static inline storage_KAstNode *keel_buffer_storage_KAstNode_pop(keel_buffer_storage_KAstNode *b);
#line 61 "keel/buffer.k"
static inline void keel_buffer_storage_KAstNode_clear(keel_buffer_storage_KAstNode *b);
#line 64 "keel/buffer.k"
static inline keel_outcome_storage_KAstNode keel_buffer_storage_KAstNode_at(const keel_buffer_storage_KAstNode *b, size_t i);
#line 72 "keel/buffer.k"
static inline keel_slice_storage_KAstNode keel_buffer_storage_KAstNode_as_slice(const keel_buffer_storage_KAstNode *b);
#line 76 "keel/buffer.k"
static inline keel_slice_storage_KAstNode keel_buffer_storage_KAstNode_as_slice2(const keel_buffer_storage_KAstNode *b, size_t a, size_t c);
#line 82 "keel/buffer.k"
static inline keel_slice_storage_KAstNode keel_buffer_storage_KAstNode_as_slice1(const keel_buffer_storage_KAstNode *b, keel_range r);
#line 85 "keel/buffer.k"
static inline keel_outcome_keel_buffer_storage_KAstNode keel_buffer_storage_KAstNode_clone(keel_arena *a, const keel_buffer_storage_KAstNode *b);
#line 95 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_storage_KAstNode_begin(const keel_buffer_storage_KAstNode *b);
static inline bool   keel_buffer_storage_KAstNode_has_next(const keel_buffer_storage_KAstNode *b, keel_buffer_cursor *c);
static inline storage_KAstNode     *keel_buffer_storage_KAstNode_next(const keel_buffer_storage_KAstNode *b, keel_buffer_cursor *c);
#line 101 "keel/buffer.k"
static inline keel_slice_storage_KAstNode keel_buffer_storage_KAstNode_partition(const keel_buffer_storage_KAstNode *b, size_t k, size_t w);

#include "keel/keel_arena.h"
#include "keel/keel_outcome_keel_buffer_storage_KAstNode.h"
#include "keel/keel_outcome_storage_KAstNode.h"

#line 26 "keel/buffer.k"
static inline keel_buffer_storage_KAstNode keel_buffer_storage_KAstNode_from(storage_KAstNode *p, size_t n) {
    return (keel_buffer_storage_KAstNode){ p ? n : 0, 0, p };
}
#line 31 "keel/buffer.k"
static inline keel_buffer_storage_KAstNode keel_buffer_storage_KAstNode_of(storage_KAstNode *p, size_t n) {
    return (keel_buffer_storage_KAstNode){ p ? n : 0, p ? n : 0, p };
}
#line 38 "keel/buffer.k"
static inline size_t keel_buffer_storage_KAstNode_length(const keel_buffer_storage_KAstNode *b) { return b->len; }
static inline size_t keel_buffer_storage_KAstNode_capacity(const keel_buffer_storage_KAstNode *b) { return b->cap; }
static inline storage_KAstNode      keel_buffer_storage_KAstNode_get(const keel_buffer_storage_KAstNode *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return b->ptr[i]; }
static inline void   keel_buffer_storage_KAstNode_set(keel_buffer_storage_KAstNode *b, size_t i, storage_KAstNode v) { KEEL_CHECK(i < b->len, "set-out-of-length"); b->ptr[i] = v; }
static inline storage_KAstNode     *keel_buffer_storage_KAstNode_ptr(const keel_buffer_storage_KAstNode *b) { return b->ptr; }
static inline storage_KAstNode     *keel_buffer_storage_KAstNode_ptr1(const keel_buffer_storage_KAstNode *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return &b->ptr[i]; }
#line 45 "keel/buffer.k"
static inline storage_KAstNode *keel_buffer_storage_KAstNode_push(keel_buffer_storage_KAstNode *b) {
    if (b->len == b->cap) return NULL;
    return &b->ptr[b->len++];
}
#line 50 "keel/buffer.k"
static inline storage_KAstNode *keel_buffer_storage_KAstNode_push1(keel_buffer_storage_KAstNode *b, storage_KAstNode v) {
    if (b->len == b->cap) return NULL;
    b->ptr[b->len] = v;
    return &b->ptr[b->len++];
}
#line 56 "keel/buffer.k"
static inline storage_KAstNode *keel_buffer_storage_KAstNode_pop(keel_buffer_storage_KAstNode *b) {
    if (b->len == 0) return NULL;
    return &b->ptr[--b->len];
}
#line 61 "keel/buffer.k"
static inline void keel_buffer_storage_KAstNode_clear(keel_buffer_storage_KAstNode *b) { b->len = 0; }
#line 64 "keel/buffer.k"
static inline keel_outcome_storage_KAstNode keel_buffer_storage_KAstNode_at(const keel_buffer_storage_KAstNode *b, size_t i) {
    keel_outcome_storage_KAstNode r = {0};
    return i < b->len ? keel_outcome_storage_KAstNode_win1(&r, b->ptr[i]) : keel_outcome_storage_KAstNode_none(&r);
}
#line 72 "keel/buffer.k"
static inline keel_slice_storage_KAstNode keel_buffer_storage_KAstNode_as_slice(const keel_buffer_storage_KAstNode *b) {
    return (keel_slice_storage_KAstNode){ b->len, b->ptr };
}
#line 76 "keel/buffer.k"
static inline keel_slice_storage_KAstNode keel_buffer_storage_KAstNode_as_slice2(const keel_buffer_storage_KAstNode *b, size_t a, size_t c) {
#line 76 "keel/buffer.k"
    KEEL_CHECK(a <= c && c <= keel_buffer_storage_KAstNode_length(b), "range-index-out-of-bounds");
    if (c > b->len) c = b->len; if (a > c) a = c;
    return (keel_slice_storage_KAstNode){ c - a, b->ptr + a };
}
#line 82 "keel/buffer.k"
static inline keel_slice_storage_KAstNode keel_buffer_storage_KAstNode_as_slice1(const keel_buffer_storage_KAstNode *b, keel_range r) { return keel_buffer_storage_KAstNode_as_slice2(b, r.first, r.limit); }
#line 85 "keel/buffer.k"
static inline keel_outcome_keel_buffer_storage_KAstNode keel_buffer_storage_KAstNode_clone(keel_arena *a, const keel_buffer_storage_KAstNode *b) {
    keel_outcome_keel_buffer_storage_KAstNode r = {0};
    storage_KAstNode *data = (storage_KAstNode *)keel_arena_alloc2(a, sizeof(storage_KAstNode), _Alignof(storage_KAstNode), b->cap);
    if (!data) return keel_outcome_keel_buffer_storage_KAstNode_none(&r);
    if (b->len > 0) memcpy((void *)data, b->ptr, b->len * sizeof(storage_KAstNode));
    return keel_outcome_keel_buffer_storage_KAstNode_win1(&r, (keel_buffer_storage_KAstNode){ b->cap, b->len, data });
}
#line 95 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_storage_KAstNode_begin(const keel_buffer_storage_KAstNode *b) { (void)b; return (keel_buffer_cursor){0}; }
static inline bool   keel_buffer_storage_KAstNode_has_next(const keel_buffer_storage_KAstNode *b, keel_buffer_cursor *c) { return c->i < b->len; }
static inline storage_KAstNode     *keel_buffer_storage_KAstNode_next(const keel_buffer_storage_KAstNode *b, keel_buffer_cursor *c) { return &b->ptr[c->i++]; }
#line 101 "keel/buffer.k"
static inline keel_slice_storage_KAstNode keel_buffer_storage_KAstNode_partition(const keel_buffer_storage_KAstNode *b, size_t k, size_t w) {
    if (k == 0) return (keel_slice_storage_KAstNode){0, b->ptr};
    size_t step = b->len / k + (b->len % k ? 1 : 0);
    size_t lo = w * step;
    if (lo >= b->len) return (keel_slice_storage_KAstNode){0, b->ptr};
    size_t hi = lo + step;
    if (hi > b->len) hi = b->len;
    return (keel_slice_storage_KAstNode){ hi - lo, b->ptr + lo };
}

#endif /* KEEL_KEEL_BUFFER_STORAGE_KASTNODE_H */
