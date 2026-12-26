/* emit/emit_common.h — generated from emit/common.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_COMMON_H
#define EMIT_EMIT_COMMON_H

#include "emit/emit_common.type.h"

#line 21 "emit/common.k"
bool emit_common_detail_of(const KAst *ast, const KIsland *is, Detail *d);
#line 47 "emit/common.k"
bool emit_common_const_declared(const KAst *ast, size_t from, size_t at);
#line 67 "emit/common.k"
bool emit_common_array_dim0(const KAst *ast, size_t tok, const char **p, size_t *len, bool *binder);
#line 126 "emit/common.k"
bool emit_common_own_declaration(const Emit *e, const char *sym, size_t len);
#line 142 "emit/common.k"
bool emit_common_type_symbol(const KAst *ast, const char *spelled, size_t len, const char **sym, size_t *sym_len);
#line 154 "emit/common.k"
bool emit_common_type_island_at(const KAst *ast, size_t at, const char **sym, size_t *sym_len);
#line 165 "emit/common.k"
bool emit_common_type_by_value(const KAst *ast, const char *sym, size_t len);

#endif /* EMIT_EMIT_COMMON_H */
