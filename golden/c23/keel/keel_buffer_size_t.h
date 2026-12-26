/* keel/keel_buffer_size_t.h — generated from keel/buffer.k by cgen, C23 profile. */
#ifndef KEEL_KEEL_BUFFER_SIZE_T_H
#define KEEL_KEEL_BUFFER_SIZE_T_H

#include "keel/keel_buffer_size_t.type.h"
#include "keel/keel_buffer.type.h"
#include "keel/keel_slice_size_t.type.h"
#include "keel/keel_outcome_size_t.type.h"
#include "keel/keel_outcome_keel_buffer_size_t.type.h"
#include "keel/keel_range.type.h"

typedef struct keel_arena keel_arena;
#line 26 "keel/buffer.k"
static inline keel_buffer_size_t keel_buffer_size_t_from(size_t *p, size_t n);
#line 31 "keel/buffer.k"
static inline keel_buffer_size_t keel_buffer_size_t_of(size_t *p, size_t n);
#line 38 "keel/buffer.k"
static inline size_t keel_buffer_size_t_length(const keel_buffer_size_t *b);
static inline size_t keel_buffer_size_t_capacity(const keel_buffer_size_t *b);
static inline size_t      keel_buffer_size_t_get(const keel_buffer_size_t *b, size_t i);
static inline void   keel_buffer_size_t_set(keel_buffer_size_t *b, size_t i, size_t v);
static inline size_t     *keel_buffer_size_t_ptr(const keel_buffer_size_t *b);
static inline size_t     *keel_buffer_size_t_ptr1(const keel_buffer_size_t *b, size_t i);
#line 45 "keel/buffer.k"
[[nodiscard]] static inline size_t *keel_buffer_size_t_push(keel_buffer_size_t *b);
#line 50 "keel/buffer.k"
[[nodiscard]] static inline size_t *keel_buffer_size_t_push1(keel_buffer_size_t *b, size_t v);
#line 56 "keel/buffer.k"
[[nodiscard]] static inline size_t *keel_buffer_size_t_pop(keel_buffer_size_t *b);
#line 61 "keel/buffer.k"
static inline void keel_buffer_size_t_clear(keel_buffer_size_t *b);
#line 64 "keel/buffer.k"
static inline keel_outcome_size_t keel_buffer_size_t_at(const keel_buffer_size_t *b, size_t i);
#line 72 "keel/buffer.k"
static inline keel_slice_size_t keel_buffer_size_t_as_slice(const keel_buffer_size_t *b);
#line 76 "keel/buffer.k"
static inline keel_slice_size_t keel_buffer_size_t_as_slice2(const keel_buffer_size_t *b, size_t a, size_t c);
#line 82 "keel/buffer.k"
static inline keel_slice_size_t keel_buffer_size_t_as_slice1(const keel_buffer_size_t *b, keel_range r);
#line 85 "keel/buffer.k"
static inline keel_outcome_keel_buffer_size_t keel_buffer_size_t_clone(keel_arena *a, const keel_buffer_size_t *b);
#line 95 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_size_t_begin(const keel_buffer_size_t *b);
static inline bool   keel_buffer_size_t_has_next(const keel_buffer_size_t *b, keel_buffer_cursor *c);
static inline size_t     *keel_buffer_size_t_next(const keel_buffer_size_t *b, keel_buffer_cursor *c);
#line 101 "keel/buffer.k"
static inline keel_slice_size_t keel_buffer_size_t_partition(const keel_buffer_size_t *b, size_t k, size_t w);

#include "keel/keel_arena.h"
#include "keel/keel_outcome_keel_buffer_size_t.h"
#include "keel/keel_outcome_size_t.h"

#line 26 "keel/buffer.k"
static inline keel_buffer_size_t keel_buffer_size_t_from(size_t *p, size_t n) {
    return (keel_buffer_size_t){ p ? n : 0, 0, p };
}
#line 31 "keel/buffer.k"
static inline keel_buffer_size_t keel_buffer_size_t_of(size_t *p, size_t n) {
    return (keel_buffer_size_t){ p ? n : 0, p ? n : 0, p };
}
#line 38 "keel/buffer.k"
static inline size_t keel_buffer_size_t_length(const keel_buffer_size_t *b) { return b->len; }
static inline size_t keel_buffer_size_t_capacity(const keel_buffer_size_t *b) { return b->cap; }
static inline size_t      keel_buffer_size_t_get(const keel_buffer_size_t *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return b->ptr[i]; }
static inline void   keel_buffer_size_t_set(keel_buffer_size_t *b, size_t i, size_t v) { KEEL_CHECK(i < b->len, "set-out-of-length"); b->ptr[i] = v; }
static inline size_t     *keel_buffer_size_t_ptr(const keel_buffer_size_t *b) { return b->ptr; }
static inline size_t     *keel_buffer_size_t_ptr1(const keel_buffer_size_t *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return &b->ptr[i]; }
#line 45 "keel/buffer.k"
[[nodiscard]] static inline size_t *keel_buffer_size_t_push(keel_buffer_size_t *b) {
    if (b->len == b->cap) return NULL;
    return &b->ptr[b->len++];
}
#line 50 "keel/buffer.k"
[[nodiscard]] static inline size_t *keel_buffer_size_t_push1(keel_buffer_size_t *b, size_t v) {
    if (b->len == b->cap) return NULL;
    b->ptr[b->len] = v;
    return &b->ptr[b->len++];
}
#line 56 "keel/buffer.k"
[[nodiscard]] static inline size_t *keel_buffer_size_t_pop(keel_buffer_size_t *b) {
    if (b->len == 0) return NULL;
    return &b->ptr[--b->len];
}
#line 61 "keel/buffer.k"
static inline void keel_buffer_size_t_clear(keel_buffer_size_t *b) { b->len = 0; }
#line 64 "keel/buffer.k"
static inline keel_outcome_size_t keel_buffer_size_t_at(const keel_buffer_size_t *b, size_t i) {
    keel_outcome_size_t r = {0};
    return i < b->len ? keel_outcome_size_t_win1(&r, b->ptr[i]) : keel_outcome_size_t_none(&r);
}
#line 72 "keel/buffer.k"
static inline keel_slice_size_t keel_buffer_size_t_as_slice(const keel_buffer_size_t *b) {
    return (keel_slice_size_t){ b->len, b->ptr };
}
#line 76 "keel/buffer.k"
static inline keel_slice_size_t keel_buffer_size_t_as_slice2(const keel_buffer_size_t *b, size_t a, size_t c) {
#line 76 "keel/buffer.k"
    KEEL_CHECK(a <= c && c <= keel_buffer_size_t_length(b), "range-index-out-of-bounds");
    if (c > b->len) c = b->len; if (a > c) a = c;
    return (keel_slice_size_t){ c - a, b->ptr + a };
}
#line 82 "keel/buffer.k"
static inline keel_slice_size_t keel_buffer_size_t_as_slice1(const keel_buffer_size_t *b, keel_range r) { return keel_buffer_size_t_as_slice2(b, r.first, r.limit); }
#line 85 "keel/buffer.k"
static inline keel_outcome_keel_buffer_size_t keel_buffer_size_t_clone(keel_arena *a, const keel_buffer_size_t *b) {
    keel_outcome_keel_buffer_size_t r = {0};
    size_t *data = (size_t *)keel_arena_alloc2(a, sizeof(size_t), alignof(size_t), b->cap);
    if (!data) return keel_outcome_keel_buffer_size_t_none(&r);
    if (b->len > 0) memcpy((void *)data, b->ptr, b->len * sizeof(size_t));
    return keel_outcome_keel_buffer_size_t_win1(&r, (keel_buffer_size_t){ b->cap, b->len, data });
}
#line 95 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_size_t_begin(const keel_buffer_size_t *b) { (void)b; return (keel_buffer_cursor){0}; }
static inline bool   keel_buffer_size_t_has_next(const keel_buffer_size_t *b, keel_buffer_cursor *c) { return c->i < b->len; }
static inline size_t     *keel_buffer_size_t_next(const keel_buffer_size_t *b, keel_buffer_cursor *c) { return &b->ptr[c->i++]; }
#line 101 "keel/buffer.k"
static inline keel_slice_size_t keel_buffer_size_t_partition(const keel_buffer_size_t *b, size_t k, size_t w) {
    if (k == 0) return (keel_slice_size_t){0, b->ptr};
    size_t step = b->len / k + (b->len % k ? 1 : 0);
    size_t lo = w * step;
    if (lo >= b->len) return (keel_slice_size_t){0, b->ptr};
    size_t hi = lo + step;
    if (hi > b->len) hi = b->len;
    return (keel_slice_size_t){ hi - lo, b->ptr + lo };
}

#endif /* KEEL_KEEL_BUFFER_SIZE_T_H */
