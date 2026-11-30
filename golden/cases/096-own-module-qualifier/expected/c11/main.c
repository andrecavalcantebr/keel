/* main.c — generated from main.k by cgen, C11 profile. */
#include "main.h"
#line 1 "main.k"



int main_base = 3;
int main_helper(main_Rec r) { return r.x; }

int main_main(void) {
    main_Rec r = {3};
    return main_helper(r) - main_base;
}
