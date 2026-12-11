/*
   FILE: parser.h
   DESC: The parser's facade: the types (parser_types.h) and the generated
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Oct, 2026
   LICENSE: GPL v3
 */
/* engine/parser/parser.h — the parser's facade: the types (parser_types.h) and the generated
 * headers of the parser's keel modules. Code that includes it keeps working; the new .k
 * modules include parser_types.h instead (an import_c of this header would be a cycle). */
#ifndef CGEN_ENGINE_PARSER_H
#define CGEN_ENGINE_PARSER_H

#include "engine/parser/parser_types.h"
#include "engine/parser/parser_scan.h"        /* generated: module parser.scan */
#include "engine/parser/parser_header.h"      /* generated: module parser.header */
#include "engine/parser/parser_declarator.h"  /* generated: module parser.declarator */
#include "engine/parser/parser_decls.h"       /* generated: module parser.decls */
#include "engine/parser/parser_delimiters.h"  /* generated: module parser.delimiters */
#include "engine/parser/parser_dump.h"        /* generated: module parser.dump */
#include "engine/parser/parser_keel.h"        /* generated: module parser.keel */

#endif /* CGEN_ENGINE_PARSER_H */
