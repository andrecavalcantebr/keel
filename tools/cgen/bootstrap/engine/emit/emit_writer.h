/* emit/emit_writer.h — generated from emit/writer.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_WRITER_H
#define EMIT_EMIT_WRITER_H

#include "emit/emit_writer.type.h"

#line 35 "emit/writer.k"
void emit_writer_init(KWriter *w, keel_slice_char out, keel_slice_char src_path, bool line_on);
#line 48 "emit/writer.k"
void emit_writer_raw(KWriter *w, keel_slice_char text);
#line 61 "emit/writer.k"
bool emit_writer_at(KWriter *w, size_t src_line, keel_slice_char text);
#line 90 "emit/writer.k"
size_t emit_writer_len(const KWriter *w);

#endif /* EMIT_EMIT_WRITER_H */
