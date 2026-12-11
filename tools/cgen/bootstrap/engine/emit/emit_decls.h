/* emit/emit_decls.h — generated from emit/decls.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_DECLS_H
#define EMIT_EMIT_DECLS_H

#include "emit/emit_decls.type.h"

#line 26 "emit/decls.k"
bool emit_decls_is_pub_inline(const KAst *ast, const KAstNode *n);
#line 52 "emit/decls.k"
bool emit_decls_decl_edits(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 210 "emit/decls.k"
void emit_decls_emit_import(Emit *e, const KAstNode *n, size_t a);
#line 226 "emit/decls.k"
void emit_decls_emit_proto(Emit *e, const KAstNode *n);
#line 250 "emit/decls.k"
void emit_decls_emit_extern(Emit *e, size_t i, const KAstNode *aggregate);
#line 316 "emit/decls.k"
void emit_decls_emit_constexpr_c11(Emit *e, const KAstNode *n);
#line 358 "emit/decls.k"
bool emit_decls_extern_c_type_h(const KAst *ast, const KAstNode *n);
#line 363 "emit/decls.k"
bool emit_decls_extern_c_priv(const KAst *ast, const KAstNode *n);
#line 369 "emit/decls.k"
void emit_decls_extern_c_lines(const Emit *e, const KAstNode *n, size_t *a, size_t *b);
#line 377 "emit/decls.k"
bool emit_decls_extern_c_inline(const KAst *ast, const KAstNode *n);
#line 384 "emit/decls.k"
void emit_decls_extern_c_text(Emit *e, const KAstNode *n);
#line 396 "emit/decls.k"
bool emit_decls_handles_import_c(const KAst *ast, const KAstNode *n);
#line 413 "emit/decls.k"
bool emit_decls_handles_type(const KAst *ast, const KAstNode *n, const KAstNode *prev);
#line 425 "emit/decls.k"
bool emit_decls_handles_tags(const KAst *ast, const KAstNode *n);
#line 440 "emit/decls.k"
bool emit_decls_handles_constexpr(const KAst *ast, const KAstNode *n);
#line 449 "emit/decls.k"
bool emit_decls_handles_variable(const KAst *ast, const KAstNode *n);
#line 476 "emit/decls.k"
bool emit_decls_handles_extern_c(const Emit *e, const KAstNode *n);
#line 495 "emit/decls.k"
bool emit_decls_handles_function(const Emit *e, const KAstNode *n);
#line 508 "emit/decls.k"
bool emit_decls_uses_share(const Emit *e);
#line 526 "emit/decls.k"
bool emit_decls_skip(const Emit *e, const KAstNode *n);

#endif /* EMIT_EMIT_DECLS_H */
