/* view.h — generated from view.k by cgen, C11 profile. */
#ifndef VIEW_H
#define VIEW_H

#include "view.type.h"

#line 6 "view.k"
static inline i32 view_begin2(view v);
#line 8 "view.k"
int view_main(void);

#include "mybox_box_i32.h"

#line 6 "view.k"
static inline i32 view_begin2(view v) { return mybox_box_i32_begin(v); }

#endif /* VIEW_H */
