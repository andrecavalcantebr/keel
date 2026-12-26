/* emit/emit_traversals.type.h — generated from emit/traversals.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_TRAVERSALS_TYPE_H
#define EMIT_EMIT_TRAVERSALS_TYPE_H

#include "keel.type.h"

#line 22 "emit/traversals.k"
#include <string.h>
#line 27 "emit/traversals.k"
#include "engine/emit/emit_types.h"
#include "engine/names.h"
#line 30 "emit/traversals.k"
#define NO_TOKEN ((size_t)-1)
#line 33 "emit/traversals.k"
typedef struct emit_traversals_Foreach {
    size_t type;
    size_t binder;
    size_t colon;
    size_t dots;
    size_t close;
    size_t body;
    size_t last;
    bool braced;
} emit_traversals_Foreach;
#line 125 "emit/traversals.k"
typedef struct emit_traversals_Over {
    size_t vtype_a, vtype_b;
    size_t value;
    size_t itype_a, itype_b;
    size_t index;
    size_t cont;
    size_t close, body, last;
    bool braced;
    bool by_pointer;
    bool is_const;
    bool value_copy;
    bool walk;
    bool ptr_binder;
    bool ptr_overloaded;
    bool arr_var;
    size_t cont_end;
    const char *dim; size_t dim_len; bool dim_binder;
    const char *sym; size_t sym_len;
    const char *vsym; size_t vsym_len;
    bool vdirect;
} emit_traversals_Over;
#line 148 "emit/traversals.k"
typedef struct emit_traversals_RangeVar {
    size_t type;
    size_t binder;
    size_t colon;
    size_t cont;
    size_t close, body, last;
    bool braced;
    bool by_pointer;
} emit_traversals_RangeVar;
#line 371 "emit/traversals.k"
typedef struct emit_traversals_CountableVar {
    size_t type, binder, colon, cont;
    size_t close, body, last;
    bool braced;
    bool by_pointer;
    const char *sym; size_t sym_len;
    const char *vsym; size_t vsym_len; bool vdirect;
} emit_traversals_CountableVar;

#endif /* EMIT_EMIT_TRAVERSALS_TYPE_H */
