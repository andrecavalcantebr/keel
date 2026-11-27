module mybox type T;

pub modifier box { T *ptr; size_t len; }
pub typedef struct { size_t i; } cursor;

pub inline box make(T *p, size_t n) { return (box){p, n}; }
pub inline child cursor begin(parent box b) { (void)b; return (cursor){0}; }
pub inline bool has_next(box b, cursor *c) { return c->i < b.len; }
pub inline child T *next(parent box b, cursor *c) { return &b.ptr[c->i++]; }
