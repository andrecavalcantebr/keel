/* emit/emit_shared.h — generated from emit/shared.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_SHARED_H
#define EMIT_EMIT_SHARED_H

#include "emit/emit_shared.type.h"

#line 22 "emit/shared.k"
KToken emit_shared_tok(const KAst *ast, size_t i);
#line 25 "emit/shared.k"
size_t emit_shared_tok_off(const KAst *ast, size_t i);
size_t emit_shared_tok_end(const KAst *ast, size_t i);
#line 29 "emit/shared.k"
size_t emit_shared_first_tok_from(const KAst *ast, size_t lo, size_t hi, size_t off);
#line 36 "emit/shared.k"
size_t emit_shared_first_off(const Emit *e, const KAstNode *n);
size_t emit_shared_last_end(const Emit *e, const KAstNode *n);
#line 39 "emit/shared.k"
bool emit_shared_text_is(KToken t, const char *s);
#line 46 "emit/shared.k"
bool emit_shared_is_visibility(KToken t);
bool emit_shared_is_keel(keel_slice_char m);
#line 49 "emit/shared.k"
size_t emit_shared_line_start(const Emit *e, size_t off);
#line 54 "emit/shared.k"
size_t emit_shared_line_end(const Emit *e, size_t off);
#line 62 "emit/shared.k"
size_t emit_shared_line_at(Emit *e, size_t off);
#line 73 "emit/shared.k"
void emit_shared_limit(Emit *e, size_t code);
#line 80 "emit/shared.k"
void emit_shared_note_cap(Emit *e, const char *text);
const char *emit_shared_take_cap(Emit *e);
#line 83 "emit/shared.k"
void emit_shared_refuse(Emit *e, size_t at_tok, const char *what);
#line 88 "emit/shared.k"
void emit_shared_put_bytes(Emit *e, const char *p, size_t len);
#line 96 "emit/shared.k"
void emit_shared_put_mangled(Emit *e, size_t name_tok, bool is_type);
#line 115 "emit/shared.k"
void emit_shared_push_edit(Emit *e, Edit *ed, size_t *cnt, Edit x);
#line 121 "emit/shared.k"
void emit_shared_push_in_line(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, Edit x);
#line 126 "emit/shared.k"
void emit_shared_drop_edits(Edit *ed, size_t *cnt, size_t lo, size_t hi);
#line 133 "emit/shared.k"
bool emit_shared_declares_value(KAstKind k);
#line 141 "emit/shared.k"
const KAstNode *emit_shared_declared_at(const Emit *e, size_t i);
#line 161 "emit/shared.k"
bool emit_shared_named_island_at(const KAst *ast, size_t i);
#line 171 "emit/shared.k"
void emit_shared_sort_edits(Edit *ed, size_t from, size_t cnt);
#line 180 "emit/shared.k"
char *emit_shared_scratch(Emit *e, size_t n);
#line 190 "emit/shared.k"
void emit_shared_put_source(Emit *e, size_t a, size_t b);
#line 219 "emit/shared.k"
void emit_shared_continue_from(Emit *e, size_t n0);
#line 234 "emit/shared.k"
void emit_shared_put_continued(Emit *e, size_t tok_a, size_t tok_b);
#line 240 "emit/shared.k"
void emit_shared_put_range(Emit *e, size_t tok_a, size_t tok_b);
#line 282 "emit/shared.k"
size_t emit_shared_nodes_from(Emit *e, size_t a);
#line 295 "emit/shared.k"
bool emit_shared_node_past(const Emit *e, const KAstNode *n, size_t b);
#line 299 "emit/shared.k"
bool emit_shared_overlaps(const Emit *e, const KAstNode *n, size_t a, size_t b);
#line 314 "emit/shared.k"
size_t emit_shared_capture_ordinal(const KAst *ast, const KAstNode *fn, size_t at_tok);
#line 325 "emit/shared.k"
size_t emit_shared_aggregate_declarators(const KAst *ast, const KAstNode *ty);
#line 338 "emit/shared.k"
void emit_shared_put_aggregate_ref(Emit *e, const KAstNode *ty);
#line 347 "emit/shared.k"
bool emit_shared_tok_is(const KAst *ast, size_t i, const char *s);
#line 351 "emit/shared.k"
bool emit_shared_ident(const KAst *ast, size_t i);
#line 355 "emit/shared.k"
bool emit_shared_opens(const KAst *ast, size_t i);
#line 359 "emit/shared.k"
bool emit_shared_closes(const KAst *ast, size_t i);
#line 364 "emit/shared.k"
size_t emit_shared_closer(const KAst *ast, size_t open, size_t limit);
#line 374 "emit/shared.k"
size_t emit_shared_blanks_after(const KAst *ast, size_t i);
#line 383 "emit/shared.k"
bool emit_shared_extent_at(const KAst *ast, const KAstNode *n, Extent *x);
#line 451 "emit/shared.k"
bool emit_shared_is_extent(const KAst *ast, const KAstNode *n);
#line 457 "emit/shared.k"
bool emit_shared_is_ident(KToken t);
#line 464 "emit/shared.k"
const KAstNode *emit_shared_body_of(const KAst *ast, size_t i, bool closing);
#line 476 "emit/shared.k"
bool emit_shared_cb_parts(const KAst *ast, size_t end, size_t c, CbParts *p);
#line 509 "emit/shared.k"
bool emit_shared_cb_name(const KAst *ast, size_t end, size_t c, char *out, size_t cap, size_t *len);
#line 531 "emit/shared.k"
bool emit_shared_cb_use(const KAst *ast, const KAstNode *fn, size_t u, size_t *decl);
#line 553 "emit/shared.k"
bool emit_shared_constblock_rename(const Emit *e, size_t at, char *out, size_t cap, size_t *len);

#endif /* EMIT_EMIT_SHARED_H */
