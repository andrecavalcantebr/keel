/* emit/emit_core.h — generated from emit/core.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_CORE_H
#define EMIT_EMIT_CORE_H

#include "emit/emit_core.type.h"

#line 240 "emit/core.k"
bool emit_core_handles_core(const KAst *ast, const KIsland *is);
#line 247 "emit/core.k"
void emit_core_edits_core(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);

#endif /* EMIT_EMIT_CORE_H */
