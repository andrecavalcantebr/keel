/* emit/emit_subscript.h — generated from emit/subscript.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_SUBSCRIPT_H
#define EMIT_EMIT_SUBSCRIPT_H

#include "emit/emit_subscript.type.h"

#line 223 "emit/subscript.k"
bool emit_subscript_handles_subscript(const KAst *ast, const KIsland *is);
#line 238 "emit/subscript.k"
void emit_subscript_edits_subscript(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);

#endif /* EMIT_EMIT_SUBSCRIPT_H */
