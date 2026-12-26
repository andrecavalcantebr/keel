/* emit/emit_use_paths.h — generated from emit/use_paths.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_USE_PATHS_H
#define EMIT_EMIT_USE_PATHS_H

#include "emit/emit_use_paths.type.h"

#line 98 "emit/use_paths.k"
size_t emit_use_paths_header_of_instance(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap);
#line 214 "emit/use_paths.k"
size_t emit_use_paths_declared_ahead(const KAst *ast, const char *sym, size_t len, char *out, size_t cap);
#line 250 "emit/use_paths.k"
size_t emit_use_paths_header_of_module(const KAst *ast, const KModule *owner, const char *sym, size_t len,
                             const char *ext, char *path, size_t cap);
#line 330 "emit/use_paths.k"
size_t emit_use_paths_header_of(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap);
#line 334 "emit/use_paths.k"
void emit_use_paths_raw_include(Emit *e, const char *path, size_t len);
#line 340 "emit/use_paths.k"
bool emit_use_paths_add_include(Includes *s, const char *path, size_t len);
#line 352 "emit/use_paths.k"
size_t emit_use_paths_own_type_path(const Emit *e, char *path, size_t cap);
#line 360 "emit/use_paths.k"
size_t emit_use_paths_import_rank(const KAst *ast, const char *sym, size_t len);
#line 385 "emit/use_paths.k"
bool emit_use_paths_plain_arg(const Emit *e, const char *sym, size_t len);
#line 392 "emit/use_paths.k"
size_t emit_use_paths_arg_header(const Emit *e, const char *sym, size_t len, const char *ext, char *path, size_t cap);
#line 404 "emit/use_paths.k"
bool emit_use_paths_own_instance(const Emit *e, const char *sym, size_t len);
#line 412 "emit/use_paths.k"
bool emit_use_paths_sym_is_tags_named(const KAst *ast, const char *sym, size_t len, const char *written, size_t wlen);

#endif /* EMIT_EMIT_USE_PATHS_H */
