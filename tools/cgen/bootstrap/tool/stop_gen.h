/* stop_gen.h — generated from stop_gen.k by cgen, C11 profile. */
#ifndef STOP_GEN_H
#define STOP_GEN_H

#include "stop_gen.type.h"

#line 35 "stop_gen.k"
int stop_gen_record_sources(void *tool, CgenUnits *units);
#line 435 "stop_gen.k"
int stop_gen_run(keel_arena *arena, const char *path, const char *const *roots, int n,
                        const char *base, const char *dest_dir, const char *profile,
                        const char *const *pass, int pass_n, bool line_on, const char *main_module,
                        const char *lowering, CgenUnits *units);
#line 531 "stop_gen.k"
int stop_gen_run_instance(keel_arena *arena, const char *use, const char *const *roots, int n,
                             const char *base, const char *dest_dir, const char *profile,
                             const char *const *pass, int pass_n, bool line_on, const char *lowering, CgenUnits *units);

#endif /* STOP_GEN_H */
