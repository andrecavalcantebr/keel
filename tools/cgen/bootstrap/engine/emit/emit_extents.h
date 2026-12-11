/* emit/emit_extents.h — generated from emit/extents.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_EXTENTS_H
#define EMIT_EMIT_EXTENTS_H

#include "emit/emit_extents.type.h"

#line 34 "emit/extents.k"
bool emit_extents_extent_column_uses(const KAst *ast, const KAstNode *n, KToken ty);
#line 57 "emit/extents.k"
void emit_extents_edits_extent(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 155 "emit/extents.k"
void emit_extents_extent_protos(Emit *e, const KAstNode *n);
#line 176 "emit/extents.k"
void emit_extents_extent_bodies(Emit *e, const KAstNode *n);
#line 263 "emit/extents.k"
bool emit_extents_handles_column(const KAst *ast, const KIsland *is);
#line 273 "emit/extents.k"
bool emit_extents_column_set(const KAst *ast, const KIsland *is, char *out, size_t cap, size_t *len, size_t *close_tok);
#line 304 "emit/extents.k"
void emit_extents_edits_column(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);

#endif /* EMIT_EMIT_EXTENTS_H */
