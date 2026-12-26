/* emit/emit_generic.h — generated from emit/generic.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_GENERIC_H
#define EMIT_EMIT_GENERIC_H

#include "emit/emit_generic.type.h"

#line 34 "emit/generic.k"
bool emit_generic_module_is_generic(const KAst *ast);
#line 88 "emit/generic.k"
bool emit_generic_over_protocol(const KAst *ast, const KAstNode *n);
#line 99 "emit/generic.k"
bool emit_generic_generic_out(const KAst *ast, const KAstNode *n);
#line 123 "emit/generic.k"
bool emit_generic_names_modifier(const KAst *ast, KToken t);
#line 157 "emit/generic.k"
bool emit_generic_other_modifier(const Emit *e, const KAstNode *n);

#endif /* EMIT_EMIT_GENERIC_H */
