/* lexer/lexer_scan.h — generated from lexer/scan.k by cgen, C11 profile. */
#ifndef LEXER_LEXER_SCAN_H
#define LEXER_LEXER_SCAN_H

#include "lexer/lexer_scan.type.h"

#line 28 "lexer/scan.k"
size_t lexer_scan_directive(keel_slice_char source, size_t pos, TKPpKind *pp_kind_out);
#line 101 "lexer/scan.k"
size_t lexer_scan_identifier(keel_slice_char source, size_t pos);
#line 159 "lexer/scan.k"
size_t lexer_scan_number(keel_slice_char source, size_t pos);
#line 214 "lexer/scan.k"
size_t lexer_scan_quoted(keel_slice_char source, size_t pos, bool *unterminated_out);
#line 302 "lexer/scan.k"
size_t lexer_scan_punct(keel_slice_char source, size_t pos);
#line 370 "lexer/scan.k"
size_t lexer_scan_skip_trivia(keel_slice_char source, size_t pos);

#endif /* LEXER_LEXER_SCAN_H */
