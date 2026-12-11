/*
   FILE: islands_types.h
   DESC: Types of the island pass
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
#ifndef CGEN_ENGINE_ISLANDS_TYPES_H
#define CGEN_ENGINE_ISLANDS_TYPES_H
#include "engine/ast.h"

/* The islands of one instance of the generic module `generic` (codegen design §7):
   the functions that name a binder or the module's modifier, walked as the
   instance reads them — a binder is its argument, the modifier written bare is
   the instance. `self` is the generic's module; `symbol` the instance's C symbol;
   `arg` the C symbols of the type arguments, in the order of the `module` line.
   Fills ast->islands and ast->island_text as parser_islands_collect does; the caller
   empties them before the next instance. Diagnostics go to `diag`, which the
   caller may drop: the generic was checked as a template. */
typedef struct {
    const KModule *self;
    keel_slice_char symbol, modifier;
    size_t argc;
    keel_slice_char arg[8];
    /* a function over a protocol (backend §5.19): set to its name, the walk reads
       the functions of that name in `generic` over the concrete type above —
       `self` is then the concrete type's module, `symbol` its own symbol */
    keel_slice_char proto_fn;
} KIslandInstance;

#endif
