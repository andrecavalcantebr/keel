/* app/app_use.c — generated from app/use.k by cgen, C11 profile. */
#include "app/app_use.h"
#include "outer.h"
#include "txt.h"
#line 1 "app/use.k"




int app_use_main(void) {
    outer_view v = {0};
    int n = 0;
    {   keel_slice_const_char keel__c0 = v; txt_cursor c = txt_begin(keel__c0); while (txt_has_next(keel__c0, &c)) { const char *p = txt_next(keel__c0, &c);
        n += *p;
    } }
    { keel_slice_const_char keel__c1 = v; size_t keel__n1 = txt_length(keel__c1); for (size_t i = 0; i < keel__n1; i++) { char ch = txt_get(keel__c1, i);
        n += ch + (int)i;
    } }
    return n;
}
