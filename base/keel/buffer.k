/*
 * DESC: keel buffer — variable-length sequence (spec §5.3, backend §5.2, §5.11, §5.13)
 * AUTHOR: andre cavalcante
 * DATE: Sep, 2026
 * LICENSE: GPL v3 + Keel Base Library Exception — see /LICENSE.md
 */

module keel.buffer type T;

import keel.slice   as slice;
import keel.outcome as outcome types;
import keel.range   as range   types;
import keel.arena   as arena   types;

#include <string.h>

// `byref` rejects by-value parameters and diagnoses copies between
// instances (spec §4.3) — the opposite of `slice`.
pub modifier buffer byref { size_t cap, len; T *ptr; }

// a declaration that mentions neither `T` nor `buffer`: emitted once for the
// module, not per instance (backend §5.11) — `keel_buffer_cursor`.
pub typedef struct { size_t i; } cursor;

// raw pointer — starts empty (spec §5.3 §4).
pub inline buffer from(T *p, size_t n) {
    return (buffer){ p ? n : 0, 0, p };
}

// `buffer.of(v)`: over an `array` — starts full, `len == cap`.
pub inline buffer of(T *p, size_t n) {
    return (buffer){ p ? n : 0, p ? n : 0, p };
}

// a verb that only reads takes `const buffer *`. The `const` is of the
// descriptor, not of the elements: `ptr` and `next` still give a `T *`, as in
// `slice`. Elements that must not be written are a `slice const T`.
pub inline size_t length(const buffer *b) { return b->len; }
pub inline size_t capacity(const buffer *b) { return b->cap; }
pub inline T      get(const buffer *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return b->ptr[i]; }
pub inline void   set(buffer *b, size_t i, T v) { KEEL_CHECK(i < b->len, "set-out-of-length"); b->ptr[i] = v; }
pub inline T     *ptr(const buffer *b) { return b->ptr; }
pub inline T     *ptr(const buffer *b, size_t i) { KEEL_CHECK(i < b->len, "index-out-of-length"); return &b->ptr[i]; }

pub inline child T *push(parent buffer *b) {
    if (b->len == b->cap) return NULL;
    return &b->ptr[b->len++];
}

pub inline child T *push(parent buffer *b, T v) {
    if (b->len == b->cap) return NULL;
    b->ptr[b->len] = v;
    return &b->ptr[b->len++];
}

pub inline child T *pop(parent buffer *b) {
    if (b->len == 0) return NULL;
    return &b->ptr[--b->len];
}

pub inline void clear(buffer *b) { b->len = 0; }

// the only accessor checked in release (spec §5.3, backend §5.13).
pub inline outcome T at(const buffer *b, size_t i) {
    outcome T r = {0};
    return i < b->len ? outcome.win(r, b->ptr[i]) : outcome.none(r);
}

// slicing is a buffer verb, not a slice verb: the memory side knows the
// view side, never the reverse (rationale, "Memória e visão"), which is
// what keeps the import graph acyclic.
pub inline slice.slice as_slice(const buffer *b) {
    return (slice.slice){ b->len, b->ptr };
}

pub inline slice.slice as_slice(const buffer *b, size_t a, size_t c) {
    if (c > b->len) c = b->len; if (a > c) a = c;
    return (slice.slice){ c - a, b->ptr + a };
}

// `x[r]`-style view by a `range`: `slice.of(b, r)` over a buffer (spec §5.3).
pub inline slice.slice as_slice(const buffer *b, range r) { return as_slice(b, r.first, r.limit); }

// allocates in `a`, copies the source's length (spec §5.3); the arena's memory is never const.
pub inline child outcome buffer clone(parent arena *a, const buffer *b) {
    outcome buffer r = {0};
    T *data = arena.alloc(a, T, b->cap);
    if (!data) return outcome.none(r);
    if (b->len > 0) memcpy((void *)data, b->ptr, b->len * sizeof(T));
    return outcome.win(r, (buffer){ b->cap, b->len, data });
}

// cursor: `walk` asks for `begin`, `has_next` and `next`; `next` returns the
// element's address, so the binder is by pointer (spec §5.3).
pub inline cursor begin(const buffer *b) { (void)b; return (cursor){0}; }
pub inline bool   has_next(const buffer *b, cursor *c) { return c->i < b->len; }
pub inline T     *next(const buffer *b, cursor *c) { return &b->ptr[c->i++]; }

// `k` disjoint parts covering the container; the high-index one may come
// out empty. The product is `slice T` (spec §4.8, backend §5.11).
pub inline slice.slice partition(const buffer *b, size_t k, size_t w) {
    if (k == 0) return (slice.slice){0, b->ptr};
    size_t step = b->len / k + (b->len % k ? 1 : 0);
    size_t lo = w * step;
    if (lo >= b->len) return (slice.slice){0, b->ptr};
    size_t hi = lo + step;
    if (hi > b->len) hi = b->len;
    return (slice.slice){ hi - lo, b->ptr + lo };
}
