module holder type T;

pub modifier box { T *ptr; }

pub inline box make(T *p) { return (box){p}; }
pub inline bool ok(box b) { return b.ptr != NULL; }
