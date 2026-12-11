/* token.h — generated from token.k by cgen, C11 profile. */
#ifndef TOKEN_H
#define TOKEN_H

#include "token.type.h"

#line 38 "token.k"
bool token_starts_with(KToken t, const char *prefix);
#line 43 "token.k"
bool token_spelled(KToken t, const char *s);
#line 57 "token.k"
bool token_is_c_word(KToken t);
#line 68 "token.k"
bool token_is_ident(KToken t);
#line 90 "token.k"
bool token_is_ident_named(KToken t, const char *name);
#line 94 "token.k"
bool token_is_c_word_named(KToken t, const char *name);
#line 124 "token.k"
bool token_is_number(KToken t);
#line 129 "token.k"
bool token_is_string(KToken t);
#line 134 "token.k"
bool token_is_char(KToken t);
#line 138 "token.k"
bool token_is_punct(KToken t, const char *spelling);
#line 149 "token.k"
bool token_is_dots(KToken t);
#line 153 "token.k"
bool token_is_inclusive_dots(KToken t);
bool token_is_plain_else(KToken t);
#line 172 "token.k"
bool token_is_keel_word(KToken t);

#endif /* TOKEN_H */
