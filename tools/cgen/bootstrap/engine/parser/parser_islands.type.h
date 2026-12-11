/* parser/parser_islands.type.h — generated from parser/islands.k by cgen, C11 profile. */
#ifndef PARSER_PARSER_ISLANDS_TYPE_H
#define PARSER_PARSER_ISLANDS_TYPE_H

#include "keel.type.h"

#line 3 "parser/islands.k"
#include "engine/parser/islands_internal.h"
#line 7 "parser/islands.k"
#define K_IMPORT_CLOSURE_MAX 64
#line 12 "parser/islands.k"
typedef struct parser_islands_Callee { size_t verb, open; const KModule *module; } parser_islands_Callee;
#line 14 "parser/islands.k"
#define K_BRACE_STACK_MAX 256

/* ---- extent (stage 4h) ------------------------------------------------ */

#define K_EXTENT_MAX 16
#line 20 "parser/islands.k"
typedef struct parser_islands_Extent {
    const KAst *home;
    size_t at;
    keel_slice_char name;
    size_t groups;
    size_t count[8], cap[8];
    size_t columns;
    size_t col[K_EXTENT_MAX];
    bool embedded[K_EXTENT_MAX];
    keel_slice_char dims[K_EXTENT_MAX];
    size_t fields;
    keel_slice_char field[32];
} parser_islands_Extent;
#line 36 "parser/islands.k"
typedef struct parser_islands_Roles {
    KRole p[K_PARAMS_MAX];
    KRole inv[K_PARAMS_MAX];
    size_t n;
    KRole result;
} parser_islands_Roles;
#line 45 "parser/islands.k"
typedef unsigned parser_islands_RoleMask;
#line 47 "parser/islands.k"
enum { ROLE_BIT_PARENT = 1u << 0, ROLE_BIT_CHILD = 1u << 1, ROLE_BIT_INVALIDATES = 1u << 2, ROLE_BIT_CONSUMES = 1u << 3 };
#line 49 "parser/islands.k"
#define ROLE_UNION_NAMES_MAX 8
#line 53 "parser/islands.k"
typedef struct parser_islands_Own { int local; KRole role, inv; keel_slice_char name; } parser_islands_Own;

#endif /* PARSER_PARSER_ISLANDS_TYPE_H */
