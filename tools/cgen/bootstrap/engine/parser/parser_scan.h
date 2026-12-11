/* parser/parser_scan.h — generated from parser/scan.k by cgen, C11 profile. */
#ifndef PARSER_PARSER_SCAN_H
#define PARSER_PARSER_SCAN_H

#include "parser/parser_scan.type.h"

#line 34 "parser/scan.k"
void parser_scan_opaque_until(KLexer *lx, KToken first, const char *const *terminators,
                          size_t terminator_count, size_t *terminator_index_out,
                          KToken *next_out, TKPpKind *next_pp_kind_out);
#line 88 "parser/scan.k"
keel_slice_char parser_scan_braced_opaque(KLexer *lx, KToken open,
                                      KToken *next_out, TKPpKind *next_pp_kind_out);
#line 133 "parser/scan.k"
keel_slice_char parser_scan_qualified_name(KLexer *lx, KToken first,
                                       KToken *next_out, TKPpKind *next_pp_kind_out);
#line 161 "parser/scan.k"
bool parser_scan_ident_list(KLexer *lx, KToken first, KToken *out, size_t cap,
                        size_t *count_out, KToken *next_out, TKPpKind *next_pp_kind_out);

#endif /* PARSER_PARSER_SCAN_H */
