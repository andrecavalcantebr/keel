module dup;

pub inline i32 a(i32 x) { return x; }
pub inline i32 a(i32 y) { return y + 1; }   /* DIAG: duplicate-verb-arity */
