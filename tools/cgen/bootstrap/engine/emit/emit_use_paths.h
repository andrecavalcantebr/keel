/* emit/emit_use_paths.h — generated from emit/use_paths.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_USE_PATHS_H
#define EMIT_EMIT_USE_PATHS_H

#include "emit/emit_use_paths.type.h"

#line 91 "emit/use_paths.k"
size_t emit_use_paths_header_of_instance(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap);
#line 106 "emit/use_paths.k"
size_t emit_use_paths_header_of_module(const KAst *ast, const KModule *owner, const char *sym, size_t len,
                             const char *ext, char *path, size_t cap);
#line 206 "emit/use_paths.k"
size_t emit_use_paths_header_of(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap);
#line 210 "emit/use_paths.k"
void emit_use_paths_raw_include(Emit *e, const char *path, size_t len);
#line 216 "emit/use_paths.k"
bool emit_use_paths_add_include(Includes *s, const char *path, size_t len);
#line 228 "emit/use_paths.k"
size_t emit_use_paths_own_type_path(const Emit *e, char *path, size_t cap);
#line 236 "emit/use_paths.k"
size_t emit_use_paths_import_rank(const KAst *ast, const char *sym, size_t len);
#line 261 "emit/use_paths.k"
bool emit_use_paths_plain_arg(const Emit *e, const char *sym, size_t len);
#line 268 "emit/use_paths.k"
size_t emit_use_paths_arg_header(const Emit *e, const char *sym, size_t len, const char *ext, char *path, size_t cap);
#line 280 "emit/use_paths.k"
bool emit_use_paths_own_instance(const Emit *e, const char *sym, size_t len);
#line 288 "emit/use_paths.k"
bool emit_use_paths_sym_is_tags_named(const KAst *ast, const char *sym, size_t len, const char *written, size_t wlen);

#endif /* EMIT_EMIT_USE_PATHS_H */
