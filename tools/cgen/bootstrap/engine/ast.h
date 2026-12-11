/* ast.h — generated from ast.k by cgen, C11 profile. */
#ifndef AST_H
#define AST_H

#include "ast.type.h"

#line 481 "ast.k"
bool ast_parse_headers(KAst *a);
#line 484 "ast.k"
bool ast_collect(KAst *a, KSymbolTable *symbols);
#line 490 "ast.k"
bool ast_parse(KAst *a);
#line 508 "ast.k"
size_t ast_decl_slots(const KAst *a);
#line 518 "ast.k"
void ast_index_decls(KAst *a, size_t *slots, size_t n);
#line 532 "ast.k"
const KAstNode *ast_decl_named(const KAst *a, const char *name, size_t len);

#endif /* AST_H */
