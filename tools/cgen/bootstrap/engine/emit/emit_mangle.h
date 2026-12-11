/* emit/emit_mangle.h — generated from emit/mangle.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_MANGLE_H
#define EMIT_EMIT_MANGLE_H

#include "emit/emit_mangle.type.h"

#line 50 "emit/mangle.k"
size_t emit_mangle_module_name(keel_slice_char mod, keel_slice_char out);
#line 63 "emit/mangle.k"
size_t emit_mangle_decl(keel_slice_char mod, keel_slice_char name, bool is_type, keel_slice_char out);
#line 82 "emit/mangle.k"
size_t emit_mangle_path(keel_slice_char mod, const char *ext, keel_slice_char out);
#line 98 "emit/mangle.k"
size_t emit_mangle_instance_path(keel_slice_char mod, keel_slice_char symbol, const char *ext, keel_slice_char out);
#line 113 "emit/mangle.k"
size_t emit_mangle_guard(keel_slice_char file, keel_slice_char out);
#line 126 "emit/mangle.k"
size_t emit_mangle_entry(keel_slice_char mod, keel_slice_char out);

#endif /* EMIT_EMIT_MANGLE_H */
