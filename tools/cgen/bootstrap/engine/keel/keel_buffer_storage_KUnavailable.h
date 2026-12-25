/* keel/keel_buffer_storage_KUnavailable.h — generated from keel/buffer.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_BUFFER_STORAGE_KUNAVAILABLE_H
#define KEEL_KEEL_BUFFER_STORAGE_KUNAVAILABLE_H

#include "keel/keel_buffer_storage_KUnavailable.type.h"
#include "keel/keel_buffer.type.h"
#include "keel/keel_slice_storage_KUnavailable.type.h"
#include "keel/keel_outcome_storage_KUnavailable.type.h"
#include "keel/keel_outcome_keel_buffer_storage_KUnavailable.type.h"
#include "keel/keel_range.type.h"
#include "storage.type.h"

typedef struct keel_arena keel_arena;
#line 26 "keel/buffer.k"
static inline keel_buffer_storage_KUnavailable keel_buffer_storage_KUnavailable_from(storage_KUnavailable *p, size_t n);
#line 31 "keel/buffer.k"
static inline keel_buffer_storage_KUnavailable keel_buffer_storage_KUnavailable_of(storage_KUnavailable *p, size_t n);
#line 35 "keel/buffer.k"
static inline size_t keel_buffer_storage_KUnavailable_length(keel_buffer_storage_KUnavailable *b);
static inline size_t keel_buffer_storage_KUnavailable_capacity(keel_buffer_storage_KUnavailable *b);
static inline storage_KUnavailable      keel_buffer_storage_KUnavailable_get(keel_buffer_storage_KUnavailable *b, size_t i);
static inline void   keel_buffer_storage_KUnavailable_set(keel_buffer_storage_KUnavailable *b, size_t i, storage_KUnavailable v);
static inline storage_KUnavailable     *keel_buffer_storage_KUnavailable_ptr(keel_buffer_storage_KUnavailable *b);
static inline storage_KUnavailable     *keel_buffer_storage_KUnavailable_ptr1(keel_buffer_storage_KUnavailable *b, size_t i);
#line 42 "keel/buffer.k"
static inline storage_KUnavailable *keel_buffer_storage_KUnavailable_push(keel_buffer_storage_KUnavailable *b);
#line 47 "keel/buffer.k"
static inline storage_KUnavailable *keel_buffer_storage_KUnavailable_push1(keel_buffer_storage_KUnavailable *b, storage_KUnavailable v);
#line 53 "keel/buffer.k"
static inline storage_KUnavailable *keel_buffer_storage_KUnavailable_pop(keel_buffer_storage_KUnavailable *b);
#line 58 "keel/buffer.k"
static inline void keel_buffer_storage_KUnavailable_clear(keel_buffer_storage_KUnavailable *b);
#line 61 "keel/buffer.k"
static inline keel_outcome_storage_KUnavailable keel_buffer_storage_KUnavailable_at(keel_buffer_storage_KUnavailable *b, size_t i);
#line 69 "keel/buffer.k"
static inline keel_slice_storage_KUnavailable keel_buffer_storage_KUnavailable_as_slice(keel_buffer_storage_KUnavailable *b);
#line 73 "keel/buffer.k"
static inline keel_slice_storage_KUnavailable keel_buffer_storage_KUnavailable_as_slice2(keel_buffer_storage_KUnavailable *b, size_t a, size_t c);
#line 79 "keel/buffer.k"
static inline keel_slice_storage_KUnavailable keel_buffer_storage_KUnavailable_as_slice1(keel_buffer_storage_KUnavailable *b, keel_range r);
#line 82 "keel/buffer.k"
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_buffer_storage_KUnavailable_clone(keel_arena *a, keel_buffer_storage_KUnavailable *b);
#line 92 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_storage_KUnavailable_begin(keel_buffer_storage_KUnavailable *b);
static inline bool   keel_buffer_storage_KUnavailable_has_next(keel_buffer_storage_KUnavailable *b, keel_buffer_cursor *c);
static inline storage_KUnavailable     *keel_buffer_storage_KUnavailable_next(keel_buffer_storage_KUnavailable *b, keel_buffer_cursor *c);
#line 98 "keel/buffer.k"
static inline keel_slice_storage_KUnavailable keel_buffer_storage_KUnavailable_partition(keel_buffer_storage_KUnavailable *b, size_t k, size_t w);

#include "keel/keel_arena.h"
#include "keel/keel_outcome_keel_buffer_storage_KUnavailable.h"
#include "keel/keel_outcome_storage_KUnavailable.h"

#line 26 "keel/buffer.k"
static inline keel_buffer_storage_KUnavailable keel_buffer_storage_KUnavailable_from(storage_KUnavailable *p, size_t n) {
    return (keel_buffer_storage_KUnavailable){ p ? n : 0, 0, p };
}
#line 31 "keel/buffer.k"
static inline keel_buffer_storage_KUnavailable keel_buffer_storage_KUnavailable_of(storage_KUnavailable *p, size_t n) {
    return (keel_buffer_storage_KUnavailable){ p ? n : 0, p ? n : 0, p };
}
#line 35 "keel/buffer.k"
static inline size_t keel_buffer_storage_KUnavailable_length(keel_buffer_storage_KUnavailable *b) { return b->len; }
static inline size_t keel_buffer_storage_KUnavailable_capacity(keel_buffer_storage_KUnavailable *b) { return b->cap; }
static inline storage_KUnavailable      keel_buffer_storage_KUnavailable_get(keel_buffer_storage_KUnavailable *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return b->ptr[i]; }
static inline void   keel_buffer_storage_KUnavailable_set(keel_buffer_storage_KUnavailable *b, size_t i, storage_KUnavailable v) { KEEL_CHECK(i < b->len, "set-out-of-length"); b->ptr[i] = v; }
static inline storage_KUnavailable     *keel_buffer_storage_KUnavailable_ptr(keel_buffer_storage_KUnavailable *b) { return b->ptr; }
static inline storage_KUnavailable     *keel_buffer_storage_KUnavailable_ptr1(keel_buffer_storage_KUnavailable *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return &b->ptr[i]; }
#line 42 "keel/buffer.k"
static inline storage_KUnavailable *keel_buffer_storage_KUnavailable_push(keel_buffer_storage_KUnavailable *b) {
    if (b->len == b->cap) return NULL;
    return &b->ptr[b->len++];
}
#line 47 "keel/buffer.k"
static inline storage_KUnavailable *keel_buffer_storage_KUnavailable_push1(keel_buffer_storage_KUnavailable *b, storage_KUnavailable v) {
    if (b->len == b->cap) return NULL;
    b->ptr[b->len] = v;
    return &b->ptr[b->len++];
}
#line 53 "keel/buffer.k"
static inline storage_KUnavailable *keel_buffer_storage_KUnavailable_pop(keel_buffer_storage_KUnavailable *b) {
    if (b->len == 0) return NULL;
    return &b->ptr[--b->len];
}
#line 58 "keel/buffer.k"
static inline void keel_buffer_storage_KUnavailable_clear(keel_buffer_storage_KUnavailable *b) { b->len = 0; }
#line 61 "keel/buffer.k"
static inline keel_outcome_storage_KUnavailable keel_buffer_storage_KUnavailable_at(keel_buffer_storage_KUnavailable *b, size_t i) {
    keel_outcome_storage_KUnavailable r = {0};
    return i < b->len ? keel_outcome_storage_KUnavailable_win1(&r, b->ptr[i]) : keel_outcome_storage_KUnavailable_none(&r);
}
#line 69 "keel/buffer.k"
static inline keel_slice_storage_KUnavailable keel_buffer_storage_KUnavailable_as_slice(keel_buffer_storage_KUnavailable *b) {
    return (keel_slice_storage_KUnavailable){ b->len, b->ptr };
}
#line 73 "keel/buffer.k"
static inline keel_slice_storage_KUnavailable keel_buffer_storage_KUnavailable_as_slice2(keel_buffer_storage_KUnavailable *b, size_t a, size_t c) {
#line 73 "keel/buffer.k"
    KEEL_CHECK(a <= c && c <= keel_buffer_storage_KUnavailable_length(b), "range-index-out-of-bounds");
    if (c > b->len) c = b->len; if (a > c) a = c;
    return (keel_slice_storage_KUnavailable){ c - a, b->ptr + a };
}
#line 79 "keel/buffer.k"
static inline keel_slice_storage_KUnavailable keel_buffer_storage_KUnavailable_as_slice1(keel_buffer_storage_KUnavailable *b, keel_range r) { return keel_buffer_storage_KUnavailable_as_slice2(b, r.first, r.limit); }
#line 82 "keel/buffer.k"
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_buffer_storage_KUnavailable_clone(keel_arena *a, keel_buffer_storage_KUnavailable *b) {
    keel_outcome_keel_buffer_storage_KUnavailable r = {0};
    storage_KUnavailable *data = (storage_KUnavailable *)keel_arena_alloc2(a, sizeof(storage_KUnavailable), _Alignof(storage_KUnavailable), b->cap);
    if (!data) return keel_outcome_keel_buffer_storage_KUnavailable_none(&r);
    if (b->len > 0) memcpy((void *)data, b->ptr, b->len * sizeof(storage_KUnavailable));
    return keel_outcome_keel_buffer_storage_KUnavailable_win1(&r, (keel_buffer_storage_KUnavailable){ b->cap, b->len, data });
}
#line 92 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_storage_KUnavailable_begin(keel_buffer_storage_KUnavailable *b) { (void)b; return (keel_buffer_cursor){0}; }
static inline bool   keel_buffer_storage_KUnavailable_has_next(keel_buffer_storage_KUnavailable *b, keel_buffer_cursor *c) { return c->i < b->len; }
static inline storage_KUnavailable     *keel_buffer_storage_KUnavailable_next(keel_buffer_storage_KUnavailable *b, keel_buffer_cursor *c) { return &b->ptr[c->i++]; }
#line 98 "keel/buffer.k"
static inline keel_slice_storage_KUnavailable keel_buffer_storage_KUnavailable_partition(keel_buffer_storage_KUnavailable *b, size_t k, size_t w) {
    if (k == 0) return (keel_slice_storage_KUnavailable){0, b->ptr};
    size_t step = b->len / k + (b->len % k ? 1 : 0);
    size_t lo = w * step;
    if (lo >= b->len) return (keel_slice_storage_KUnavailable){0, b->ptr};
    size_t hi = lo + step;
    if (hi > b->len) hi = b->len;
    return (keel_slice_storage_KUnavailable){ hi - lo, b->ptr + lo };
}

#endif /* KEEL_KEEL_BUFFER_STORAGE_KUNAVAILABLE_H */
