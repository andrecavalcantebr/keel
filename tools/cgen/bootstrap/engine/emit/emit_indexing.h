/* emit/emit_indexing.h — generated from emit/indexing.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_INDEXING_H
#define EMIT_EMIT_INDEXING_H

#include "emit/emit_indexing.type.h"

#line 406 "emit/indexing.k"
void emit_indexing_edits_index(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 451 "emit/indexing.k"
bool emit_indexing_constexpr_value(const KAst *ast, const KAstNode *fn, size_t at, size_t t, long *v);
#line 455 "emit/indexing.k"
bool emit_indexing_handles_index(const KAst *ast, const KIsland *is);
#line 465 "emit/indexing.k"
bool emit_indexing_array_of(const KAst *ast, const KAstNode *fn, size_t name, KArrayRef *out);
#line 484 "emit/indexing.k"
bool emit_indexing_array_dim(const KAst *ast, const KAstNode *fn, const KArrayRef *r, size_t k, long *v);

#endif /* EMIT_EMIT_INDEXING_H */
