/* emit/emit_parallels.h — generated from emit/parallels.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_PARALLELS_H
#define EMIT_EMIT_PARALLELS_H

#include "emit/emit_parallels.type.h"

#line 248 "emit/parallels.k"
bool emit_parallels_handles_parallel(Emit *e, const KIsland *is);
#line 274 "emit/parallels.k"
bool emit_parallels_parallel_worker_target(const KAst *ast, size_t token, KEmJump *out);
#line 311 "emit/parallels.k"
void emit_parallels_edits_parallel(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 467 "emit/parallels.k"
size_t emit_parallels_parallel_cut(const KAst *ast, size_t a, size_t b);
#line 478 "emit/parallels.k"
bool emit_parallels_handles_worker_exit(const KAst *ast, const KIsland *is);
#line 485 "emit/parallels.k"
void emit_parallels_edits_worker_exit(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 530 "emit/parallels.k"
bool emit_parallels_parallel_interrupted(Emit *e, const KIsland *is, size_t a, size_t b, Edit *ed, size_t *cnt);

#endif /* EMIT_EMIT_PARALLELS_H */
