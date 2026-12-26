/* emit/emit_lines.h — generated from emit/lines.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_LINES_H
#define EMIT_EMIT_LINES_H

#include "emit/emit_lines.type.h"

#line 24 "emit/lines.k"
void emit_lines_comment_edits(Emit *e, size_t a, size_t b, Edit *ed, size_t *cnt);
#line 110 "emit/lines.k"
size_t emit_lines_spanned_end(const Emit *e);
#line 112 "emit/lines.k"
void emit_lines_copy_edited(Emit *e, size_t ln, size_t a, size_t b, const Edit *ed, size_t cnt);
#line 149 "emit/lines.k"
void emit_lines_drop_nested(Edit *ed, size_t *cnt);
#line 244 "emit/lines.k"
void emit_lines_emit_line(Emit *e, size_t ln, size_t a, size_t b);
#line 250 "emit/lines.k"
void emit_lines_emit_split(Emit *e, size_t ln, size_t a, size_t b, KEmitFile file);
#line 263 "emit/lines.k"
void emit_lines_emit_opaque_range(Emit *e, size_t a, size_t b);
#line 274 "emit/lines.k"
size_t emit_lines_left_of_line(const Emit *e, size_t written, size_t a, size_t b);
#line 284 "emit/lines.k"
void emit_lines_emit_range(Emit *e, size_t a, size_t b, KEmitFile file);

#endif /* EMIT_EMIT_LINES_H */
