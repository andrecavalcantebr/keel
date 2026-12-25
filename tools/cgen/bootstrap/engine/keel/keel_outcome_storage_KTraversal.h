/* keel/keel_outcome_storage_KTraversal.h — generated from keel/outcome.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_OUTCOME_STORAGE_KTRAVERSAL_H
#define KEEL_KEEL_OUTCOME_STORAGE_KTRAVERSAL_H

#include "keel/keel_outcome_storage_KTraversal.type.h"
#include "keel/keel_outcome.type.h"
#include "storage.type.h"

#line 21 "keel/outcome.k"
static inline bool keel_outcome_storage_KTraversal_failed(keel_outcome_storage_KTraversal e);
static inline bool keel_outcome_storage_KTraversal_ok    (keel_outcome_storage_KTraversal e);
static inline i32  keel_outcome_storage_KTraversal_code  (keel_outcome_storage_KTraversal e);
static inline storage_KTraversal    keel_outcome_storage_KTraversal_value (keel_outcome_storage_KTraversal e);
static inline void keel_outcome_storage_KTraversal_value1 (keel_outcome_storage_KTraversal *r, storage_KTraversal v);
#line 29 "keel/outcome.k"
static inline keel_outcome_storage_KTraversal keel_outcome_storage_KTraversal_win (keel_outcome_storage_KTraversal *r);
static inline keel_outcome_storage_KTraversal keel_outcome_storage_KTraversal_win1 (keel_outcome_storage_KTraversal *r, storage_KTraversal v);
static inline keel_outcome_storage_KTraversal keel_outcome_storage_KTraversal_fail(keel_outcome_storage_KTraversal *r, i32 c);
static inline keel_outcome_storage_KTraversal keel_outcome_storage_KTraversal_none(keel_outcome_storage_KTraversal *r);

#line 21 "keel/outcome.k"
static inline bool keel_outcome_storage_KTraversal_failed(keel_outcome_storage_KTraversal e) { return e.code != keel_outcome_OK; }
static inline bool keel_outcome_storage_KTraversal_ok    (keel_outcome_storage_KTraversal e) { return e.code == keel_outcome_OK; }
static inline i32  keel_outcome_storage_KTraversal_code  (keel_outcome_storage_KTraversal e) { return e.code; }
static inline storage_KTraversal    keel_outcome_storage_KTraversal_value (keel_outcome_storage_KTraversal e) { return e.value; }
static inline void keel_outcome_storage_KTraversal_value1 (keel_outcome_storage_KTraversal *r, storage_KTraversal v) { r->value = v; }
#line 29 "keel/outcome.k"
static inline keel_outcome_storage_KTraversal keel_outcome_storage_KTraversal_win (keel_outcome_storage_KTraversal *r)         { r->code = keel_outcome_OK; return *r; }
static inline keel_outcome_storage_KTraversal keel_outcome_storage_KTraversal_win1 (keel_outcome_storage_KTraversal *r, storage_KTraversal v)    { r->code = keel_outcome_OK; r->value = v; return *r; }
static inline keel_outcome_storage_KTraversal keel_outcome_storage_KTraversal_fail(keel_outcome_storage_KTraversal *r, i32 c)  { r->code = c; return *r; }
static inline keel_outcome_storage_KTraversal keel_outcome_storage_KTraversal_none(keel_outcome_storage_KTraversal *r)         { r->code = keel_outcome_NONE; return *r; }

#endif /* KEEL_KEEL_OUTCOME_STORAGE_KTRAVERSAL_H */
