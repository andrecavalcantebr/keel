/* lexer.h — generated from lexer.k by cgen, C11 profile. */
#ifndef LEXER_H
#define LEXER_H

#include "lexer.type.h"

#line 25 "lexer.k"
void lexer_init(KLexer *lexer, keel_slice_char source, KDiagnosticSink *diagnostics);
#line 97 "lexer.k"
KToken lexer_next(KLexer *lexer, TKPpKind *pp_kind);

#endif /* LEXER_H */
