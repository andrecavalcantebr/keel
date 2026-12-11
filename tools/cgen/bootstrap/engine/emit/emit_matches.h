/* emit/emit_matches.h — generated from emit/matches.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_MATCHES_H
#define EMIT_EMIT_MATCHES_H

#include "emit/emit_matches.type.h"

#line 486 "emit/matches.k"
int emit_matches_match_break_owner(const KAst *ast, const KAstNode *fn, size_t token, size_t *open);
#line 502 "emit/matches.k"
bool emit_matches_handles_match(const KAst *ast, const KIsland *is);
#line 524 "emit/matches.k"
KEmJump emit_matches_jump_target(const KAst *ast, const KAstNode *fn, size_t token);
#line 548 "emit/matches.k"
void emit_matches_edits_match(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);

#endif /* EMIT_EMIT_MATCHES_H */
