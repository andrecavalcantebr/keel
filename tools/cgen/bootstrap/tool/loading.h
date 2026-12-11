/* loading.h — generated from loading.k by cgen, C11 profile. */
#ifndef LOADING_H
#define LOADING_H

#include "loading.type.h"

#line 178 "loading.k"
size_t loading_sources(void *v, const char **out, size_t cap);
#line 340 "loading.k"
KLoadResult loading_load(void *v, keel_slice_char name, KModule **out);
#line 364 "loading.k"
KLoadResult loading_load_path(void *v,const char *path,const char *name,KModule **out);
#line 370 "loading.k"
KLoadResult loading_load_text(void *v,const char *label,const char *name,keel_slice_char text,KModule **out);
#line 375 "loading.k"
void loading_init(void *v,keel_arena *arena,const char *const *roots,int n,KDiagnosticSink *diag,KLoader *out);
#line 386 "loading.k"
void loading_for_generation(void *v);
size_t loading_size(void);
void loading_destroy(void *v);
#line 393 "loading.k"
void loading_diagnostics(void *v,const KDiagnosticSink *sink);

#endif /* LOADING_H */
