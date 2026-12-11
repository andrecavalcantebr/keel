/* emit/emit_indexing.type.h — generated from emit/indexing.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_INDEXING_TYPE_H
#define EMIT_EMIT_INDEXING_TYPE_H

#include "keel.type.h"

#line 23 "emit/indexing.k"
#include <string.h>
#line 25 "emit/indexing.k"
#include "engine/emit/emit_types.h"
#line 27 "emit/indexing.k"
#define NO_TOKEN ((size_t)-1)
#define MAX_RANK 8          /* the indices of one use, and the dimensions of one array */
#define DIGITS_MAX 9        /* the length of a decimal, as the parser's own check (isl_digits) */
#line 32 "emit/indexing.k"
typedef struct emit_indexing_Span { size_t first, end; } emit_indexing_Span;
#line 36 "emit/indexing.k"
typedef struct emit_indexing_Use {
    emit_indexing_Span idx[MAX_RANK];
    size_t count;
    size_t comma[MAX_RANK];
    size_t ncomma;
} emit_indexing_Use;
#line 44 "emit/indexing.k"
typedef struct emit_indexing_Decl {
    size_t arr;
    size_t lbr, rbr;
    emit_indexing_Span dim[MAX_RANK];
    size_t ndims;
    bool simple;
    bool binder;
} emit_indexing_Decl;

#endif /* EMIT_EMIT_INDEXING_TYPE_H */
