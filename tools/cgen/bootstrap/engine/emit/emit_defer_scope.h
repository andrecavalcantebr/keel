/* emit/emit_defer_scope.h — generated from emit/defer_scope.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_DEFER_SCOPE_H
#define EMIT_EMIT_DEFER_SCOPE_H

#include "emit/emit_defer_scope.type.h"

#line 20 "emit/defer_scope.k"
bool emit_defer_scope_word_like(const KAst *ast, size_t i);
#line 27 "emit/defer_scope.k"
bool emit_defer_scope_same_text(KToken a, KToken b);
#line 32 "emit/defer_scope.k"
size_t emit_defer_scope_close_square(const KAst *ast, size_t open);
#line 42 "emit/defer_scope.k"
const KAstNode *emit_defer_scope_fn_of(const KAst *ast, size_t tok);
#line 66 "emit/defer_scope.k"
size_t emit_defer_scope_block_open(const KAst *ast, size_t from, size_t lo);
#line 82 "emit/defer_scope.k"
size_t emit_defer_scope_block_close(const KAst *ast, size_t open);
#line 115 "emit/defer_scope.k"
size_t emit_defer_scope_exit_target(const KAst *ast, const KAstNode *fn, size_t p, bool want_switch);
#line 128 "emit/defer_scope.k"
bool emit_defer_scope_at_fn_scope(const KAst *ast, const KAstNode *fn, size_t j);
#line 137 "emit/defer_scope.k"
size_t emit_defer_scope_goto_target(const KAst *ast, const KAstNode *fn, size_t g);
#line 162 "emit/defer_scope.k"
KEmJump emit_defer_scope_jump_target(const KAst *ast, const KAstNode *fn, size_t token);
#line 185 "emit/defer_scope.k"
KEmExit emit_defer_scope_lowered_exit(const KAst *ast, const KAstNode *fn,
                          const Edit *ed, size_t count, size_t token);

#endif /* EMIT_EMIT_DEFER_SCOPE_H */
