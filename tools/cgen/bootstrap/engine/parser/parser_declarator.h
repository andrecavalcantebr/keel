/* parser/parser_declarator.h — generated from parser/declarator.k by cgen, C11 profile. */
#ifndef PARSER_PARSER_DECLARATOR_H
#define PARSER_PARSER_DECLARATOR_H

#include "parser/parser_declarator.type.h"

#line 99 "parser/declarator.k"
bool parser_declarator_scan(KLexer *lx, KToken first, KDeclarator *out,
                        KToken *next_out, TKPpKind *next_pp_kind_out);
#line 159 "parser/declarator.k"
KToken parser_declarator_find_start(const KLexer *lx, KToken first, const char *limit);
#line 374 "parser/declarator.k"
bool parser_declarator_known_type(KLexer *lx, KToken first, const KSymbolTable *symtab,
                        KSpecifier *out, KToken *next_out, TKPpKind *next_pp_kind_out);
#line 385 "parser/declarator.k"
bool parser_declarator_known_type_checked(KLexer *lx, KToken first, const KSymbolTable *symtab,
                                KSpecifier *out, bool *too_deep,
                                KToken *next_out, TKPpKind *next_pp_kind_out);
#line 398 "parser/declarator.k"
bool parser_declarator_argument(KLexer *lx, KToken first, const KSymbolTable *symtab,
                      keel_slice_char *out, KToken *next_out,
                      TKPpKind *next_pp_kind_out);

#endif /* PARSER_PARSER_DECLARATOR_H */
