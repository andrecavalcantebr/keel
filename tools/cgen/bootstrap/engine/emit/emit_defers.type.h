/* emit/emit_defers.type.h — generated from emit/defers.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_DEFERS_TYPE_H
#define EMIT_EMIT_DEFERS_TYPE_H

#include "keel.type.h"

#line 45 "emit/defers.k"
#include <string.h>
#include "engine/emit/emit_types.h"
#include "engine/lexer/lexer.h"
#line 49 "emit/defers.k"
#define NO_TOKEN ((size_t)-1)
#define MAX_CAP 8           /* the entries of one `[now ...]` list */
#line 57 "emit/defers.k"
typedef struct emit_defers_Cap { size_t type_first, type_end, name; } emit_defers_Cap;
#line 60 "emit/defers.k"
typedef struct emit_defers_Defer {
    size_t body;
    size_t semi;
    bool now;
    emit_defers_Cap cap[MAX_CAP];
    size_t ncap;
} emit_defers_Defer;
#line 69 "emit/defers.k"
typedef enum { RET_NONE, RET_INLINE, RET_LADDER } emit_defers_RetMode;
#line 71 "emit/defers.k"
typedef struct emit_defers_DeferPlan {
    emit_defers_RetMode mode;
    bool ok;
    bool ends_ret;
    bool any;
} emit_defers_DeferPlan;

#endif /* EMIT_EMIT_DEFERS_TYPE_H */
