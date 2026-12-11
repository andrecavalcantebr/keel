/* emit/emit_decls.h — generated from emit/decls.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_DECLS_H
#define EMIT_EMIT_DECLS_H

#include "emit/emit_decls.type.h"

#line 16 "emit/decls.k"
bool emit_decls_is_pub_inline(const KAst *ast, const KAstNode *n);
#line 42 "emit/decls.k"
bool emit_decls_decl_edits(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 200 "emit/decls.k"
void emit_decls_emit_import(Emit *e, const KAstNode *n, size_t a);
#line 216 "emit/decls.k"
void emit_decls_emit_proto(Emit *e, const KAstNode *n);
#line 240 "emit/decls.k"
void emit_decls_emit_extern(Emit *e, size_t i, const KAstNode *aggregate);
#line 306 "emit/decls.k"
void emit_decls_emit_constexpr_c11(Emit *e, const KAstNode *n);
#line 348 "emit/decls.k"
bool emit_decls_extern_c_type_h(const KAst *ast, const KAstNode *n);
#line 353 "emit/decls.k"
bool emit_decls_extern_c_priv(const KAst *ast, const KAstNode *n);
#line 359 "emit/decls.k"
void emit_decls_extern_c_lines(const Emit *e, const KAstNode *n, size_t *a, size_t *b);
#line 367 "emit/decls.k"
bool emit_decls_extern_c_inline(const KAst *ast, const KAstNode *n);
#line 374 "emit/decls.k"
void emit_decls_extern_c_text(Emit *e, const KAstNode *n);
#line 386 "emit/decls.k"
bool emit_decls_handles_import_c(const KAst *ast, const KAstNode *n);
#line 403 "emit/decls.k"
bool emit_decls_handles_type(const KAst *ast, const KAstNode *n, const KAstNode *prev);
#line 415 "emit/decls.k"
bool emit_decls_handles_tags(const KAst *ast, const KAstNode *n);
#line 430 "emit/decls.k"
bool emit_decls_handles_constexpr(const KAst *ast, const KAstNode *n);
#line 439 "emit/decls.k"
bool emit_decls_handles_variable(const KAst *ast, const KAstNode *n);
#line 466 "emit/decls.k"
bool emit_decls_handles_extern_c(const Emit *e, const KAstNode *n);
#line 485 "emit/decls.k"
bool emit_decls_handles_function(const Emit *e, const KAstNode *n);
#line 498 "emit/decls.k"
bool emit_decls_uses_share(const Emit *e);

#endif /* EMIT_EMIT_DECLS_H */
