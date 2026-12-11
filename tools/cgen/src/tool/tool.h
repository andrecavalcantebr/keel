/*
   FILE: tool.h
   DESC: Facade of the tool: types plus the generated headers
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Sep, 2026
   LICENSE: GPL v3
 */
/* tool/tool.h — fachada da ferramenta. Os tipos estão em tool_types.h; as funções são
   os módulos keel de src/tool, e seus cabeçalhos gerados vêm de gen-k/tool (-I gen-k/tool).
   Um `.k` não inclui esta fachada (ciclo de inclusão): importa tool/tool_types.h. */
#ifndef CGEN_TOOL_H
#define CGEN_TOOL_H
#include "tool/tool_types.h"
#include "paths.h"
#include "output.h"
#include "report.h"
#include "read_source.h"
#include "roots.h"
#include "base_resolve.h"
#include "match_option.h"
#include "instance_use.h"
#include "run_cc.h"
#include "stop_lex.h"
#include "stop_parse.h"
#include "stop_gen.h"
#include "loading.h"
#endif
