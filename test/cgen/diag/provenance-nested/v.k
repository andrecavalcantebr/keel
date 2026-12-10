module v;
import keel.arena as arena types;
import keel.slice as slice;
import keel.array as arr;
import_c <stdio.h>;

priv void use(i32 *p) { (void)p; }

/* identity borrows: the result lives as long as the argument (spec §4.12) */
priv child slice.slice i32 view(parent slice.slice i32 s) { return s; }
priv child i32 *pass(parent i32 *p) { return p; }
priv child i32 *grab(parent arena *a) { return arena.alloc(a, i32, 4); }

/* `slice.of` borrows from its container (spec §5.3): the view depends on the array */
pub slice.slice i32 of_escape(void) {
    array i32 local[6] = {0};
    slice.slice i32 s = slice.of(local);
    return s;                                     /* DIAG: region-escape */
}

pub slice.slice i32 of_return_escape(void) {
    array i32 local[6] = {0};
    return slice.of(local, 1, 3);                 /* DIAG: region-escape */
}

/* a call used as an argument stands for a temporary that depends on what the
   inner call borrows from (spec §4.12, rule 18): the product is of the array */
pub slice.slice i32 nested_escape(void) {
    array i32 local[6] = {0};
    slice.slice i32 s = view(slice.of(local));
    return s;                                     /* DIAG: region-escape */
}

pub slice.slice i32 nested_return_escape(void) {
    array i32 local[6] = {0};
    return view(slice.of(local));                 /* DIAG: region-escape */
}

pub slice.slice i32 deeper_escape(void) {
    array i32 local[6] = {0};
    slice.slice i32 s = view(view(slice.of(local)));
    return s;                                     /* DIAG: region-escape */
}

pub void nested_after_reset(void) {
    array u8 storage[64];
    arena a;
    arena.from_array(a, storage);
    i32 *p = pass(grab(a));
    arena.reset(a);
    use(p);                                       /* DIAG: child-region-after-invalidation */
}

/* what must stay quiet: a static array is not local storage, and a call whose
   result is not a `child` establishes nothing */
static array i32 kept[6];
pub slice.slice i32 nested_static_ok(void) {
    slice.slice i32 s = view(slice.of(kept));
    return s;
}

pub size_t nested_plain_ok(void) {
    array i32 local[6] = {0};
    size_t n = slice.length(slice.of(local));
    return n;
}
