module v;
import keel.arena as arena types;
import keel.slice as slice;
import keel.array as arr;
import_c <stdio.h>;

priv void use(i32 *p) { (void)p; }
priv void myfree(invalidates i32 *p) { (void)p; }
priv child i32 *grab(parent arena *a) { return arena.alloc(a, i32, 4); }
static i32 other[4];

/* a copy of a known symbol is its child, and carries what it depends on (spec §4.12, rule 20) */
pub void alias_after_reset(void) {
    array u8 storage[64];
    arena a;
    arena.from_array(a, storage);
    i32 *p = grab(a);
    i32 *q = p;
    arena.reset(a);
    use(q);                                       /* DIAG: child-region-after-invalidation */
}

pub void alias_by_assignment(void) {
    array u8 storage[64];
    arena a;
    arena.from_array(a, storage);
    i32 *p = grab(a);
    i32 *q = other;
    q = p;
    arena.reset(a);
    use(q);                                       /* DIAG: child-region-after-invalidation */
}

pub void alias_after_free(void) {
    array u8 storage[64];
    arena a;
    arena.from_array(a, storage);
    i32 *p = grab(a);
    i32 *q = p;
    myfree(p);
    use(q);                                       /* DIAG: child-region-after-invalidation */
}

pub slice.slice i32 alias_escapes(void) {
    array i32 local[6] = {0};
    slice.slice i32 s = local[0..4];
    slice.slice i32 t = s;
    return t;                                     /* DIAG: region-escape */
}

/* reassigning the source ties the alias to what the source depended on, not to the variable:
   `q` stays tied to the arena, and the new `p` is its own */
pub void source_reassigned(void) {
    array u8 storage[64];
    arena a;
    arena.from_array(a, storage);
    i32 *p = grab(a);
    i32 *q = p;
    p = other;
    myfree(p);
    use(q);
    arena.reset(a);
    use(p);
    use(q);                                       /* DIAG: child-region-after-invalidation */
}

/* nothing to carry: a scalar copied from a parameter, an alias of an unknown pointer, a static */
pub i32 quiet(i32 n, i32 *raw) {
    i32 m = n;
    i32 *r = raw;
    i32 *s = other;
    use(r);
    use(s);
    return m;
}
