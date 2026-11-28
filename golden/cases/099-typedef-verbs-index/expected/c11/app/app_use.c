/* app/app_use.c — generated from app/use.k by cgen, C11 profile. */
#include "app/app_use.h"
#include "bits.h"
#line 1 "app/use.k"



int app_use_main(void) {
    const char buf[3] = {5, 6, 7};
    bits_bitview b = {3, buf};
    char first = *bits_ptr(b, 0);
    bits_bitview head = bits_as_slice(b, 0, 2);
    return first - 5 + (int)head.len - 2;
}
