/* bits.h — generated from bits.k by cgen, C23 profile. */
#ifndef BITS_H
#define BITS_H

#include "bits.type.h"

#line 6 "bits.k"
static inline size_t bits_length(bits_bitview b);
#line 10 "bits.k"
[[nodiscard]] static inline const char *bits_ptr(bits_bitview b, size_t i);
#line 14 "bits.k"
static inline bits_bitview bits_as_slice(bits_bitview b, size_t a, size_t z);

#include "keel/keel_slice_const_char.h"

#line 6 "bits.k"
static inline size_t bits_length(bits_bitview b) {
    keel_slice_const_char base = b;
    return keel_slice_const_char_length(base);
}
[[nodiscard]] static inline const char *bits_ptr(bits_bitview b, size_t i) {
    keel_slice_const_char base = b;
    return keel_slice_const_char_ptr1(base, i);
}
static inline bits_bitview bits_as_slice(bits_bitview b, size_t a, size_t z) {
#line 14 "bits.k"
    KEEL_CHECK(a <= z && z <= bits_length(b), "range-index-out-of-bounds");
    keel_slice_const_char base = b;
    return keel_slice_const_char_as_slice(base, a, z);
}

#endif /* BITS_H */
