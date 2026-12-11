/* parser/parser_islands.h — generated from parser/islands.k by cgen, C11 profile. */
#ifndef PARSER_PARSER_ISLANDS_H
#define PARSER_PARSER_ISLANDS_H

#include "parser/parser_islands.type.h"

#line 1471 "parser/islands.k"
bool parser_islands_collect(KAst *a, KDiagnosticSink *diag, bool for_generation);
#line 1593 "parser/islands.k"
bool parser_islands_collect_instance(KAst *a, const KIslandInstance *inst, KDiagnosticSink *diag,
                                bool for_generation);

#endif /* PARSER_PARSER_ISLANDS_H */
