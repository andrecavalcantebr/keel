/* keel/keel_outcome_keel_buffer_storage_KUnavailable.h — generated from keel/outcome.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KUNAVAILABLE_H
#define KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KUNAVAILABLE_H

#include "keel/keel_outcome_keel_buffer_storage_KUnavailable.type.h"
#include "keel/keel_outcome.type.h"

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KUnavailable_failed(keel_outcome_keel_buffer_storage_KUnavailable e);
static inline bool keel_outcome_keel_buffer_storage_KUnavailable_ok    (keel_outcome_keel_buffer_storage_KUnavailable e);
static inline i32  keel_outcome_keel_buffer_storage_KUnavailable_code  (keel_outcome_keel_buffer_storage_KUnavailable e);
static inline keel_buffer_storage_KUnavailable    keel_outcome_keel_buffer_storage_KUnavailable_value (keel_outcome_keel_buffer_storage_KUnavailable e);
static inline void keel_outcome_keel_buffer_storage_KUnavailable_value1 (keel_outcome_keel_buffer_storage_KUnavailable *r, keel_buffer_storage_KUnavailable v);
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_outcome_keel_buffer_storage_KUnavailable_win (keel_outcome_keel_buffer_storage_KUnavailable *r);
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_outcome_keel_buffer_storage_KUnavailable_win1 (keel_outcome_keel_buffer_storage_KUnavailable *r, keel_buffer_storage_KUnavailable v);
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_outcome_keel_buffer_storage_KUnavailable_fail(keel_outcome_keel_buffer_storage_KUnavailable *r, i32 c);
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_outcome_keel_buffer_storage_KUnavailable_none(keel_outcome_keel_buffer_storage_KUnavailable *r);

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KUnavailable_failed(keel_outcome_keel_buffer_storage_KUnavailable e) { return e.code != keel_outcome_OK; }
static inline bool keel_outcome_keel_buffer_storage_KUnavailable_ok    (keel_outcome_keel_buffer_storage_KUnavailable e) { return e.code == keel_outcome_OK; }
static inline i32  keel_outcome_keel_buffer_storage_KUnavailable_code  (keel_outcome_keel_buffer_storage_KUnavailable e) { return e.code; }
static inline keel_buffer_storage_KUnavailable    keel_outcome_keel_buffer_storage_KUnavailable_value (keel_outcome_keel_buffer_storage_KUnavailable e) { return e.value; }
static inline void keel_outcome_keel_buffer_storage_KUnavailable_value1 (keel_outcome_keel_buffer_storage_KUnavailable *r, keel_buffer_storage_KUnavailable v) { r->value = v; }
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_outcome_keel_buffer_storage_KUnavailable_win (keel_outcome_keel_buffer_storage_KUnavailable *r)         { r->code = keel_outcome_OK; return *r; }
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_outcome_keel_buffer_storage_KUnavailable_win1 (keel_outcome_keel_buffer_storage_KUnavailable *r, keel_buffer_storage_KUnavailable v)    { r->code = keel_outcome_OK; r->value = v; return *r; }
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_outcome_keel_buffer_storage_KUnavailable_fail(keel_outcome_keel_buffer_storage_KUnavailable *r, i32 c)  { r->code = c; return *r; }
static inline keel_outcome_keel_buffer_storage_KUnavailable keel_outcome_keel_buffer_storage_KUnavailable_none(keel_outcome_keel_buffer_storage_KUnavailable *r)         { r->code = keel_outcome_NONE; return *r; }

#endif /* KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KUNAVAILABLE_H */
