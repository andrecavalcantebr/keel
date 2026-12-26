/* token.h — generated from token.k by cgen, C11 profile. */
#ifndef TOKEN_H
#define TOKEN_H

#include "token.type.h"

#line 38 "token.k"
bool token_starts_with(KToken t, const char *prefix);
#line 43 "token.k"
bool token_spelled(KToken t, const char *s);
#line 59 "token.k"
bool token_is_c_word(KToken t);
#line 70 "token.k"
bool token_is_ident(KToken t);
#line 92 "token.k"
bool token_is_ident_named(KToken t, const char *name);
#line 96 "token.k"
bool token_is_c_word_named(KToken t, const char *name);
#line 126 "token.k"
bool token_is_number(KToken t);
#line 131 "token.k"
bool token_is_string(KToken t);
#line 136 "token.k"
bool token_is_char(KToken t);
#line 140 "token.k"
bool token_is_punct(KToken t, const char *spelling);
#line 151 "token.k"
bool token_is_dots(KToken t);
#line 155 "token.k"
bool token_is_inclusive_dots(KToken t);
bool token_is_plain_else(KToken t);
#line 174 "token.k"
bool token_is_keel_word(KToken t);

#endif /* TOKEN_H */
