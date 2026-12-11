/*
   FILE: emit.h
   DESC: The API of the module emitter
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Oct, 2026
   LICENSE: GPL v3
 */
/* engine/emit/emit.h — the API of the module emitter (M3, codegen-design §2; backend §4.1,
 * §4.3, §5.8, §6), the one header the tool includes. Its types are in emit_api_types.h; its
 * functions are the generated headers of the two modules of the API: emit.files (the file of
 * a module, its instance's header, and the limit texts) and emit.instances (the instances of a
 * generic module). The calls are the C names of those modules (emit_files_file, ...).
 * One call produces one generated file from the parsed module. Any form it does not lower
 * is K_EMIT_UNSUPPORTED, so a module that needs more is refused instead of mistranslated.
 *
 * Memory: the convention of `parser_dump_tree` and the KWriter: the caller hands an output
 * slice, bytes past its length are counted and dropped, and the return value is the length
 * the file needs (so a first pass with { 0, NULL } measures). Nothing is NUL-terminated.
 * engine/: no I/O, no allocation. */
#ifndef CGEN_ENGINE_EMIT_EMIT_H
#define CGEN_ENGINE_EMIT_EMIT_H
#include "engine/emit/emit_api_types.h"
#include "engine/emit/emit_files.h"       /* generated: module emit.files */
#include "engine/emit/emit_instances.h"   /* generated: module emit.instances */

/* The docs of the API functions (their declarations are in the two generated headers above). */
/* The instance a closure entry of `user` names (its arguments live in the
 * closure's text; the dimensions, in the symbol: `grids_grid_3_f32` is the
 * modifier's name, each dimension and each type argument, backend §2.2).
 * False when the entry is not an instance of a module that has a tree. */
/* The separate identity of a function instantiated over a protocol. */

/* `module` is the declared name with dots ("app.cfg"); `src_path` is the .k
 * path relative to its root, with the extension ("app/cfg.k"), the string the
 * `#line` and the header comment carry. */

/* The .type.h (K_EMIT_TYPE_H) or the .h (K_EMIT_H) of an instance, from the
 * generic module's tree: the modifier, and every verb of the module (§7.2: the
 * instance comes out whole), with the binders replaced by the arguments and the
 * names by the instance's. The file's path is emit_mangle_instance_path. The
 * non-inline `pub` bodies belong to the module that places the instance. */

/* Whether every function of the generic's instances is `pub inline`: the
 * instance's own .c has no body (redundant-instance, cgen design §2.8). */

/* Whether `generic` declares no modifier (`keel.array`): its instance is the
 * family of verbs of its arguments. `verb` is one of them with a single
 * parameter, the container, which a call can name the instance by. */

/* Whether `ast` declares a function `name` over a protocol (backend §5.19). */

/* Whether the module has binders on its `module` line. */

#endif /* CGEN_ENGINE_EMIT_EMIT_H */
