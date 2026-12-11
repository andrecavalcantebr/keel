/* emit/emit_defers.h — generated from emit/defers.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_DEFERS_H
#define EMIT_EMIT_DEFERS_H

#include "emit/emit_defers.type.h"

#line 732 "emit/defers.k"
KEmExit emit_defers_lowered_exit(const KAst *ast, const KAstNode *fn,
                          const Edit *ed, size_t count, size_t token);
#line 749 "emit/defers.k"
void emit_defers_edits_defer(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 808 "emit/defers.k"
bool emit_defers_handles_defer(Emit *e, const KIsland *is);

#endif /* EMIT_EMIT_DEFERS_H */
