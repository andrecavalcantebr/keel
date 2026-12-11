/* emit/emit_arrays.h — generated from emit/arrays.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_ARRAYS_H
#define EMIT_EMIT_ARRAYS_H

#include "emit/emit_arrays.type.h"

#line 243 "emit/arrays.k"
void emit_arrays_edits_array(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 256 "emit/arrays.k"
void emit_arrays_edits_struct_arrays(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 265 "emit/arrays.k"
bool emit_arrays_supported_struct_arrays(const KAst *ast, const KAstNode *n);
#line 274 "emit/arrays.k"
bool emit_arrays_handles_array(const KAst *ast, const KIsland *is);

#endif /* EMIT_EMIT_ARRAYS_H */
