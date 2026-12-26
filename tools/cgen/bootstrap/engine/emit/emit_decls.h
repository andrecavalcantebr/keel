/* emit/emit_decls.h — generated from emit/decls.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_DECLS_H
#define EMIT_EMIT_DECLS_H

#include "emit/emit_decls.type.h"

#line 26 "emit/decls.k"
bool emit_decls_is_pub_inline(const KAst *ast, const KAstNode *n);
#line 52 "emit/decls.k"
bool emit_decls_decl_edits(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 216 "emit/decls.k"
void emit_decls_emit_import(Emit *e, const KAstNode *n, size_t a);
#line 232 "emit/decls.k"
void emit_decls_emit_proto(Emit *e, const KAstNode *n);
#line 256 "emit/decls.k"
void emit_decls_emit_extern(Emit *e, size_t i, const KAstNode *aggregate);
#line 322 "emit/decls.k"
void emit_decls_emit_constexpr_c11(Emit *e, const KAstNode *n);
#line 364 "emit/decls.k"
bool emit_decls_extern_c_type_h(const KAst *ast, const KAstNode *n);
#line 369 "emit/decls.k"
bool emit_decls_extern_c_priv(const KAst *ast, const KAstNode *n);
#line 375 "emit/decls.k"
void emit_decls_extern_c_lines(const Emit *e, const KAstNode *n, size_t *a, size_t *b);
#line 383 "emit/decls.k"
bool emit_decls_extern_c_inline(const KAst *ast, const KAstNode *n);
#line 390 "emit/decls.k"
void emit_decls_extern_c_text(Emit *e, const KAstNode *n);
#line 402 "emit/decls.k"
bool emit_decls_handles_import_c(const KAst *ast, const KAstNode *n);
#line 419 "emit/decls.k"
bool emit_decls_handles_type(const KAst *ast, const KAstNode *n, const KAstNode *prev);
#line 431 "emit/decls.k"
bool emit_decls_handles_tags(const KAst *ast, const KAstNode *n);
#line 446 "emit/decls.k"
bool emit_decls_handles_constexpr(const KAst *ast, const KAstNode *n);
#line 455 "emit/decls.k"
bool emit_decls_handles_variable(const KAst *ast, const KAstNode *n);
#line 482 "emit/decls.k"
bool emit_decls_handles_extern_c(const Emit *e, const KAstNode *n);
#line 501 "emit/decls.k"
bool emit_decls_handles_function(const Emit *e, const KAstNode *n);
#line 514 "emit/decls.k"
bool emit_decls_uses_share(const Emit *e);
#line 532 "emit/decls.k"
bool emit_decls_skip(const Emit *e, const KAstNode *n);

#endif /* EMIT_EMIT_DECLS_H */
