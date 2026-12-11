/* parser/parser_header.h — generated from parser/header.k by cgen, C11 profile. */
#ifndef PARSER_PARSER_HEADER_H
#define PARSER_PARSER_HEADER_H

#include "parser/parser_header.type.h"

#line 17 "parser/header.k"
bool parser_header_module_decl(KLexer *lx, KModuleHeader *out,
                        KToken *next_out, TKPpKind *next_pp_kind_out,
                        bool *capacity_out);
#line 52 "parser/header.k"
bool parser_header_import_decl(KLexer *lx, KImportDecl *out,
                   KToken *next_out, TKPpKind *next_pp_kind_out);
#line 85 "parser/header.k"
bool parser_header_import_c_decl(KLexer *lx, KImportCDecl *out,
                     KToken *next_out, TKPpKind *next_pp_kind_out);
#line 221 "parser/header.k"
bool parser_header_resolve_imports(const KAst *ast, KLoader *loader, KSymbolTable *symtab,
                        KDiagnosticSink *sink);

#endif /* PARSER_PARSER_HEADER_H */
