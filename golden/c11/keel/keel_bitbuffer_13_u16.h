/* keel/keel_bitbuffer_13_u16.h — generated from keel/bitbuffer.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_BITBUFFER_13_U16_H
#define KEEL_KEEL_BITBUFFER_13_U16_H

#include "keel/keel_bitbuffer_13_u16.type.h"
#include "keel/keel_bitslice_13_u16.type.h"
#include "keel/keel_outcome_u16.type.h"
#include "keel/keel_outcome_keel_bitbuffer_13_u16.type.h"
#include "keel/keel_range.type.h"

typedef struct keel_arena keel_arena;
#line 30 "keel/bitbuffer.k"
static inline keel_bitbuffer_13_u16 keel_bitbuffer_13_u16_make(keel_arena *a, size_t cap);
#line 38 "keel/bitbuffer.k"
static inline keel_bitbuffer_13_u16 keel_bitbuffer_13_u16_from(u8 *p, size_t cap);
#line 43 "keel/bitbuffer.k"
static inline keel_bitbuffer_13_u16 keel_bitbuffer_13_u16_of(u8 *p, size_t n);
#line 47 "keel/bitbuffer.k"
static inline size_t keel_bitbuffer_13_u16_length(const keel_bitbuffer_13_u16 *b);
static inline size_t keel_bitbuffer_13_u16_capacity(const keel_bitbuffer_13_u16 *b);
static inline size_t keel_bitbuffer_13_u16_bytes(const keel_bitbuffer_13_u16 *b);
#line 51 "keel/bitbuffer.k"
static inline u16 keel_bitbuffer_13_u16_get(const keel_bitbuffer_13_u16 *b, size_t i);
#line 56 "keel/bitbuffer.k"
static inline void keel_bitbuffer_13_u16_set(keel_bitbuffer_13_u16 *b, size_t i, u16 v);
#line 62 "keel/bitbuffer.k"
static inline bool keel_bitbuffer_13_u16_push(keel_bitbuffer_13_u16 *b, u16 v);
#line 70 "keel/bitbuffer.k"
static inline keel_outcome_u16 keel_bitbuffer_13_u16_pop(keel_bitbuffer_13_u16 *b);
#line 77 "keel/bitbuffer.k"
static inline void keel_bitbuffer_13_u16_clear(keel_bitbuffer_13_u16 *b);
#line 80 "keel/bitbuffer.k"
static inline keel_outcome_u16 keel_bitbuffer_13_u16_at(const keel_bitbuffer_13_u16 *b, size_t i);
#line 86 "keel/bitbuffer.k"
static inline keel_bitslice_13_u16 keel_bitbuffer_13_u16_as_slice(const keel_bitbuffer_13_u16 *b);
#line 90 "keel/bitbuffer.k"
static inline keel_bitslice_13_u16 keel_bitbuffer_13_u16_as_slice2(const keel_bitbuffer_13_u16 *b, size_t a, size_t c);
#line 97 "keel/bitbuffer.k"
static inline keel_bitslice_13_u16 keel_bitbuffer_13_u16_as_slice1(const keel_bitbuffer_13_u16 *b, keel_range r);
#line 102 "keel/bitbuffer.k"
static inline keel_outcome_keel_bitbuffer_13_u16 keel_bitbuffer_13_u16_clone(keel_arena *a, const keel_bitbuffer_13_u16 *b);
#line 112 "keel/bitbuffer.k"
static inline keel_bitslice_13_u16 keel_bitbuffer_13_u16_partition(const keel_bitbuffer_13_u16 *b, size_t k, size_t w);

#include "keel/keel_arena.h"
#include "keel/keel_bits.h"
#include "keel/keel_bitslice_13_u16.h"
#include "keel/keel_outcome_keel_bitbuffer_13_u16.h"
#include "keel/keel_outcome_u16.h"

#line 30 "keel/bitbuffer.k"
static inline keel_bitbuffer_13_u16 keel_bitbuffer_13_u16_make(keel_arena *a, size_t cap) {
    keel_bitbuffer_13_u16 r = {0};
    u8 *data = (u8 *)keel_arena_alloc2(a, sizeof(u8), _Alignof(u8), keel_bits_bytes(cap, 13));
    if (data) { r.cap = cap; r.words = data; }
    return r;
}
#line 38 "keel/bitbuffer.k"
static inline keel_bitbuffer_13_u16 keel_bitbuffer_13_u16_from(u8 *p, size_t cap) {
    return (keel_bitbuffer_13_u16){ p ? cap : 0, 0, p };
}
#line 43 "keel/bitbuffer.k"
static inline keel_bitbuffer_13_u16 keel_bitbuffer_13_u16_of(u8 *p, size_t n) {
    return (keel_bitbuffer_13_u16){ p ? n : 0, p ? n : 0, p };
}
#line 47 "keel/bitbuffer.k"
static inline size_t keel_bitbuffer_13_u16_length(const keel_bitbuffer_13_u16 *b) { return b->len; }
static inline size_t keel_bitbuffer_13_u16_capacity(const keel_bitbuffer_13_u16 *b) { return b->cap; }
static inline size_t keel_bitbuffer_13_u16_bytes(const keel_bitbuffer_13_u16 *b) { return keel_bits_bytes(b->cap, 13); }
#line 51 "keel/bitbuffer.k"
static inline u16 keel_bitbuffer_13_u16_get(const keel_bitbuffer_13_u16 *b, size_t i) {
    KEEL_CHECK(i < b->len, "index-out-of-length");
    return (u16)keel_bits_read(b->words, i * 13, 13);
}
#line 56 "keel/bitbuffer.k"
static inline void keel_bitbuffer_13_u16_set(keel_bitbuffer_13_u16 *b, size_t i, u16 v) {
    KEEL_CHECK(i < b->len, "set-out-of-length");
    KEEL_CHECK(13 == 64 || ((u64)v >> (13 % 64)) == 0, "bit-value-out-of-width");
    keel_bits_write(b->words, i * 13, 13, (u64)v);
}
#line 62 "keel/bitbuffer.k"
static inline bool keel_bitbuffer_13_u16_push(keel_bitbuffer_13_u16 *b, u16 v) {
    if (b->len == b->cap) return false;
    KEEL_CHECK(13 == 64 || ((u64)v >> (13 % 64)) == 0, "bit-value-out-of-width");
    keel_bits_write(b->words, b->len * 13, 13, (u64)v);
    b->len++;
    return true;
}
#line 70 "keel/bitbuffer.k"
static inline keel_outcome_u16 keel_bitbuffer_13_u16_pop(keel_bitbuffer_13_u16 *b) {
    keel_outcome_u16 r = {0};
    if (b->len == 0) return keel_outcome_u16_none(&r);
    b->len--;
    return keel_outcome_u16_win1(&r, (u16)keel_bits_read(b->words, b->len * 13, 13));
}
#line 77 "keel/bitbuffer.k"
static inline void keel_bitbuffer_13_u16_clear(keel_bitbuffer_13_u16 *b) { b->len = 0; }
#line 80 "keel/bitbuffer.k"
static inline keel_outcome_u16 keel_bitbuffer_13_u16_at(const keel_bitbuffer_13_u16 *b, size_t i) {
    keel_outcome_u16 r = {0};
    return i < b->len ? keel_outcome_u16_win1(&r, (u16)keel_bits_read(b->words, i * 13, 13)) : keel_outcome_u16_none(&r);
}
#line 86 "keel/bitbuffer.k"
static inline keel_bitslice_13_u16 keel_bitbuffer_13_u16_as_slice(const keel_bitbuffer_13_u16 *b) {
    return (keel_bitslice_13_u16){ b->len, 0, b->words };
}
#line 90 "keel/bitbuffer.k"
static inline keel_bitslice_13_u16 keel_bitbuffer_13_u16_as_slice2(const keel_bitbuffer_13_u16 *b, size_t a, size_t c) {
#line 90 "keel/bitbuffer.k"
    KEEL_CHECK(a <= c && c <= keel_bitbuffer_13_u16_length(b), "range-index-out-of-bounds");
    if (c > b->len) c = b->len;
    if (a > c) a = c;
    size_t pos = a * 13;
    return (keel_bitslice_13_u16){ c - a, pos & 7, b->words + (pos >> 3) };
}
#line 97 "keel/bitbuffer.k"
static inline keel_bitslice_13_u16 keel_bitbuffer_13_u16_as_slice1(const keel_bitbuffer_13_u16 *b, keel_range r) {
    return keel_bitbuffer_13_u16_as_slice2(b, r.first, r.limit);
}
#line 102 "keel/bitbuffer.k"
static inline keel_outcome_keel_bitbuffer_13_u16 keel_bitbuffer_13_u16_clone(keel_arena *a, const keel_bitbuffer_13_u16 *b) {
    keel_outcome_keel_bitbuffer_13_u16 r = {0};
    u8 *data = (u8 *)keel_arena_alloc2(a, sizeof(u8), _Alignof(u8), keel_bits_bytes(b->cap, 13));
    if (!data) return keel_outcome_keel_bitbuffer_13_u16_none(&r);
    size_t n = keel_bits_bytes(b->len, 13);
    for (size_t i = 0; i < n; ++i) data[i] = b->words[i];
    return keel_outcome_keel_bitbuffer_13_u16_win1(&r, (keel_bitbuffer_13_u16){ b->cap, b->len, data });
}
#line 112 "keel/bitbuffer.k"
static inline keel_bitslice_13_u16 keel_bitbuffer_13_u16_partition(const keel_bitbuffer_13_u16 *b, size_t k, size_t w) {
    return keel_bitslice_13_u16_partition(keel_bitbuffer_13_u16_as_slice(b), k, w);
}

#endif /* KEEL_KEEL_BITBUFFER_13_U16_H */
