/* paths.h — generated from paths.k by cgen, C11 profile. */
#ifndef PATHS_H
#define PATHS_H

#include "paths.type.h"

#line 16 "paths.k"
bool paths_normalize(const char *path, char *out, size_t cap);
#line 68 "paths.k"
bool paths_module_name_of(const char *source, const char *root,
                         char *out, size_t cap);
#line 100 "paths.k"
bool paths_module_path(const char *module_name, size_t name_len,
                      const char *root, char *out, size_t cap);

#endif /* PATHS_H */
