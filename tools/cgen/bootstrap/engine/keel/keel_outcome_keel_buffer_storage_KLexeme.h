/* keel/keel_outcome_keel_buffer_storage_KLexeme.h — generated from keel/outcome.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KLEXEME_H
#define KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KLEXEME_H

#include "keel/keel_outcome_keel_buffer_storage_KLexeme.type.h"
#include "keel/keel_outcome.type.h"

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KLexeme_failed(keel_outcome_keel_buffer_storage_KLexeme e);
static inline bool keel_outcome_keel_buffer_storage_KLexeme_ok    (keel_outcome_keel_buffer_storage_KLexeme e);
static inline i32  keel_outcome_keel_buffer_storage_KLexeme_code  (keel_outcome_keel_buffer_storage_KLexeme e);
static inline keel_buffer_storage_KLexeme    keel_outcome_keel_buffer_storage_KLexeme_value (keel_outcome_keel_buffer_storage_KLexeme e);
static inline void keel_outcome_keel_buffer_storage_KLexeme_value1 (keel_outcome_keel_buffer_storage_KLexeme *r, keel_buffer_storage_KLexeme v);
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KLexeme keel_outcome_keel_buffer_storage_KLexeme_win (keel_outcome_keel_buffer_storage_KLexeme *r);
static inline keel_outcome_keel_buffer_storage_KLexeme keel_outcome_keel_buffer_storage_KLexeme_win1 (keel_outcome_keel_buffer_storage_KLexeme *r, keel_buffer_storage_KLexeme v);
static inline keel_outcome_keel_buffer_storage_KLexeme keel_outcome_keel_buffer_storage_KLexeme_fail(keel_outcome_keel_buffer_storage_KLexeme *r, i32 c);
static inline keel_outcome_keel_buffer_storage_KLexeme keel_outcome_keel_buffer_storage_KLexeme_none(keel_outcome_keel_buffer_storage_KLexeme *r);

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KLexeme_failed(keel_outcome_keel_buffer_storage_KLexeme e) { return e.code != keel_outcome_OK; }
static inline bool keel_outcome_keel_buffer_storage_KLexeme_ok    (keel_outcome_keel_buffer_storage_KLexeme e) { return e.code == keel_outcome_OK; }
static inline i32  keel_outcome_keel_buffer_storage_KLexeme_code  (keel_outcome_keel_buffer_storage_KLexeme e) { return e.code; }
static inline keel_buffer_storage_KLexeme    keel_outcome_keel_buffer_storage_KLexeme_value (keel_outcome_keel_buffer_storage_KLexeme e) { return e.value; }
static inline void keel_outcome_keel_buffer_storage_KLexeme_value1 (keel_outcome_keel_buffer_storage_KLexeme *r, keel_buffer_storage_KLexeme v) { r->value = v; }
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KLexeme keel_outcome_keel_buffer_storage_KLexeme_win (keel_outcome_keel_buffer_storage_KLexeme *r)         { r->code = keel_outcome_OK; return *r; }
static inline keel_outcome_keel_buffer_storage_KLexeme keel_outcome_keel_buffer_storage_KLexeme_win1 (keel_outcome_keel_buffer_storage_KLexeme *r, keel_buffer_storage_KLexeme v)    { r->code = keel_outcome_OK; r->value = v; return *r; }
static inline keel_outcome_keel_buffer_storage_KLexeme keel_outcome_keel_buffer_storage_KLexeme_fail(keel_outcome_keel_buffer_storage_KLexeme *r, i32 c)  { r->code = c; return *r; }
static inline keel_outcome_keel_buffer_storage_KLexeme keel_outcome_keel_buffer_storage_KLexeme_none(keel_outcome_keel_buffer_storage_KLexeme *r)         { r->code = keel_outcome_NONE; return *r; }

#endif /* KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KLEXEME_H */
