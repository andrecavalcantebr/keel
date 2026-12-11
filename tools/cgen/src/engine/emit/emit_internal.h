/* engine/emit/emit_internal.h — the facade of engine/emit/ for the C files of the
 * directory: the types (emit_types.h) and the generated headers of the modules that
 * are keel (emit.writer, emit.mangle, emit.shared, emit.lines, emit.decls). The .k
 * modules include emit_types.h, never this header (an import_c of it would be a cycle). */
#ifndef CGEN_ENGINE_EMIT_EMIT_INTERNAL_H
#define CGEN_ENGINE_EMIT_EMIT_INTERNAL_H

#include "engine/emit/emit_types.h"
#include "engine/emit/emit_writer.h"    /* generated: module emit.writer */
#include "engine/emit/emit_mangle.h"    /* generated: module emit.mangle */
#include "engine/emit/emit_shared.h"    /* generated: module emit.shared */
#include "engine/emit/emit_lines.h"     /* generated: module emit.lines */
#include "engine/emit/emit_decls.h"     /* generated: module emit.decls */

#endif /* CGEN_ENGINE_EMIT_EMIT_INTERNAL_H */
