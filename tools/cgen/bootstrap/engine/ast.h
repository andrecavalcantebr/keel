/* ast.h — generated from ast.k by cgen, C11 profile. */
#ifndef AST_H
#define AST_H

#include "ast.type.h"

#line 477 "ast.k"
bool ast_parse_headers(KAst *a);
#line 480 "ast.k"
bool ast_collect(KAst *a, KSymbolTable *symbols);
#line 486 "ast.k"
bool ast_parse(KAst *a);
#line 504 "ast.k"
size_t ast_decl_slots(const KAst *a);
#line 514 "ast.k"
void ast_index_decls(KAst *a, size_t *slots, size_t n);
#line 528 "ast.k"
const KAstNode *ast_decl_named(const KAst *a, const char *name, size_t len);

#endif /* AST_H */
