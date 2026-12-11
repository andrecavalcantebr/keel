/* emit/emit_uses.h — generated from emit/uses.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_USES_H
#define EMIT_EMIT_USES_H

#include "emit/emit_uses.type.h"

#line 182 "emit/uses.k"
bool emit_uses_foreign_island(const KAst *ast, const KIsland *is);
#line 298 "emit/uses.k"
bool emit_uses_handles_use(const KAst *ast, const KIsland *is);
#line 326 "emit/uses.k"
bool emit_uses_handles_implicit_init(const KAst *ast, const KIsland *is);
#line 334 "emit/uses.k"
bool emit_uses_handles_ref(const KAst *ast, const KIsland *is);
#line 338 "emit/uses.k"
void emit_uses_edits_uses(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 470 "emit/uses.k"
int emit_uses_range_use(const KAst *ast, size_t i, KRangeUse *r);
#line 503 "emit/uses.k"
void emit_uses_h_forward_decls(Emit *e);
#line 551 "emit/uses.k"
void emit_uses_h_type_includes(Emit *e);
#line 632 "emit/uses.k"
void emit_uses_use_includes(Emit *e);
#line 696 "emit/uses.k"
bool emit_uses_h_body_includes(Emit *e);
#line 747 "emit/uses.k"
void emit_uses_type_h_includes(Emit *e);
#line 785 "emit/uses.k"
void emit_uses_instance_type_includes(Emit *e);

#endif /* EMIT_EMIT_USES_H */
