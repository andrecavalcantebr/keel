/* emit/emit_matches.type.h — generated from emit/matches.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_MATCHES_TYPE_H
#define EMIT_EMIT_MATCHES_TYPE_H

#include "keel.type.h"

#line 51 "emit/matches.k"
#include <string.h>
#include "engine/names.h"
#include "engine/symtab.h"
#include "engine/emit/emit_types.h"
#line 56 "emit/matches.k"
#define NO_TOKEN ((size_t)-1)
#define MAX_LABELS 32
#line 59 "emit/matches.k"
typedef struct emit_matches_Match {
    size_t kw, open, close;
    size_t operand;
    size_t rp;
    bool column;
    bool ptr;
    char set[NAME_CAP];
    size_t set_len;
    char disc[NAME_CAP];
    size_t disc_len;
    bool field;
    bool oneline;
    size_t label[MAX_LABELS], colon[MAX_LABELS];
    bool inl[MAX_LABELS];
    size_t n;
} emit_matches_Match;
#line 77 "emit/matches.k"
#define BLOCK_CAP 32
#define BREAK_OWN 0
#define BREAK_ARM 1
#define BREAK_DEEP 2

#endif /* EMIT_EMIT_MATCHES_TYPE_H */
