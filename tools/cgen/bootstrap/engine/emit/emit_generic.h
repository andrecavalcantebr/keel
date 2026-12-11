/* emit/emit_generic.h — generated from emit/generic.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_GENERIC_H
#define EMIT_EMIT_GENERIC_H

#include "emit/emit_generic.type.h"

#line 27 "emit/generic.k"
bool emit_generic_module_is_generic(const KAst *ast);
#line 81 "emit/generic.k"
bool emit_generic_over_protocol(const KAst *ast, const KAstNode *n);
#line 92 "emit/generic.k"
bool emit_generic_generic_out(const KAst *ast, const KAstNode *n);
#line 115 "emit/generic.k"
bool emit_generic_other_modifier(const Emit *e, const KAstNode *n);
#line 136 "emit/generic.k"
bool emit_generic_skip(const Emit *e, const KAstNode *n);

#endif /* EMIT_EMIT_GENERIC_H */
