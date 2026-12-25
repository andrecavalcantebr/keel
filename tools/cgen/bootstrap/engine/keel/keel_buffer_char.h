/* keel/keel_buffer_char.h — generated from keel/buffer.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_BUFFER_CHAR_H
#define KEEL_KEEL_BUFFER_CHAR_H

#include "keel/keel_buffer_char.type.h"
#include "keel/keel_buffer.type.h"
#include "keel/keel_slice_char.type.h"
#include "keel/keel_outcome_char.type.h"
#include "keel/keel_outcome_keel_buffer_char.type.h"
#include "keel/keel_range.type.h"

typedef struct keel_arena keel_arena;
#line 26 "keel/buffer.k"
static inline keel_buffer_char keel_buffer_char_from(char *p, size_t n);
#line 31 "keel/buffer.k"
static inline keel_buffer_char keel_buffer_char_of(char *p, size_t n);
#line 35 "keel/buffer.k"
static inline size_t keel_buffer_char_length(keel_buffer_char *b);
static inline size_t keel_buffer_char_capacity(keel_buffer_char *b);
static inline char      keel_buffer_char_get(keel_buffer_char *b, size_t i);
static inline void   keel_buffer_char_set(keel_buffer_char *b, size_t i, char v);
static inline char     *keel_buffer_char_ptr(keel_buffer_char *b);
static inline char     *keel_buffer_char_ptr1(keel_buffer_char *b, size_t i);
#line 42 "keel/buffer.k"
static inline char *keel_buffer_char_push(keel_buffer_char *b);
#line 47 "keel/buffer.k"
static inline char *keel_buffer_char_push1(keel_buffer_char *b, char v);
#line 53 "keel/buffer.k"
static inline char *keel_buffer_char_pop(keel_buffer_char *b);
#line 58 "keel/buffer.k"
static inline void keel_buffer_char_clear(keel_buffer_char *b);
#line 61 "keel/buffer.k"
static inline keel_outcome_char keel_buffer_char_at(keel_buffer_char *b, size_t i);
#line 69 "keel/buffer.k"
static inline keel_slice_char keel_buffer_char_as_slice(keel_buffer_char *b);
#line 73 "keel/buffer.k"
static inline keel_slice_char keel_buffer_char_as_slice2(keel_buffer_char *b, size_t a, size_t c);
#line 79 "keel/buffer.k"
static inline keel_slice_char keel_buffer_char_as_slice1(keel_buffer_char *b, keel_range r);
#line 82 "keel/buffer.k"
static inline keel_outcome_keel_buffer_char keel_buffer_char_clone(keel_arena *a, keel_buffer_char *b);
#line 92 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_char_begin(keel_buffer_char *b);
static inline bool   keel_buffer_char_has_next(keel_buffer_char *b, keel_buffer_cursor *c);
static inline char     *keel_buffer_char_next(keel_buffer_char *b, keel_buffer_cursor *c);
#line 98 "keel/buffer.k"
static inline keel_slice_char keel_buffer_char_partition(keel_buffer_char *b, size_t k, size_t w);

#include "keel/keel_arena.h"
#include "keel/keel_outcome_char.h"
#include "keel/keel_outcome_keel_buffer_char.h"

#line 26 "keel/buffer.k"
static inline keel_buffer_char keel_buffer_char_from(char *p, size_t n) {
    return (keel_buffer_char){ p ? n : 0, 0, p };
}
#line 31 "keel/buffer.k"
static inline keel_buffer_char keel_buffer_char_of(char *p, size_t n) {
    return (keel_buffer_char){ p ? n : 0, p ? n : 0, p };
}
#line 35 "keel/buffer.k"
static inline size_t keel_buffer_char_length(keel_buffer_char *b) { return b->len; }
static inline size_t keel_buffer_char_capacity(keel_buffer_char *b) { return b->cap; }
static inline char      keel_buffer_char_get(keel_buffer_char *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return b->ptr[i]; }
static inline void   keel_buffer_char_set(keel_buffer_char *b, size_t i, char v) { KEEL_CHECK(i < b->len, "set-out-of-length"); b->ptr[i] = v; }
static inline char     *keel_buffer_char_ptr(keel_buffer_char *b) { return b->ptr; }
static inline char     *keel_buffer_char_ptr1(keel_buffer_char *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return &b->ptr[i]; }
#line 42 "keel/buffer.k"
static inline char *keel_buffer_char_push(keel_buffer_char *b) {
    if (b->len == b->cap) return NULL;
    return &b->ptr[b->len++];
}
#line 47 "keel/buffer.k"
static inline char *keel_buffer_char_push1(keel_buffer_char *b, char v) {
    if (b->len == b->cap) return NULL;
    b->ptr[b->len] = v;
    return &b->ptr[b->len++];
}
#line 53 "keel/buffer.k"
static inline char *keel_buffer_char_pop(keel_buffer_char *b) {
    if (b->len == 0) return NULL;
    return &b->ptr[--b->len];
}
#line 58 "keel/buffer.k"
static inline void keel_buffer_char_clear(keel_buffer_char *b) { b->len = 0; }
#line 61 "keel/buffer.k"
static inline keel_outcome_char keel_buffer_char_at(keel_buffer_char *b, size_t i) {
    keel_outcome_char r = {0};
    return i < b->len ? keel_outcome_char_win1(&r, b->ptr[i]) : keel_outcome_char_none(&r);
}
#line 69 "keel/buffer.k"
static inline keel_slice_char keel_buffer_char_as_slice(keel_buffer_char *b) {
    return (keel_slice_char){ b->len, b->ptr };
}
#line 73 "keel/buffer.k"
static inline keel_slice_char keel_buffer_char_as_slice2(keel_buffer_char *b, size_t a, size_t c) {
#line 73 "keel/buffer.k"
    KEEL_CHECK(a <= c && c <= keel_buffer_char_length(b), "range-index-out-of-bounds");
    if (c > b->len) c = b->len; if (a > c) a = c;
    return (keel_slice_char){ c - a, b->ptr + a };
}
#line 79 "keel/buffer.k"
static inline keel_slice_char keel_buffer_char_as_slice1(keel_buffer_char *b, keel_range r) { return keel_buffer_char_as_slice2(b, r.first, r.limit); }
#line 82 "keel/buffer.k"
static inline keel_outcome_keel_buffer_char keel_buffer_char_clone(keel_arena *a, keel_buffer_char *b) {
    keel_outcome_keel_buffer_char r = {0};
    char *data = (char *)keel_arena_alloc2(a, sizeof(char), _Alignof(char), b->cap);
    if (!data) return keel_outcome_keel_buffer_char_none(&r);
    if (b->len > 0) memcpy((void *)data, b->ptr, b->len * sizeof(char));
    return keel_outcome_keel_buffer_char_win1(&r, (keel_buffer_char){ b->cap, b->len, data });
}
#line 92 "keel/buffer.k"
static inline keel_buffer_cursor keel_buffer_char_begin(keel_buffer_char *b) { (void)b; return (keel_buffer_cursor){0}; }
static inline bool   keel_buffer_char_has_next(keel_buffer_char *b, keel_buffer_cursor *c) { return c->i < b->len; }
static inline char     *keel_buffer_char_next(keel_buffer_char *b, keel_buffer_cursor *c) { return &b->ptr[c->i++]; }
#line 98 "keel/buffer.k"
static inline keel_slice_char keel_buffer_char_partition(keel_buffer_char *b, size_t k, size_t w) {
    if (k == 0) return (keel_slice_char){0, b->ptr};
    size_t step = b->len / k + (b->len % k ? 1 : 0);
    size_t lo = w * step;
    if (lo >= b->len) return (keel_slice_char){0, b->ptr};
    size_t hi = lo + step;
    if (hi > b->len) hi = b->len;
    return (keel_slice_char){ hi - lo, b->ptr + lo };
}

#endif /* KEEL_KEEL_BUFFER_CHAR_H */
