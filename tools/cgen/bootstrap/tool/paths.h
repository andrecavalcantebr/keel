/* paths.h — generated from paths.k by cgen, C11 profile. */
#ifndef PATHS_H
#define PATHS_H

#include "paths.type.h"

#line 23 "paths.k"
bool paths_normalize(const char *path, char *out, size_t cap);
#line 75 "paths.k"
bool paths_module_name_of(const char *source, const char *root,
                         char *out, size_t cap);
#line 107 "paths.k"
bool paths_module_path(const char *module_name, size_t name_len,
                      const char *root, char *out, size_t cap);

#endif /* PATHS_H */
