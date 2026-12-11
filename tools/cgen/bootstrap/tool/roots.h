/* roots.h — generated from roots.k by cgen, C11 profile. */
#ifndef ROOTS_H
#define ROOTS_H

#include "roots.type.h"

#line 13 "roots.k"
bool roots_source_under_root(const char *source, const char *root);
#line 24 "roots.k"
bool roots_source_in_several(const char *source, const char *const *roots, int root_count);

#endif /* ROOTS_H */
