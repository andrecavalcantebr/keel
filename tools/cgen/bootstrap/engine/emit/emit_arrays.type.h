/* emit/emit_arrays.type.h — generated from emit/arrays.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_ARRAYS_TYPE_H
#define EMIT_EMIT_ARRAYS_TYPE_H

#include "keel.type.h"

#line 26 "emit/arrays.k"
#include <string.h>
#line 28 "emit/arrays.k"
#include "engine/emit/emit_types.h"
#line 31 "emit/arrays.k"
typedef struct emit_arrays_ArrayDecl {
    size_t arr;
    size_t lbr, rbr;
    bool param;
    bool in_function;
    bool binder;
    size_t bend;
    size_t fn_end;
} emit_arrays_ArrayDecl;

#endif /* EMIT_EMIT_ARRAYS_TYPE_H */
