module v;
import keel.arena as arena types;
import keel.array as arr;
import_c <stdio.h>;

priv void use(i32 *p) { (void)p; }

/* one role per axis may share a parameter: `parent`/`child` and
   `invalidates`/`consumes` (spec §4.12, rule 19); any order */
priv bool reinit(child invalidates arena *a, parent array u8 storage[size_t n]) {
    return arena.from_array(a, storage);
}
priv bool reinit_swapped(invalidates child arena *a, parent array u8 storage[size_t n]) {
    return arena.from_array(a, storage);
}

pub void products_die_with_the_reinit(void) {
    array u8 storage[64];
    arena a;
    reinit(a, storage);
    i32 *p = arena.alloc(a, i32, 4);
    reinit(a, storage);
    use(p);                                       /* DIAG: child-region-after-invalidation */
}

pub i32 return_after_reinit(void) {
    array u8 storage[64];
    arena a;
    reinit(a, storage);
    i32 *p = arena.alloc(a, i32, 4);
    reinit(a, storage);
    return *p;                                    /* DIAG: child-region-after-invalidation */
}

pub void swapped_order_is_the_same(void) {
    array u8 storage[64];
    arena a;
    reinit_swapped(a, storage);
    i32 *p = arena.alloc(a, i32, 4);
    reinit_swapped(a, storage);
    use(p);                                       /* DIAG: child-region-after-invalidation */
}

/* the argument itself stays valid, and a product made after the call is fine */
pub void reinit_keeps_the_object(void) {
    array u8 storage[64];
    arena a;
    reinit(a, storage);
    reinit(a, storage);
    i32 *p = arena.alloc(a, i32, 4);
    use(p);
}

/* two roles of the same axis, or a repeated one, are not a position */
priv void same_axis(child parent arena *a) { (void)a; }                  /* DIAG: role-position */
priv void other_axis(invalidates consumes arena *a) { (void)a; }         /* DIAG: role-position */
priv void repeated(child child arena *a) { (void)a; }                    /* DIAG: role-position */
