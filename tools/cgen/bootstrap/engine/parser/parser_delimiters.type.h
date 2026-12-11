/* parser/parser_delimiters.type.h — generated from parser/delimiters.k by cgen, C11 profile. */
#ifndef PARSER_PARSER_DELIMITERS_TYPE_H
#define PARSER_PARSER_DELIMITERS_TYPE_H

#include "keel.type.h"

#line 13 "parser/delimiters.k"
#include "engine/ast_types.h"
#include "engine/parser/parser_types.h"
#include <string.h>
#line 20 "parser/delimiters.k"
#define K_OPEN_MAX 256
#define K_GROUP_MAX 64      /* C requires 63 levels of conditional nesting (C11 5.2.4.1) */
#line 23 "parser/delimiters.k"
typedef struct parser_delimiters_Group {
    size_t entry[K_OPEN_MAX], entry_n;
    size_t result[K_OPEN_MAX], result_n;
    bool has_result, has_else, told;
    size_t at;
} parser_delimiters_Group;

#endif /* PARSER_PARSER_DELIMITERS_TYPE_H */
