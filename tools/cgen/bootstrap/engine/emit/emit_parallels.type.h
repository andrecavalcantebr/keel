/* emit/emit_parallels.type.h — generated from emit/parallels.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_PARALLELS_TYPE_H
#define EMIT_EMIT_PARALLELS_TYPE_H

#include "keel.type.h"

#line 47 "emit/parallels.k"
#include <string.h>
#include "engine/emit/emit_types.h"
#line 50 "emit/parallels.k"
#define NO_TOKEN ((size_t)-1)
#define MAX_CAPS 16
#line 53 "emit/parallels.k"
typedef struct emit_parallels_Par {
    size_t kw, name, policy;
    size_t open;
    size_t wtype_a, wtype_b, wname;
    size_t zero, dots, count;
    size_t workers;
    size_t ptype_a, ptype_b, pname;
    size_t cont;
    size_t caps[MAX_CAPS], ncaps;
    size_t brace, close;
    const char *sym; size_t sym_len;
    const char *part; size_t part_len;
    bool part_wants_pointer;
    bool is_const;
    bool by_pointer;
    bool one_line;
    size_t target;
} emit_parallels_Par;
#line 296 "emit/parallels.k"
#define LIT(w, q, s) emit_parallels_put(w, q, s, sizeof s - 1)

#endif /* EMIT_EMIT_PARALLELS_TYPE_H */
