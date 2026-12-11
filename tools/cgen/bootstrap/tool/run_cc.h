/* run_cc.h — generated from run_cc.k by cgen, C11 profile. */
#ifndef RUN_CC_H
#define RUN_CC_H

#include "run_cc.type.h"

#line 115 "run_cc.k"
int run_cc_gen_depfile(const char *const *pass, int pass_n, const CgenUnits *units);
#line 194 "run_cc.k"
int run_cc_run(const char *cc, const char *const *pass, int pass_n, const char *dest, bool checks_off, const CgenUnits *units);

#endif /* RUN_CC_H */
