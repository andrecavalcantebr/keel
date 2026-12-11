/* instances.h — generated from instances.k by cgen, C11 profile. */
#ifndef INSTANCES_H
#define INSTANCES_H

#include "instances.type.h"

#line 91 "instances.k"
size_t instances_spec_symbol(keel_slice_char src,const KSymbolTable *symbols,char *out,size_t cap);
#line 95 "instances.k"
bool instances_collect(KAst *a,KDiagnosticSink *sink);

#endif /* INSTANCES_H */
