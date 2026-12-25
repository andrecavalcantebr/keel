/* keel/keel_buffer_storage_KLexeme.h — generated from keel/buffer.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_BUFFER_STORAGE_KLEXEME_H
#define KEEL_KEEL_BUFFER_STORAGE_KLEXEME_H

#include "keel/keel_buffer_storage_KLexeme.type.h"
#include "keel/keel_buffer.type.h"
#include "keel/keel_slice_storage_KLexeme.type.h"
#include "keel/keel_outcome_storage_KLexeme.type.h"
#include "keel/keel_outcome_keel_buffer_storage_KLexeme.type.h"
#include "keel/keel_range.type.h"
#include "storage.type.h"

typedef struct keel_arena keel_arena;
#line 26 "keel/buffer.k"
static inline keel_buffer_storage_KLexeme keel_buffer_storage_KLexeme_from(storage_KLexeme *p, size_t n);
#line 31 "keel/buffer.k"
static inline keel_buffer_storage_KLexeme keel_buffer_storage_KLexeme_of(storage_KLexeme *p, size_t n);
#line 35 "keel/buffer.k"
static inline size_t keel_buffer_storage_KLexeme_length(keel_buffer_storage_KLexeme *b);
static inline size_t keel_buffer_storage_KLexeme_capacity(keel_buffer_storage_KLexeme *b);
static inline storage_KLexeme      keel_buffer_storage_KLexeme_get(keel_buffer_storage_KLexeme *b, size_t i);
static inline void   keel_buffer_storage_KLexeme_set(keel_buffer_storage_KLexeme *b, size_t i, storage_KLexeme v);
static inline storage_KLexeme     *keel_buffer_storage_KLexeme_ptr(keel_buffer_storage_KLexeme *b);
static inline storage_KLexeme     *keel_buffer_storage_KLexeme_ptr1(keel_buffer_storage_KLexeme *b, size_t i);
#line 42 "keel/buffer.k"
static inline storage_KLexeme *keel_buffer_storage_KLexeme_push(keel_buffer_storage_KLexeme *b);
#line 47 "keel/buffer.k"
static inline storage_KLexeme *keel_buffer_storage_KLexeme_push1(keel_buffer_storage_KLexeme *b, storage_KLexeme v);
#line 53 "keel/buffer.k"
static inline storage_KLexeme *keel_buffer_storage_KLexeme_pop(keel_buffer_storage_KLexeme *b);
#line 58 "keel/buffer.k"
static inline void keel_buffer_storage_KLexeme_clear(keel_buffer_storage_KLexeme *b);
#line 61 "keel/buffer.k"
static inline keel_outcome_storage_KLexeme keel_buffer_storage_KLexeme_at(keel_buffer_storage_KLexeme *b, size_t i);
#line 69 "keel/buffer.k"
static inline keel_slice_storage_KLexeme keel_buffer_storage_KLexeme_as_slice(keel_buffer_storage_KLexeme *b);
#line 73 "keel/buffer.k"
static inline keel_slice_storage_KLexeme keel_buffer_storage_KLexeme_as_slice2(keel_buffer_storage_KLexeme *b, size_t a, size_t c);
#line 79 "keel/buffer.k"
static inline keel_slice_storage_KLexeme keel_buffer_storage_KLexeme_as_slice1(keel_buffer_storage_KLexeme *b, keel_range r);
#line 82 "keel/buffer.k"
static inline keel_outcome_keel_buffer_storage_KLexeme keel_buffer_storage_KLexeme_clone(keel_arena *a, keel_buffer_storage_KLexeme *b);
#line 92 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_storage_KLexeme_begin(keel_buffer_storage_KLexeme *b);
static inline bool   keel_buffer_storage_KLexeme_has_next(keel_buffer_storage_KLexeme *b, keel_buffer_cursor *c);
static inline storage_KLexeme     *keel_buffer_storage_KLexeme_next(keel_buffer_storage_KLexeme *b, keel_buffer_cursor *c);
#line 98 "keel/buffer.k"
static inline keel_slice_storage_KLexeme keel_buffer_storage_KLexeme_partition(keel_buffer_storage_KLexeme *b, size_t k, size_t w);

#include "keel/keel_arena.h"
#include "keel/keel_outcome_keel_buffer_storage_KLexeme.h"
#include "keel/keel_outcome_storage_KLexeme.h"

#line 26 "keel/buffer.k"
static inline keel_buffer_storage_KLexeme keel_buffer_storage_KLexeme_from(storage_KLexeme *p, size_t n) {
    return (keel_buffer_storage_KLexeme){ p ? n : 0, 0, p };
}
#line 31 "keel/buffer.k"
static inline keel_buffer_storage_KLexeme keel_buffer_storage_KLexeme_of(storage_KLexeme *p, size_t n) {
    return (keel_buffer_storage_KLexeme){ p ? n : 0, p ? n : 0, p };
}
#line 35 "keel/buffer.k"
static inline size_t keel_buffer_storage_KLexeme_length(keel_buffer_storage_KLexeme *b) { return b->len; }
static inline size_t keel_buffer_storage_KLexeme_capacity(keel_buffer_storage_KLexeme *b) { return b->cap; }
static inline storage_KLexeme      keel_buffer_storage_KLexeme_get(keel_buffer_storage_KLexeme *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return b->ptr[i]; }
static inline void   keel_buffer_storage_KLexeme_set(keel_buffer_storage_KLexeme *b, size_t i, storage_KLexeme v) { KEEL_CHECK(i < b->len, "set-out-of-length"); b->ptr[i] = v; }
static inline storage_KLexeme     *keel_buffer_storage_KLexeme_ptr(keel_buffer_storage_KLexeme *b) { return b->ptr; }
static inline storage_KLexeme     *keel_buffer_storage_KLexeme_ptr1(keel_buffer_storage_KLexeme *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return &b->ptr[i]; }
#line 42 "keel/buffer.k"
static inline storage_KLexeme *keel_buffer_storage_KLexeme_push(keel_buffer_storage_KLexeme *b) {
    if (b->len == b->cap) return NULL;
    return &b->ptr[b->len++];
}
#line 47 "keel/buffer.k"
static inline storage_KLexeme *keel_buffer_storage_KLexeme_push1(keel_buffer_storage_KLexeme *b, storage_KLexeme v) {
    if (b->len == b->cap) return NULL;
    b->ptr[b->len] = v;
    return &b->ptr[b->len++];
}
#line 53 "keel/buffer.k"
static inline storage_KLexeme *keel_buffer_storage_KLexeme_pop(keel_buffer_storage_KLexeme *b) {
    if (b->len == 0) return NULL;
    return &b->ptr[--b->len];
}
#line 58 "keel/buffer.k"
static inline void keel_buffer_storage_KLexeme_clear(keel_buffer_storage_KLexeme *b) { b->len = 0; }
#line 61 "keel/buffer.k"
static inline keel_outcome_storage_KLexeme keel_buffer_storage_KLexeme_at(keel_buffer_storage_KLexeme *b, size_t i) {
    keel_outcome_storage_KLexeme r = {0};
    return i < b->len ? keel_outcome_storage_KLexeme_win1(&r, b->ptr[i]) : keel_outcome_storage_KLexeme_none(&r);
}
#line 69 "keel/buffer.k"
static inline keel_slice_storage_KLexeme keel_buffer_storage_KLexeme_as_slice(keel_buffer_storage_KLexeme *b) {
    return (keel_slice_storage_KLexeme){ b->len, b->ptr };
}
#line 73 "keel/buffer.k"
static inline keel_slice_storage_KLexeme keel_buffer_storage_KLexeme_as_slice2(keel_buffer_storage_KLexeme *b, size_t a, size_t c) {
#line 73 "keel/buffer.k"
    KEEL_CHECK(a <= c && c <= keel_buffer_storage_KLexeme_length(b), "range-index-out-of-bounds");
    if (c > b->len) c = b->len; if (a > c) a = c;
    return (keel_slice_storage_KLexeme){ c - a, b->ptr + a };
}
#line 79 "keel/buffer.k"
static inline keel_slice_storage_KLexeme keel_buffer_storage_KLexeme_as_slice1(keel_buffer_storage_KLexeme *b, keel_range r) { return keel_buffer_storage_KLexeme_as_slice2(b, r.first, r.limit); }
#line 82 "keel/buffer.k"
static inline keel_outcome_keel_buffer_storage_KLexeme keel_buffer_storage_KLexeme_clone(keel_arena *a, keel_buffer_storage_KLexeme *b) {
    keel_outcome_keel_buffer_storage_KLexeme r = {0};
    storage_KLexeme *data = (storage_KLexeme *)keel_arena_alloc2(a, sizeof(storage_KLexeme), _Alignof(storage_KLexeme), b->cap);
    if (!data) return keel_outcome_keel_buffer_storage_KLexeme_none(&r);
    if (b->len > 0) memcpy((void *)data, b->ptr, b->len * sizeof(storage_KLexeme));
    return keel_outcome_keel_buffer_storage_KLexeme_win1(&r, (keel_buffer_storage_KLexeme){ b->cap, b->len, data });
}
#line 92 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_storage_KLexeme_begin(keel_buffer_storage_KLexeme *b) { (void)b; return (keel_buffer_cursor){0}; }
static inline bool   keel_buffer_storage_KLexeme_has_next(keel_buffer_storage_KLexeme *b, keel_buffer_cursor *c) { return c->i < b->len; }
static inline storage_KLexeme     *keel_buffer_storage_KLexeme_next(keel_buffer_storage_KLexeme *b, keel_buffer_cursor *c) { return &b->ptr[c->i++]; }
#line 98 "keel/buffer.k"
static inline keel_slice_storage_KLexeme keel_buffer_storage_KLexeme_partition(keel_buffer_storage_KLexeme *b, size_t k, size_t w) {
    if (k == 0) return (keel_slice_storage_KLexeme){0, b->ptr};
    size_t step = b->len / k + (b->len % k ? 1 : 0);
    size_t lo = w * step;
    if (lo >= b->len) return (keel_slice_storage_KLexeme){0, b->ptr};
    size_t hi = lo + step;
    if (hi > b->len) hi = b->len;
    return (keel_slice_storage_KLexeme){ hi - lo, b->ptr + lo };
}

#endif /* KEEL_KEEL_BUFFER_STORAGE_KLEXEME_H */
