module own;
import keel.outcome as outcome;
import keel.slice as slice;
pub typedef struct { i32 x; } P;
pub typedef u32 Id;
pub typedef u32 (*fn)(u32);
pub typedef u32 four[4];
pub typedef enum { X, Y } E;
pub tags kind [A, B];
/* what C names ahead, or what is held by pointer, is accepted */
pub typedef struct { slice.slice P p; slice.slice Id i; slice.slice const P c; outcome.outcome P *r; slice.slice kind *k; } Good;
pub typedef struct { slice.slice outcome.outcome kind r; } Behind;
pub struct Tag { i32 x; };
pub typedef struct { slice.slice struct Tag t; } Tags;
pub typedef struct { slice.slice kind k; } A1;                    /* DIAG: instance-of-own-type */
pub typedef struct { i32 n; slice.slice E e; } A2;                /* DIAG: instance-of-own-type */
pub typedef struct { slice.slice fn f; } A3;                      /* DIAG: instance-of-own-type */
pub typedef struct { slice.slice four v; } A4;                    /* DIAG: instance-of-own-type */
pub typedef struct { outcome.outcome P r; } A5;                   /* DIAG: instance-of-own-type */
pub typedef struct { outcome.outcome Id r; } A6;                  /* DIAG: instance-of-own-type */
pub typedef slice.slice kind Kinds;                               /* DIAG: instance-of-own-type */
pub typedef struct { outcome.outcome outcome.outcome P r; } A7;   /* DIAG: instance-of-own-type */
