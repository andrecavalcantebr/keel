/* emit/emit_traversals.h — generated from emit/traversals.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_TRAVERSALS_H
#define EMIT_EMIT_TRAVERSALS_H

#include "emit/emit_traversals.type.h"

#line 890 "emit/traversals.k"
void emit_traversals_edits_foreach(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 964 "emit/traversals.k"
const KTraversal *emit_traversals_traversal(const KAst *ast, const KIsland *is);
#line 968 "emit/traversals.k"
bool emit_traversals_handles_foreach(const KAst *ast, const KIsland *is);

#endif /* EMIT_EMIT_TRAVERSALS_H */
