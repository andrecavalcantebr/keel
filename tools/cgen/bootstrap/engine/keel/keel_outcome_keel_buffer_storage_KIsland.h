/* keel/keel_outcome_keel_buffer_storage_KIsland.h — generated from keel/outcome.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KISLAND_H
#define KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KISLAND_H

#include "keel/keel_outcome_keel_buffer_storage_KIsland.type.h"
#include "keel/keel_outcome.type.h"

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KIsland_failed(keel_outcome_keel_buffer_storage_KIsland e);
static inline bool keel_outcome_keel_buffer_storage_KIsland_ok    (keel_outcome_keel_buffer_storage_KIsland e);
static inline i32  keel_outcome_keel_buffer_storage_KIsland_code  (keel_outcome_keel_buffer_storage_KIsland e);
static inline keel_buffer_storage_KIsland    keel_outcome_keel_buffer_storage_KIsland_value (keel_outcome_keel_buffer_storage_KIsland e);
static inline void keel_outcome_keel_buffer_storage_KIsland_value1 (keel_outcome_keel_buffer_storage_KIsland *r, keel_buffer_storage_KIsland v);
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KIsland keel_outcome_keel_buffer_storage_KIsland_win (keel_outcome_keel_buffer_storage_KIsland *r);
static inline keel_outcome_keel_buffer_storage_KIsland keel_outcome_keel_buffer_storage_KIsland_win1 (keel_outcome_keel_buffer_storage_KIsland *r, keel_buffer_storage_KIsland v);
static inline keel_outcome_keel_buffer_storage_KIsland keel_outcome_keel_buffer_storage_KIsland_fail(keel_outcome_keel_buffer_storage_KIsland *r, i32 c);
static inline keel_outcome_keel_buffer_storage_KIsland keel_outcome_keel_buffer_storage_KIsland_none(keel_outcome_keel_buffer_storage_KIsland *r);

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KIsland_failed(keel_outcome_keel_buffer_storage_KIsland e) { return e.code != keel_outcome_OK; }
static inline bool keel_outcome_keel_buffer_storage_KIsland_ok    (keel_outcome_keel_buffer_storage_KIsland e) { return e.code == keel_outcome_OK; }
static inline i32  keel_outcome_keel_buffer_storage_KIsland_code  (keel_outcome_keel_buffer_storage_KIsland e) { return e.code; }
static inline keel_buffer_storage_KIsland    keel_outcome_keel_buffer_storage_KIsland_value (keel_outcome_keel_buffer_storage_KIsland e) { return e.value; }
static inline void keel_outcome_keel_buffer_storage_KIsland_value1 (keel_outcome_keel_buffer_storage_KIsland *r, keel_buffer_storage_KIsland v) { r->value = v; }
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KIsland keel_outcome_keel_buffer_storage_KIsland_win (keel_outcome_keel_buffer_storage_KIsland *r)         { r->code = keel_outcome_OK; return *r; }
static inline keel_outcome_keel_buffer_storage_KIsland keel_outcome_keel_buffer_storage_KIsland_win1 (keel_outcome_keel_buffer_storage_KIsland *r, keel_buffer_storage_KIsland v)    { r->code = keel_outcome_OK; r->value = v; return *r; }
static inline keel_outcome_keel_buffer_storage_KIsland keel_outcome_keel_buffer_storage_KIsland_fail(keel_outcome_keel_buffer_storage_KIsland *r, i32 c)  { r->code = c; return *r; }
static inline keel_outcome_keel_buffer_storage_KIsland keel_outcome_keel_buffer_storage_KIsland_none(keel_outcome_keel_buffer_storage_KIsland *r)         { r->code = keel_outcome_NONE; return *r; }

#endif /* KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KISLAND_H */
