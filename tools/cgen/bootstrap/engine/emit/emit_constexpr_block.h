/* emit/emit_constexpr_block.h — generated from emit/constexpr_block.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_CONSTEXPR_BLOCK_H
#define EMIT_EMIT_CONSTEXPR_BLOCK_H

#include "emit/emit_constexpr_block.type.h"

#line 113 "emit/constexpr_block.k"
void emit_constexpr_block_edits_constblock(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 168 "emit/constexpr_block.k"
bool emit_constexpr_block_handles_constblock(const KAst *ast, const KIsland *is);
#line 173 "emit/constexpr_block.k"
void emit_constexpr_block_pre_lines_constblock(Emit *e, size_t ln, size_t a, size_t b);
#line 177 "emit/constexpr_block.k"
void emit_constexpr_block_post_lines_constblock(Emit *e, size_t ln, size_t a, size_t b);
#line 184 "emit/constexpr_block.k"
bool emit_constexpr_block_supported_constblock(const Emit *e, const KAstNode *fn);

#endif /* EMIT_EMIT_CONSTEXPR_BLOCK_H */
