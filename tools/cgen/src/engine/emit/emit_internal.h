/*
   FILE: emit_internal.h
   DESC: The facade of engine/emit/ for the C files of the
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Oct, 2026
   LICENSE: GPL v3
 */
/* engine/emit/emit_internal.h — the facade of engine/emit/ for the C files of the
 * directory: the types (emit_types.h) and the generated headers of the modules that
 * are keel (emit.writer, emit.mangle, emit.shared, emit.lines, emit.decls, and the eight
 * construction modules: emit.generic, arrays, rangelit, elses, indexing, subscript, core, supported). The .k
 * modules include emit_types.h, never this header (an import_c of it would be a cycle). */
#ifndef CGEN_ENGINE_EMIT_EMIT_INTERNAL_H
#define CGEN_ENGINE_EMIT_EMIT_INTERNAL_H

#include "engine/emit/emit_types.h"
#include "engine/emit/emit_writer.h"    /* generated: module emit.writer */
#include "engine/emit/emit_mangle.h"    /* generated: module emit.mangle */
#include "engine/emit/emit_shared.h"    /* generated: module emit.shared */
#include "engine/emit/emit_lines.h"     /* generated: module emit.lines */
#include "engine/emit/emit_decls.h"     /* generated: module emit.decls */
#include "engine/emit/emit_generic.h"   /* generated: module emit.generic */
#include "engine/emit/emit_arrays.h"    /* generated: module emit.arrays */
#include "engine/emit/emit_rangelit.h"  /* generated: module emit.rangelit */
#include "engine/emit/emit_elses.h"     /* generated: module emit.elses */
#include "engine/emit/emit_indexing.h"  /* generated: module emit.indexing */
#include "engine/emit/emit_subscript.h" /* generated: module emit.subscript */
#include "engine/emit/emit_core.h"      /* generated: module emit.core */
#include "engine/emit/emit_supported.h" /* generated: module emit.supported */
#include "engine/emit/emit_defer_scope.h" /* generated: module emit.defer_scope */
#include "engine/emit/emit_routine.h"    /* generated: module emit.routine */
#include "engine/emit/emit_use_paths.h" /* generated: module emit.use_paths */
#include "engine/emit/emit_roles.h"     /* generated: module emit.roles */
#include "engine/emit/emit_extents.h"   /* generated: module emit.extents */
#include "engine/emit/emit_constexpr_block.h" /* generated: module emit.constexpr_block */
#include "engine/emit/emit_defers.h"    /* generated: module emit.defers */
#include "engine/emit/emit_matches.h"   /* generated: module emit.matches */
#include "engine/emit/emit_parallels.h" /* generated: module emit.parallels */
#include "engine/emit/emit_common.h"    /* generated: module emit.common */
#include "engine/emit/emit_uses.h"      /* generated: module emit.uses */
#include "engine/emit/emit_traversals.h" /* generated: module emit.traversals */
#include "engine/emit/emit_nodes.h"     /* generated: module emit.nodes */
#include "engine/emit/emit_files.h"     /* generated: module emit.files */
#include "engine/emit/emit_instances.h" /* generated: module emit.instances */

#endif /* CGEN_ENGINE_EMIT_EMIT_INTERNAL_H */
