/*
   FILE: tool.h
   DESC: Facade of the tool: types plus the generated headers
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Sep, 2026
   LICENSE: GPL v3
 */
/* tool/tool.h — the tool's facade. The types are in tool_types.h; the functions are
   the keel modules of src/tool, and their generated headers come from gen-k/tool (-I gen-k/tool).
   A `.k` does not include this facade (include cycle): it imports tool/tool_types.h. */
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
