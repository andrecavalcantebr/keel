/*
   FILE: ast_types.h
   DESC: A source-backed syntax tree for the file-level part of keel
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* A source-backed syntax tree for the file-level part of keel (tree.k). Token indexes are
 * half-open. Source and token storage outlive the tree. */
#ifndef CGEN_ENGINE_AST_TYPES_H
#define CGEN_ENGINE_AST_TYPES_H

#include "engine/lexer/lexer.h"
#include "engine/loader.h"

typedef tree_KAst KAst;

/* Both passes return the required count. A NULL/zero output only counts. */
size_t k_lexemes(keel_slice_char source, KLexeme *out, size_t cap,
                 KDiagnosticSink *diagnostics);

#endif
