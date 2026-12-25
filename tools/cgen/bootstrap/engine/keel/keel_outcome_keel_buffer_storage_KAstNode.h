/* keel/keel_outcome_keel_buffer_storage_KAstNode.h — generated from keel/outcome.k by cgen, C11 profile. */
#ifndef KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KASTNODE_H
#define KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KASTNODE_H

#include "keel/keel_outcome_keel_buffer_storage_KAstNode.type.h"
#include "keel/keel_outcome.type.h"

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KAstNode_failed(keel_outcome_keel_buffer_storage_KAstNode e);
static inline bool keel_outcome_keel_buffer_storage_KAstNode_ok    (keel_outcome_keel_buffer_storage_KAstNode e);
static inline i32  keel_outcome_keel_buffer_storage_KAstNode_code  (keel_outcome_keel_buffer_storage_KAstNode e);
static inline keel_buffer_storage_KAstNode    keel_outcome_keel_buffer_storage_KAstNode_value (keel_outcome_keel_buffer_storage_KAstNode e);
static inline void keel_outcome_keel_buffer_storage_KAstNode_value1 (keel_outcome_keel_buffer_storage_KAstNode *r, keel_buffer_storage_KAstNode v);
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KAstNode keel_outcome_keel_buffer_storage_KAstNode_win (keel_outcome_keel_buffer_storage_KAstNode *r);
static inline keel_outcome_keel_buffer_storage_KAstNode keel_outcome_keel_buffer_storage_KAstNode_win1 (keel_outcome_keel_buffer_storage_KAstNode *r, keel_buffer_storage_KAstNode v);
static inline keel_outcome_keel_buffer_storage_KAstNode keel_outcome_keel_buffer_storage_KAstNode_fail(keel_outcome_keel_buffer_storage_KAstNode *r, i32 c);
static inline keel_outcome_keel_buffer_storage_KAstNode keel_outcome_keel_buffer_storage_KAstNode_none(keel_outcome_keel_buffer_storage_KAstNode *r);

#line 21 "keel/outcome.k"
static inline bool keel_outcome_keel_buffer_storage_KAstNode_failed(keel_outcome_keel_buffer_storage_KAstNode e) { return e.code != keel_outcome_OK; }
static inline bool keel_outcome_keel_buffer_storage_KAstNode_ok    (keel_outcome_keel_buffer_storage_KAstNode e) { return e.code == keel_outcome_OK; }
static inline i32  keel_outcome_keel_buffer_storage_KAstNode_code  (keel_outcome_keel_buffer_storage_KAstNode e) { return e.code; }
static inline keel_buffer_storage_KAstNode    keel_outcome_keel_buffer_storage_KAstNode_value (keel_outcome_keel_buffer_storage_KAstNode e) { return e.value; }
static inline void keel_outcome_keel_buffer_storage_KAstNode_value1 (keel_outcome_keel_buffer_storage_KAstNode *r, keel_buffer_storage_KAstNode v) { r->value = v; }
#line 29 "keel/outcome.k"
static inline keel_outcome_keel_buffer_storage_KAstNode keel_outcome_keel_buffer_storage_KAstNode_win (keel_outcome_keel_buffer_storage_KAstNode *r)         { r->code = keel_outcome_OK; return *r; }
static inline keel_outcome_keel_buffer_storage_KAstNode keel_outcome_keel_buffer_storage_KAstNode_win1 (keel_outcome_keel_buffer_storage_KAstNode *r, keel_buffer_storage_KAstNode v)    { r->code = keel_outcome_OK; r->value = v; return *r; }
static inline keel_outcome_keel_buffer_storage_KAstNode keel_outcome_keel_buffer_storage_KAstNode_fail(keel_outcome_keel_buffer_storage_KAstNode *r, i32 c)  { r->code = c; return *r; }
static inline keel_outcome_keel_buffer_storage_KAstNode keel_outcome_keel_buffer_storage_KAstNode_none(keel_outcome_keel_buffer_storage_KAstNode *r)         { r->code = keel_outcome_NONE; return *r; }

#endif /* KEEL_KEEL_OUTCOME_KEEL_BUFFER_STORAGE_KASTNODE_H */
