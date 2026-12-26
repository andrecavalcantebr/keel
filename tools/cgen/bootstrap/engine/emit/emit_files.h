/* emit/emit_files.h — generated from emit/files.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_FILES_H
#define EMIT_EMIT_FILES_H

#include "emit/emit_files.type.h"

#line 248 "emit/files.k"
void emit_files_instance_h(Emit *e);
#line 252 "emit/files.k"
void emit_files_instance_c(Emit *e);
#line 394 "emit/files.k"
const char *emit_files_limit_text(size_t code);
#line 420 "emit/files.k"
void emit_files_say_refusal(Emit *e, KEmitRefusal *r);
#line 431 "emit/files.k"
size_t emit_files_file(const KAst *ast, keel_slice_char mod_name, keel_slice_char src_path,
                   KEmitFile which, KEmitOptions opt, keel_slice_char out);

#endif /* EMIT_EMIT_FILES_H */
