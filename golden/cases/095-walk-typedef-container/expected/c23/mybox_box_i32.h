/* mybox_box_i32.h — generated from mybox.k by cgen, C23 profile. */
#ifndef MYBOX_BOX_I32_H
#define MYBOX_BOX_I32_H

#include "mybox_box_i32.type.h"
#include "mybox.type.h"

#line 6 "mybox.k"
static inline mybox_box_i32 mybox_box_i32_make(i32 *p, size_t n);
static inline mybox_cursor mybox_box_i32_begin(mybox_box_i32 b);
static inline bool mybox_box_i32_has_next(mybox_box_i32 b, mybox_cursor *c);
[[nodiscard]] static inline i32 *mybox_box_i32_next(mybox_box_i32 b, mybox_cursor *c);

#line 6 "mybox.k"
static inline mybox_box_i32 mybox_box_i32_make(i32 *p, size_t n) { return (mybox_box_i32){p, n}; }
static inline mybox_cursor mybox_box_i32_begin(mybox_box_i32 b) { (void)b; return (mybox_cursor){0}; }
static inline bool mybox_box_i32_has_next(mybox_box_i32 b, mybox_cursor *c) { return c->i < b.len; }
[[nodiscard]] static inline i32 *mybox_box_i32_next(mybox_box_i32 b, mybox_cursor *c) { return &b.ptr[c->i++]; }

#endif /* MYBOX_BOX_I32_H */
