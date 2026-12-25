/* keel/keel_outcome_keel_buffer_storage_KInstanceUse.h — generated from keel/outcome.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KINSTANCEUSE_H
#define KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KINSTANCEUSE_H

#include "keel/keel_outcome_keel_buffer_storage_KInstanceUse.type.h"
#include "keel/keel_outcome.type.h"

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KInstanceUse_failed(keel_outcome_keel_buffer_storage_KInstanceUse e);
static inline bool keel_outcome_keel_buffer_storage_KInstanceUse_ok    (keel_outcome_keel_buffer_storage_KInstanceUse e);
static inline i32  keel_outcome_keel_buffer_storage_KInstanceUse_code  (keel_outcome_keel_buffer_storage_KInstanceUse e);
static inline keel_buffer_storage_KInstanceUse    keel_outcome_keel_buffer_storage_KInstanceUse_value (keel_outcome_keel_buffer_storage_KInstanceUse e);
static inline void keel_outcome_keel_buffer_storage_KInstanceUse_value1 (keel_outcome_keel_buffer_storage_KInstanceUse *r, keel_buffer_storage_KInstanceUse v);
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KInstanceUse keel_outcome_keel_buffer_storage_KInstanceUse_win (keel_outcome_keel_buffer_storage_KInstanceUse *r);
static inline keel_outcome_keel_buffer_storage_KInstanceUse keel_outcome_keel_buffer_storage_KInstanceUse_win1 (keel_outcome_keel_buffer_storage_KInstanceUse *r, keel_buffer_storage_KInstanceUse v);
static inline keel_outcome_keel_buffer_storage_KInstanceUse keel_outcome_keel_buffer_storage_KInstanceUse_fail(keel_outcome_keel_buffer_storage_KInstanceUse *r, i32 c);
static inline keel_outcome_keel_buffer_storage_KInstanceUse keel_outcome_keel_buffer_storage_KInstanceUse_none(keel_outcome_keel_buffer_storage_KInstanceUse *r);

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KInstanceUse_failed(keel_outcome_keel_buffer_storage_KInstanceUse e) { return e.code != keel_outcome_OK; }
static inline bool keel_outcome_keel_buffer_storage_KInstanceUse_ok    (keel_outcome_keel_buffer_storage_KInstanceUse e) { return e.code == keel_outcome_OK; }
static inline i32  keel_outcome_keel_buffer_storage_KInstanceUse_code  (keel_outcome_keel_buffer_storage_KInstanceUse e) { return e.code; }
static inline keel_buffer_storage_KInstanceUse    keel_outcome_keel_buffer_storage_KInstanceUse_value (keel_outcome_keel_buffer_storage_KInstanceUse e) { return e.value; }
static inline void keel_outcome_keel_buffer_storage_KInstanceUse_value1 (keel_outcome_keel_buffer_storage_KInstanceUse *r, keel_buffer_storage_KInstanceUse v) { r->value = v; }
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KInstanceUse keel_outcome_keel_buffer_storage_KInstanceUse_win (keel_outcome_keel_buffer_storage_KInstanceUse *r)         { r->code = keel_outcome_OK; return *r; }
static inline keel_outcome_keel_buffer_storage_KInstanceUse keel_outcome_keel_buffer_storage_KInstanceUse_win1 (keel_outcome_keel_buffer_storage_KInstanceUse *r, keel_buffer_storage_KInstanceUse v)    { r->code = keel_outcome_OK; r->value = v; return *r; }
static inline keel_outcome_keel_buffer_storage_KInstanceUse keel_outcome_keel_buffer_storage_KInstanceUse_fail(keel_outcome_keel_buffer_storage_KInstanceUse *r, i32 c)  { r->code = c; return *r; }
static inline keel_outcome_keel_buffer_storage_KInstanceUse keel_outcome_keel_buffer_storage_KInstanceUse_none(keel_outcome_keel_buffer_storage_KInstanceUse *r)         { r->code = keel_outcome_NONE; return *r; }

#endif /* KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KINSTANCEUSE_H */
