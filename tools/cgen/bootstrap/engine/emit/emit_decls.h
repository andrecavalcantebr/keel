/* emit/emit_decls.h — generated from emit/decls.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_DECLS_H
#define EMIT_EMIT_DECLS_H

#include "emit/emit_decls.type.h"

#line 14 "emit/decls.k"
bool emit_decls_is_pub_inline(const KAst *ast, const KAstNode *n);
#line 40 "emit/decls.k"
bool emit_decls_decl_edits(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 198 "emit/decls.k"
void emit_decls_emit_import(Emit *e, const KAstNode *n, size_t a);
#line 214 "emit/decls.k"
void emit_decls_emit_proto(Emit *e, const KAstNode *n);
#line 238 "emit/decls.k"
void emit_decls_emit_extern(Emit *e, size_t i, const KAstNode *aggregate);
#line 304 "emit/decls.k"
void emit_decls_emit_constexpr_c11(Emit *e, const KAstNode *n);
#line 346 "emit/decls.k"
bool emit_decls_extern_c_type_h(const KAst *ast, const KAstNode *n);
#line 351 "emit/decls.k"
bool emit_decls_extern_c_priv(const KAst *ast, const KAstNode *n);
#line 357 "emit/decls.k"
void emit_decls_extern_c_lines(const Emit *e, const KAstNode *n, size_t *a, size_t *b);
#line 365 "emit/decls.k"
bool emit_decls_extern_c_inline(const KAst *ast, const KAstNode *n);
#line 372 "emit/decls.k"
void emit_decls_extern_c_text(Emit *e, const KAstNode *n);
#line 384 "emit/decls.k"
bool emit_decls_handles_import_c(const KAst *ast, const KAstNode *n);
#line 401 "emit/decls.k"
bool emit_decls_handles_type(const KAst *ast, const KAstNode *n, const KAstNode *prev);
#line 413 "emit/decls.k"
bool emit_decls_handles_tags(const KAst *ast, const KAstNode *n);
#line 428 "emit/decls.k"
bool emit_decls_handles_constexpr(const KAst *ast, const KAstNode *n);
#line 437 "emit/decls.k"
bool emit_decls_handles_variable(const KAst *ast, const KAstNode *n);
#line 464 "emit/decls.k"
bool emit_decls_handles_extern_c(const Emit *e, const KAstNode *n);
#line 483 "emit/decls.k"
bool emit_decls_handles_function(const Emit *e, const KAstNode *n);

#endif /* EMIT_EMIT_DECLS_H */
