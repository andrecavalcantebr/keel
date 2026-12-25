/* keel/keel_outcome_char.h — generated from keel/outcome.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_OUTCOME_CHAR_H
#define KEEL_KEEL_OUTCOME_CHAR_H

#include "keel/keel_outcome_char.type.h"
#include "keel/keel_outcome.type.h"

#line 21 "keel/outcome.k"
static inline bool keel_outcome_char_failed(keel_outcome_char e);
static inline bool keel_outcome_char_ok    (keel_outcome_char e);
static inline i32  keel_outcome_char_code  (keel_outcome_char e);
static inline char    keel_outcome_char_value (keel_outcome_char e);
static inline void keel_outcome_char_value1 (keel_outcome_char *r, char v);
#line 29 "keel/outcome.k"
static inline keel_outcome_char keel_outcome_char_win (keel_outcome_char *r);
static inline keel_outcome_char keel_outcome_char_win1 (keel_outcome_char *r, char v);
static inline keel_outcome_char keel_outcome_char_fail(keel_outcome_char *r, i32 c);
static inline keel_outcome_char keel_outcome_char_none(keel_outcome_char *r);

#line 21 "keel/outcome.k"
static inline bool keel_outcome_char_failed(keel_outcome_char e) { return e.code != keel_outcome_OK; }
static inline bool keel_outcome_char_ok    (keel_outcome_char e) { return e.code == keel_outcome_OK; }
static inline i32  keel_outcome_char_code  (keel_outcome_char e) { return e.code; }
static inline char    keel_outcome_char_value (keel_outcome_char e) { return e.value; }
static inline void keel_outcome_char_value1 (keel_outcome_char *r, char v) { r->value = v; }
#line 29 "keel/outcome.k"
static inline keel_outcome_char keel_outcome_char_win (keel_outcome_char *r)         { r->code = keel_outcome_OK; return *r; }
static inline keel_outcome_char keel_outcome_char_win1 (keel_outcome_char *r, char v)    { r->code = keel_outcome_OK; r->value = v; return *r; }
static inline keel_outcome_char keel_outcome_char_fail(keel_outcome_char *r, i32 c)  { r->code = c; return *r; }
static inline keel_outcome_char keel_outcome_char_none(keel_outcome_char *r)         { r->code = keel_outcome_NONE; return *r; }

#endif /* KEEL_KEEL_OUTCOME_CHAR_H */
