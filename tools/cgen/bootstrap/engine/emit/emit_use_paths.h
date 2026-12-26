/* emit/emit_use_paths.h — generated from emit/use_paths.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_USE_PATHS_H
#define EMIT_EMIT_USE_PATHS_H

#include "emit/emit_use_paths.type.h"

#line 98 "emit/use_paths.k"
size_t emit_use_paths_header_of_instance(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap);
#line 178 "emit/use_paths.k"
size_t emit_use_paths_declared_ahead(const KAst *ast, const char *sym, size_t len, char *out, size_t cap);
#line 211 "emit/use_paths.k"
size_t emit_use_paths_header_of_module(const KAst *ast, const KModule *owner, const char *sym, size_t len,
                             const char *ext, char *path, size_t cap);
#line 291 "emit/use_paths.k"
size_t emit_use_paths_header_of(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap);
#line 295 "emit/use_paths.k"
void emit_use_paths_raw_include(Emit *e, const char *path, size_t len);
#line 301 "emit/use_paths.k"
bool emit_use_paths_add_include(Includes *s, const char *path, size_t len);
#line 313 "emit/use_paths.k"
size_t emit_use_paths_own_type_path(const Emit *e, char *path, size_t cap);
#line 321 "emit/use_paths.k"
size_t emit_use_paths_import_rank(const KAst *ast, const char *sym, size_t len);
#line 346 "emit/use_paths.k"
bool emit_use_paths_plain_arg(const Emit *e, const char *sym, size_t len);
#line 353 "emit/use_paths.k"
size_t emit_use_paths_arg_header(const Emit *e, const char *sym, size_t len, const char *ext, char *path, size_t cap);
#line 365 "emit/use_paths.k"
bool emit_use_paths_own_instance(const Emit *e, const char *sym, size_t len);
#line 373 "emit/use_paths.k"
bool emit_use_paths_sym_is_tags_named(const KAst *ast, const char *sym, size_t len, const char *written, size_t wlen);

#endif /* EMIT_EMIT_USE_PATHS_H */
