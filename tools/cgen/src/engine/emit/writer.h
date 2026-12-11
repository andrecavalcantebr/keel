/*
   FILE: writer.h
   DESC: KWriter, the one place that knows the line counters
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Oct, 2026
   LICENSE: GPL v3
 */
/* engine/emit/writer.h — KWriter, the one place that knows the line counters
 * (codegen-design §8, decision E4; backend §6). The functions that write it are
 * the keel module emit.writer (writer.k); its generated header is emit_writer.h.
 *
 * The writer keeps two counters: the physical output, and the line the C
 * compiler believes the next output line has in the .k (what the last `#line`
 * set, plus the lines written since). `emit_writer_at` writes `#line` exactly
 * when the line it is asked for is not the one the counter gives — never
 * otherwise (backend §6: the invariant holds both ways). No other code writes
 * `#line`.
 *
 * Memory: the caller hands an output slice. Bytes past its length are counted
 * and dropped, like snprintf, so a first pass with an empty slice measures the
 * size and a second one fills it (the convention of `parser_dump_tree`). */
#ifndef CGEN_ENGINE_EMIT_WRITER_H
#define CGEN_ENGINE_EMIT_WRITER_H
#include <stdbool.h>
#include <stddef.h>
#include "keel/keel_slice_char.type.h"

typedef struct {
    keel_slice_char out;      /* caller memory; may be { 0, NULL } to measure */
    size_t          n;        /* bytes produced so far (may exceed out.len) */
    size_t          mapped;   /* .k line of the next output line under the last
                                 #line; 0 while no #line has been written */
    keel_slice_char src_path; /* the module's normalized path, with .k (§6, rule 6) */
    bool            line_on;  /* false under --line=off: no #line at all */
    bool            at_bol;   /* the next byte starts a line */
} KWriter;

#endif /* CGEN_ENGINE_EMIT_WRITER_H */
