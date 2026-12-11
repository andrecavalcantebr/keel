/* parser/parser_decls.h — generated from parser/decls.k by cgen, C11 profile. */
#ifndef PARSER_PARSER_DECLS_H
#define PARSER_PARSER_DECLS_H

#include "parser/parser_decls.type.h"

#line 19 "parser/decls.k"
bool parser_decls_decl_keel(KLexer *lx, KToken first, KSymbolTable *symtab,
                       KKeelDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out);
#line 59 "parser/decls.k"
bool parser_decls_decl_constexpr(KLexer *lx, KSymbolTable *symtab,
                           KConstexprDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out);
#line 105 "parser/decls.k"
const char *parser_decls_limit_hit(void);
#line 120 "parser/decls.k"
bool parser_decls_decl_typedef(KLexer *lx, KToken typedef_kw, KSymbolTable *symtab,
                          KTypedefDecl *out, KToken *next_out,
                          TKPpKind *next_pp_kind_out);
#line 187 "parser/decls.k"
bool parser_decls_decl_array(KLexer *lx, KToken array_kw, KSymbolTable *symtab,
                        KArrayDecl *out, KToken *next_out,
                        TKPpKind *next_pp_kind_out);
#line 257 "parser/decls.k"
bool parser_decls_struct_decl(KLexer *lx, KToken struct_or_union_kw, KSymbolTable *symtab,
                         KStructDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out);
#line 303 "parser/decls.k"
bool parser_decls_tags_decl(KLexer *lx, KToken tags_kw, KSymbolTable *symtab,
                       KTagsDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out);
#line 361 "parser/decls.k"
bool parser_decls_modifier_decl(KLexer *lx, int module_arity,
                          KSymbolTable *symtab, KModifierDecl *out,
                          KToken *next_out, TKPpKind *next_pp_kind_out);
#line 413 "parser/decls.k"
bool parser_decls_extent_decl(KLexer *lx, KToken extent_kw, KSymbolTable *symtab,
                         KExtentDecl *out, KToken *next_out,
                         TKPpKind *next_pp_kind_out);
#line 449 "parser/decls.k"
KRole parser_decls_token_role(KToken t);
#line 542 "parser/decls.k"
bool parser_decls_decl_protocol(KLexer *lx, KToken protocol_kw, KSymbolTable *symtab,
                          KProtocolDecl *out, KToken *next_out, TKPpKind *next_pp_kind_out);
#line 594 "parser/decls.k"
void parser_decls_extern_c_decl(KLexer *lx, KExternCDecl *out,
                     KToken *next_out, TKPpKind *next_pp_kind_out);

#endif /* PARSER_PARSER_DECLS_H */
