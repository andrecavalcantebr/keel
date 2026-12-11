/* loading.type.h — generated from loading.k by cgen, C11 profile. */
#ifndef LOADING_TYPE_H
#define LOADING_TYPE_H

#include "keel.type.h"

#line 14 "loading.k"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <strings.h>
#include "tool/tool_types.h"
#include "tool/cli_limits.h"
#include "engine/instances.h"
#include "engine/islands.h"
#include "engine/names.h"
#include "engine/parser/parser.h"
#include "keel/keel_buffer_char.type.h"
#line 29 "loading.k"
typedef enum { CGEN_PENDING, CGEN_DONE, CGEN_FAILED } loading_CgenModState;
typedef struct loading_CgenModuleEntry {
    struct loading_CgenModuleEntry *next;
    string path;
    loading_CgenModState state;
    KModule module;
    KAst ast;
    KSymbolTable symbols;
    KSymbol *exports;
} loading_CgenModuleEntry;
typedef struct loading_CgenTool {
    keel_arena *arena;
    const char *roots[CGEN_SEARCH_ROOTS_CAP];
    int root_count;
    KDiagnosticSink *diag;
    bool for_generation;
    loading_CgenModuleEntry *mods;
    loading_CgenModuleEntry *active;
    const char *entry;
} loading_CgenTool;

#endif /* LOADING_TYPE_H */
