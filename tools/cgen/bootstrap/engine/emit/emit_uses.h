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
#line 357 "emit/uses.k"
void emit_uses_edits_uses(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 490 "emit/uses.k"
int emit_uses_range_use(const KAst *ast, size_t i, KRangeUse *r);
#line 533 "emit/uses.k"
void emit_uses_h_forward_decls(Emit *e);
#line 817 "emit/uses.k"
void emit_uses_h_type_includes(Emit *e);
#line 926 "emit/uses.k"
void emit_uses_unit_includes(Emit *e, Includes *s, const char *self, size_t sl);
#line 972 "emit/uses.k"
void emit_uses_sort_includes(Includes *s);
#line 985 "emit/uses.k"
void emit_uses_use_includes(Emit *e);
#line 1006 "emit/uses.k"
bool emit_uses_h_body_includes(Emit *e);
#line 1016 "emit/uses.k"
bool emit_uses_type_h_includes(Emit *e);
#line 1027 "emit/uses.k"
void emit_uses_instance_field_types(Emit *e, int pass, bool *ahead);
#line 1043 "emit/uses.k"
void emit_uses_instance_type_includes(Emit *e);

#endif /* EMIT_EMIT_USES_H */
