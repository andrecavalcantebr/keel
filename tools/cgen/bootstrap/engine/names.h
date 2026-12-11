/* names.h — generated from names.k by cgen, C11 profile. */
#ifndef NAMES_H
#define NAMES_H

#include "names.type.h"

#line 20 "names.k"
size_t names_normalize(keel_slice_char source, keel_slice_char out);
#line 34 "names.k"
const char *names_primitive(keel_slice_char name);
#line 47 "names.k"
bool names_c_arith_word(KToken t);
#line 54 "names.k"
const char *names_c_words_primitive(const KToken *w,size_t n);
#line 114 "names.k"
const KModule *names_module_qualifier(const KSymbolTable *table, keel_slice_char name,
                                    bool require_publication);
#line 121 "names.k"
const KSymbol *names_resolve_plain(const KSymbolTable *table, keel_slice_char name);
#line 137 "names.k"
const KSymbol *names_resolve(const KSymbolTable *table, keel_slice_char name);
#line 170 "names.k"
size_t names_mangle(const KSymbol *s,keel_slice_char out);

#endif /* NAMES_H */
