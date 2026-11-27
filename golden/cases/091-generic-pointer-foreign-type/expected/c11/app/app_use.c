/* app/app_use.c — generated from app/use.k by cgen, C11 profile. */
#include "app/app_use.h"
#include "holder_box_id_Id.h"
#include "id.h"
#line 1 "app/use.k"




int app_use_main(void) {
    id_Id x = 7;
    holder_box_id_Id b = holder_box_id_Id_make(&x);
    return holder_box_id_Id_ok(b) ? 0 : 1;
}
