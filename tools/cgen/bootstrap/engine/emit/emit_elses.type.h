/* emit/emit_elses.type.h — generated from emit/elses.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_ELSES_TYPE_H
#define EMIT_EMIT_ELSES_TYPE_H

#include "keel.type.h"

#line 25 "emit/elses.k"
#include <string.h>
#line 27 "emit/elses.k"
#include "engine/emit/emit_types.h"
#line 29 "emit/elses.k"
#define NO_TOKEN ((size_t)-1)
#define EMIT_ARROW "\xE2\x86\x92"
#line 33 "emit/elses.k"
typedef struct emit_elses_ElseParts {
    const char *tgt; size_t tgt_len;
    bool exit;
    const char *fail; size_t fail_len;
    const char *win; size_t win_len;
    size_t semi;
} emit_elses_ElseParts;

#endif /* EMIT_EMIT_ELSES_TYPE_H */
