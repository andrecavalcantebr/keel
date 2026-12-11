/* emit/emit_core.type.h — generated from emit/core.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_CORE_TYPE_H
#define EMIT_EMIT_CORE_TYPE_H

#include "keel.type.h"

#line 50 "emit/core.k"
#include <string.h>
#line 53 "emit/core.k"
#include "engine/emit/emit_types.h"
#line 55 "emit/core.k"
#define EMIT_ARROW "\xE2\x86\x92"
#define NO_TOKEN ((size_t)-1)
#define TEXT_CAP 128            /* the whole text a verb is written as: the binder's product */
#line 106 "emit/core.k"
typedef struct emit_core_Call {
    const char *verb;
    size_t open;
    size_t arg;
    size_t index;
    size_t close;
} emit_core_Call;
#line 148 "emit/core.k"
typedef struct emit_core_Plan {
    bool whole;
    char text[TEXT_CAP];
    size_t len;
    size_t type_a, type_b;
} emit_core_Plan;

#endif /* EMIT_EMIT_CORE_TYPE_H */
