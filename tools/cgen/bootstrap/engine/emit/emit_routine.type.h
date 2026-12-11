/* emit/emit_routine.type.h — generated from emit/routine.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_ROUTINE_TYPE_H
#define EMIT_EMIT_ROUTINE_TYPE_H

#include "keel.type.h"

#line 35 "emit/routine.k"
#include <string.h>
#include "engine/emit/emit_types.h"
#include "engine/symtab.h"
#line 39 "emit/routine.k"
#define NO_TOKEN ((size_t)-1)
#define MAX_FIELDS 16
#line 43 "emit/routine.k"
typedef struct emit_routine_Field { KToken name; bool wanted; } emit_routine_Field;

#endif /* EMIT_EMIT_ROUTINE_TYPE_H */
