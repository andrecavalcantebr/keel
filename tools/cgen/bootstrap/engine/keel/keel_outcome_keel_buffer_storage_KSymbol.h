/* keel/keel_outcome_keel_buffer_storage_KSymbol.h — generated from keel/outcome.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KSYMBOL_H
#define KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KSYMBOL_H

#include "keel/keel_outcome_keel_buffer_storage_KSymbol.type.h"
#include "keel/keel_outcome.type.h"

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KSymbol_failed(keel_outcome_keel_buffer_storage_KSymbol e);
static inline bool keel_outcome_keel_buffer_storage_KSymbol_ok    (keel_outcome_keel_buffer_storage_KSymbol e);
static inline i32  keel_outcome_keel_buffer_storage_KSymbol_code  (keel_outcome_keel_buffer_storage_KSymbol e);
static inline keel_buffer_storage_KSymbol    keel_outcome_keel_buffer_storage_KSymbol_value (keel_outcome_keel_buffer_storage_KSymbol e);
static inline void keel_outcome_keel_buffer_storage_KSymbol_value1 (keel_outcome_keel_buffer_storage_KSymbol *r, keel_buffer_storage_KSymbol v);
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KSymbol keel_outcome_keel_buffer_storage_KSymbol_win (keel_outcome_keel_buffer_storage_KSymbol *r);
static inline keel_outcome_keel_buffer_storage_KSymbol keel_outcome_keel_buffer_storage_KSymbol_win1 (keel_outcome_keel_buffer_storage_KSymbol *r, keel_buffer_storage_KSymbol v);
static inline keel_outcome_keel_buffer_storage_KSymbol keel_outcome_keel_buffer_storage_KSymbol_fail(keel_outcome_keel_buffer_storage_KSymbol *r, i32 c);
static inline keel_outcome_keel_buffer_storage_KSymbol keel_outcome_keel_buffer_storage_KSymbol_none(keel_outcome_keel_buffer_storage_KSymbol *r);

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KSymbol_failed(keel_outcome_keel_buffer_storage_KSymbol e) { return e.code != keel_outcome_OK; }
static inline bool keel_outcome_keel_buffer_storage_KSymbol_ok    (keel_outcome_keel_buffer_storage_KSymbol e) { return e.code == keel_outcome_OK; }
static inline i32  keel_outcome_keel_buffer_storage_KSymbol_code  (keel_outcome_keel_buffer_storage_KSymbol e) { return e.code; }
static inline keel_buffer_storage_KSymbol    keel_outcome_keel_buffer_storage_KSymbol_value (keel_outcome_keel_buffer_storage_KSymbol e) { return e.value; }
static inline void keel_outcome_keel_buffer_storage_KSymbol_value1 (keel_outcome_keel_buffer_storage_KSymbol *r, keel_buffer_storage_KSymbol v) { r->value = v; }
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KSymbol keel_outcome_keel_buffer_storage_KSymbol_win (keel_outcome_keel_buffer_storage_KSymbol *r)         { r->code = keel_outcome_OK; return *r; }
static inline keel_outcome_keel_buffer_storage_KSymbol keel_outcome_keel_buffer_storage_KSymbol_win1 (keel_outcome_keel_buffer_storage_KSymbol *r, keel_buffer_storage_KSymbol v)    { r->code = keel_outcome_OK; r->value = v; return *r; }
static inline keel_outcome_keel_buffer_storage_KSymbol keel_outcome_keel_buffer_storage_KSymbol_fail(keel_outcome_keel_buffer_storage_KSymbol *r, i32 c)  { r->code = c; return *r; }
static inline keel_outcome_keel_buffer_storage_KSymbol keel_outcome_keel_buffer_storage_KSymbol_none(keel_outcome_keel_buffer_storage_KSymbol *r)         { r->code = keel_outcome_NONE; return *r; }

#endif /* KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KSYMBOL_H */
