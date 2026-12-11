/* emit/emit_roles.h — generated from emit/roles.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_ROLES_H
#define EMIT_EMIT_ROLES_H

#include "emit/emit_roles.type.h"

#line 71 "emit/roles.k"
size_t emit_roles_param_count(const KAst *ast, const KAstNode *fn);
#line 73 "emit/roles.k"
bool emit_roles_name_overloaded(const KAst *ast, const char *name, size_t len);
#line 88 "emit/roles.k"
size_t emit_roles_arity_suffix(const KAst *ast, const KAstNode *fn, char *out);
#line 103 "emit/roles.k"
bool emit_roles_nodiscard(const KAst *ast, const KAstNode *fn);
#line 146 "emit/roles.k"
void emit_roles_edits_roles(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 275 "emit/roles.k"
void emit_roles_edits_range_check(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);

#endif /* EMIT_EMIT_ROLES_H */
