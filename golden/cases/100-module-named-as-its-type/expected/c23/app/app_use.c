/* app/app_use.c — generated from app/use.k by cgen, C23 profile. */
#include "app/app_use.h"
#include "bview.h"
#line 1 "app/use.k"



int app_use_main(void) {
    const char buf[3] = {5, 6, 7};
    bview b = {3, buf};
    char first = *keel_slice_const_char_ptr1(b, 0);
    bview head = keel_slice_const_char_as_slice(b, 0, 2);
    return first - 5 + (int)head.len - 2;
}
