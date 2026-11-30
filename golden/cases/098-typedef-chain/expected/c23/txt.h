/* txt.h — generated from txt.k by cgen, C23 profile. */
#ifndef TXT_H
#define TXT_H

#include "txt.type.h"

#line 7 "txt.k"
static inline txt_cursor txt_begin(txt_text t);
#line 11 "txt.k"
static inline bool txt_has_next(txt_text t, txt_cursor *c);
#line 15 "txt.k"
[[nodiscard]] static inline const char *txt_next(txt_text t, txt_cursor *c);
#line 19 "txt.k"
static inline size_t txt_length(txt_text t);
#line 23 "txt.k"
static inline char txt_get(txt_text t, size_t i);

#include "keel/keel_slice_const_char.h"

#line 7 "txt.k"
static inline txt_cursor txt_begin(txt_text t) {
    keel_slice_const_char base = t;
    return keel_slice_const_char_begin(base);
}
static inline bool txt_has_next(txt_text t, txt_cursor *c) {
    keel_slice_const_char base = t;
    return keel_slice_const_char_has_next(base, c);
}
[[nodiscard]] static inline const char *txt_next(txt_text t, txt_cursor *c) {
    keel_slice_const_char base = t;
    return keel_slice_const_char_next(base, c);
}
static inline size_t txt_length(txt_text t) {
    keel_slice_const_char base = t;
    return keel_slice_const_char_length(base);
}
static inline char txt_get(txt_text t, size_t i) {
    keel_slice_const_char base = t;
    return keel_slice_const_char_get(base, i);
}

#endif /* TXT_H */
