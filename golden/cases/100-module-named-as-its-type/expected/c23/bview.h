/* bview.h — generated from bview.k by cgen, C23 profile. */
#ifndef BVIEW_H
#define BVIEW_H

#include "bview.type.h"

#line 6 "bview.k"
static inline size_t bview_length(bview b);
#line 10 "bview.k"
[[nodiscard]] static inline const char *bview_ptr(bview b, size_t i);
#line 14 "bview.k"
static inline bview bview_as_slice(bview b, size_t a, size_t z);

#include "keel/keel_slice_const_char.h"

#line 6 "bview.k"
static inline size_t bview_length(bview b) {
    keel_slice_const_char base = b;
    return keel_slice_const_char_length(base);
}
[[nodiscard]] static inline const char *bview_ptr(bview b, size_t i) {
    keel_slice_const_char base = b;
    return keel_slice_const_char_ptr1(base, i);
}
static inline bview bview_as_slice(bview b, size_t a, size_t z) {
#line 14 "bview.k"
    KEEL_CHECK(a <= z && z <= bview_length(b), "range-index-out-of-bounds");
    keel_slice_const_char base = b;
    return keel_slice_const_char_as_slice(base, a, z);
}

#endif /* BVIEW_H */
