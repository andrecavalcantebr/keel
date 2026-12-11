/* ast.h — generated from ast.k by cgen, C11 profile. */
#ifndef AST_H
#define AST_H

#include "ast.type.h"

#line 488 "ast.k"
bool ast_parse_headers(KAst *a);
#line 491 "ast.k"
bool ast_collect(KAst *a, KSymbolTable *symbols);
#line 497 "ast.k"
bool ast_parse(KAst *a);
#line 515 "ast.k"
size_t ast_decl_slots(const KAst *a);
#line 525 "ast.k"
void ast_index_decls(KAst *a, size_t *slots, size_t n);
#line 539 "ast.k"
const KAstNode *ast_decl_named(const KAst *a, const char *name, size_t len);

#endif /* AST_H */
