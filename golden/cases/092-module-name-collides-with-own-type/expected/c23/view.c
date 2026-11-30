/* view.c — generated from view.k by cgen, C23 profile. */
#include "view.h"
#include "mybox_box_i32.h"
#line 1 "view.k"







int view_main(void) {
    view v = mybox_box_i32_make(7);
    return view_begin2(v) == 7 ? 0 : 1;
}
