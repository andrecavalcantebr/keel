/* app/app_use.c — generated from app/use.k by cgen, C11 profile. */
#include "app/app_use.h"
#include "cursoralias.h"
#include "mybox_box_i32.h"
#line 1 "app/use.k"




int app_use_main(void) {
    i32 storage[1];
    storage[0] = 7;
    mybox_box_i32 v = mybox_box_i32_make(&storage[0], 1);
    int result = 2;
    {   mybox_box_i32 keel__c0 = v; cursoralias_mycursor c = mybox_box_i32_begin(keel__c0); while (mybox_box_i32_has_next(keel__c0, &c)) { i32 *p = mybox_box_i32_next(keel__c0, &c);
        result = *p == 7 ? 0 : 1;
    } }
    return result;
}
