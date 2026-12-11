/*
   FILE: tool_types.h
   DESC: Types and limits of the tool (units, instance use)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
#ifndef CGEN_TOOL_TYPES_H
#define CGEN_TOOL_TYPES_H
#include "engine/ast.h"
#include "tool/memory.h"
#include "tool/args.h"
/* the translation units a phase hands to the C compiler (cgen-tool-spec §4.3, §4.7) */
#define CGEN_SOURCES_CAP 1024
typedef struct {
    char unit[8192], entry[8192];
    const char *sources[CGEN_SOURCES_CAP];   /* every .k the module reaches by import, the base's too (§4.5) */
    size_t source_count;
} CgenUnits;

/* `--instance`: the use on the command line, as the source of the synthetic module that places it
   (instance_use.k; the loader is the caller's to destroy) */
#define CGEN_USE_CAP 4096
typedef struct {
    char text[3 * CGEN_USE_CAP];
    size_t len;
    KModule *family;           /* a generic without a modifier, named whole (backend §5.2), else NULL */
    keel_slice_char proto_fn;  /* a function over a protocol (backend §5.19), else empty */
} CgenInstanceUse;

#endif /* CGEN_TOOL_TYPES_H */
