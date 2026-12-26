/* emit/emit_uses.type.h — generated from emit/uses.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_USES_TYPE_H
#define EMIT_EMIT_USES_TYPE_H

#include "keel.type.h"

#line 25 "emit/uses.k"
#include <string.h>
#line 35 "emit/uses.k"
#include "engine/emit/emit_types.h"
#include "engine/names.h"
#include "engine/symtab.h"
#line 39 "emit/uses.k"
#define NO_TOKEN ((size_t)-1)
#line 566 "emit/uses.k"
typedef struct emit_uses_FieldTypes {
    Includes s;
    size_t rank[MAX_INCLUDES];
    size_t ahead[MAX_INCLUDES], na;
} emit_uses_FieldTypes;

#endif /* EMIT_EMIT_USES_TYPE_H */
