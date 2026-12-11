module u;
import keel.buffer as buffer types;
import_c "lx.h";

pub typedef struct { i32 a; } KeelPair;

pub i32 f(void) {
    buffer CLex a;                               /* DIAG: unknown-argument-type */
    buffer CLex *b;                              /* DIAG: unknown-argument-type */
    buffer KeelPair ok;
    CLex plain;
    return 0;
}

pub i32 g(buffer CLex *p) {                      /* DIAG: unknown-argument-type */
    return 0;
}
