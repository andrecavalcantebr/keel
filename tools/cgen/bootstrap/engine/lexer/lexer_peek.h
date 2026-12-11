/* lexer/lexer_peek.h — generated from lexer/peek.k by cgen, C11 profile. */
#ifndef LEXER_LEXER_PEEK_H
#define LEXER_LEXER_PEEK_H

#include "lexer/lexer_peek.type.h"

#line 11 "lexer/peek.k"
size_t lexer_peek_splice_width(keel_slice_char source, size_t pos);
#line 28 "lexer/peek.k"
int lexer_peek_at(keel_slice_char source, size_t pos, size_t *width_out);

#endif /* LEXER_LEXER_PEEK_H */
