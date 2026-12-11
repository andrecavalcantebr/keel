/* emit/emit_shared.h — generated from emit/shared.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_SHARED_H
#define EMIT_EMIT_SHARED_H

#include "emit/emit_shared.type.h"

#line 11 "emit/shared.k"
KToken emit_shared_tok(const KAst *ast, size_t i);
#line 14 "emit/shared.k"
size_t emit_shared_tok_off(const KAst *ast, size_t i);
size_t emit_shared_tok_end(const KAst *ast, size_t i);
#line 18 "emit/shared.k"
size_t emit_shared_first_tok_from(const KAst *ast, size_t lo, size_t hi, size_t off);
#line 25 "emit/shared.k"
size_t emit_shared_first_off(const Emit *e, const KAstNode *n);
size_t emit_shared_last_end(const Emit *e, const KAstNode *n);
#line 28 "emit/shared.k"
bool emit_shared_text_is(KToken t, const char *s);
#line 35 "emit/shared.k"
bool emit_shared_is_visibility(KToken t);
bool emit_shared_is_keel(keel_slice_char m);
#line 38 "emit/shared.k"
size_t emit_shared_line_start(const Emit *e, size_t off);
#line 43 "emit/shared.k"
size_t emit_shared_line_end(const Emit *e, size_t off);
#line 51 "emit/shared.k"
size_t emit_shared_line_at(Emit *e, size_t off);
#line 62 "emit/shared.k"
void emit_shared_limit(Emit *e, size_t code);
#line 69 "emit/shared.k"
void emit_shared_note_cap(Emit *e, const char *text);
const char *emit_shared_take_cap(Emit *e);
#line 72 "emit/shared.k"
void emit_shared_refuse(Emit *e, size_t at_tok, const char *what);
#line 77 "emit/shared.k"
void emit_shared_put_bytes(Emit *e, const char *p, size_t len);
#line 85 "emit/shared.k"
void emit_shared_put_mangled(Emit *e, size_t name_tok, bool is_type);
#line 104 "emit/shared.k"
void emit_shared_push_edit(Emit *e, Edit *ed, size_t *cnt, Edit x);
#line 110 "emit/shared.k"
void emit_shared_push_in_line(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, Edit x);
#line 115 "emit/shared.k"
void emit_shared_drop_edits(Edit *ed, size_t *cnt, size_t lo, size_t hi);
#line 122 "emit/shared.k"
bool emit_shared_declares_value(KAstKind k);
#line 130 "emit/shared.k"
const KAstNode *emit_shared_declared_at(const Emit *e, size_t i);
#line 150 "emit/shared.k"
bool emit_shared_named_island_at(const KAst *ast, size_t i);
#line 160 "emit/shared.k"
void emit_shared_sort_edits(Edit *ed, size_t from, size_t cnt);
#line 169 "emit/shared.k"
char *emit_shared_scratch(Emit *e, size_t n);
#line 179 "emit/shared.k"
void emit_shared_put_source(Emit *e, size_t a, size_t b);
#line 208 "emit/shared.k"
void emit_shared_continue_from(Emit *e, size_t n0);
#line 223 "emit/shared.k"
void emit_shared_put_continued(Emit *e, size_t tok_a, size_t tok_b);
#line 229 "emit/shared.k"
void emit_shared_put_range(Emit *e, size_t tok_a, size_t tok_b);
#line 271 "emit/shared.k"
size_t emit_shared_nodes_from(Emit *e, size_t a);
#line 284 "emit/shared.k"
bool emit_shared_node_past(const Emit *e, const KAstNode *n, size_t b);
#line 288 "emit/shared.k"
bool emit_shared_overlaps(const Emit *e, const KAstNode *n, size_t a, size_t b);
#line 303 "emit/shared.k"
size_t emit_shared_capture_ordinal(const KAst *ast, const KAstNode *fn, size_t at_tok);
#line 314 "emit/shared.k"
size_t emit_shared_aggregate_declarators(const KAst *ast, const KAstNode *ty);
#line 327 "emit/shared.k"
void emit_shared_put_aggregate_ref(Emit *e, const KAstNode *ty);

#endif /* EMIT_EMIT_SHARED_H */
