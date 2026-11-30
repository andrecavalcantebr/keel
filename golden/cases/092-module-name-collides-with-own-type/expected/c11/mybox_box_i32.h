/* mybox_box_i32.h — generated from mybox.k by cgen, C11 profile. */
#ifndef MYBOX_BOX_I32_H
#define MYBOX_BOX_I32_H

#include "mybox_box_i32.type.h"

#line 5 "mybox.k"
static inline mybox_box_i32 mybox_box_i32_make(i32 v);
static inline i32 mybox_box_i32_begin(mybox_box_i32 b);

#line 5 "mybox.k"
static inline mybox_box_i32 mybox_box_i32_make(i32 v) { return (mybox_box_i32){v}; }
static inline i32 mybox_box_i32_begin(mybox_box_i32 b) { return b.val; }

#endif /* MYBOX_BOX_I32_H */
