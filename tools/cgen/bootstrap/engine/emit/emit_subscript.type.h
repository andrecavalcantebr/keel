/* emit/emit_subscript.type.h — generated from emit/subscript.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_SUBSCRIPT_TYPE_H
#define EMIT_EMIT_SUBSCRIPT_TYPE_H

#include "keel.type.h"

#line 32 "emit/subscript.k"
#include <string.h>
#line 35 "emit/subscript.k"
#include "engine/emit/emit_types.h"
#line 37 "emit/subscript.k"
#define NO_TOKEN ((size_t)-1)
#define NO_WORDS ((size_t)-1)
#define MAX_WORDS 3             /* the detail's words after the arrow: symbol, length, &1 */
#define EMIT_ARROW "\xE2\x86\x92"    /* the UTF-8 of the arrow the parser prints */
#line 43 "emit/subscript.k"
typedef struct emit_subscript_Word { const char *p; size_t n; } emit_subscript_Word;
#line 46 "emit/subscript.k"
typedef struct emit_subscript_Sugar {
    size_t open, close;
    size_t dots;
    bool low, high;
    size_t indices;
    bool addr;
    bool dim;
    KArrayRef ref;
    long dimv;
    emit_subscript_Word verb, length;
} emit_subscript_Sugar;

#endif /* EMIT_EMIT_SUBSCRIPT_TYPE_H */
