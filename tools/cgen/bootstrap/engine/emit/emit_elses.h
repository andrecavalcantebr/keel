/* emit/emit_elses.h — generated from emit/elses.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_ELSES_H
#define EMIT_EMIT_ELSES_H

#include "emit/emit_elses.type.h"

#line 118 "emit/elses.k"
bool emit_elses_handles_else(const KAst *ast, const KIsland *is);
#line 128 "emit/elses.k"
void emit_elses_edits_else(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 184 "emit/elses.k"
void emit_elses_edits_else_tail(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);

#endif /* EMIT_EMIT_ELSES_H */
