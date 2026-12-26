#!/bin/sh
# FILE: const_container.sh
# DESC: The verbs of the base that only read take a `const` container (finding I)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Dec, 2026
# LICENSE: GPL v3
# Expected by hand: each result below. The container is reached through a `const` pointer, and the C
# compiler runs with -Werror, so a verb that drops the qualifier fails. What writes must still fail.
set -u
cd "$(dirname "$0")/../../.." || exit 2
cgen=${CGEN_BIN:-$PWD/tools/cgen/cgen}
base=$PWD/base
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
fail() { echo "FAIL: $1"; exit 1; }
cd "$d" || exit 2

cat > cc.k <<'K'
module cc;
import keel.arena as arena;
import keel.buffer as buffer;
import keel.bitbuffer as bitbuffer;
import keel.bitslice as bitslice;
import keel.slice as slice;
import keel.outcome as outcome;
import keel.pool as pool;
import keel.entity as entity;
pub typedef struct { buffer.buffer i32 b; bitbuffer.bitbuffer(3) u8 w; pool.pool i32 p; } S;

priv i32 reads(const S *s) {
    i32 n = (i32)(buffer.length(s->b) + buffer.capacity(s->b));             /* 3 + 3 */
    n += s->b[0] + buffer.get(s->b, 1) + *buffer.ptr(s->b, 2);              /* 1 + 2 + 3 */
    slice.slice i32 v = s->b[1..];
    n += (i32)slice.length(v);                                              /* 2 */
    outcome.outcome i32 o = buffer.at(s->b, 9);
    if (outcome.code(o) != outcome.NONE) return -1;
    slice.slice i32 q = buffer.partition(s->b, 3, 2);
    n += q[0];                                                              /* 3 */
    return n;                                                               /* 17 */
}
priv i32 travels(const buffer.buffer i32 *b) {
    i32 n = 0;
    foreach (i32 x, size_t i : b) n += x;
    walk (i32 *x, buffer.cursor c : b) { n += *x; }
    return n;                                                               /* 6 + 6 */
}
priv i32 bits(const S *s) {
    bitslice.bitslice(3) u8 v = bitbuffer.as_slice(s->w);
    outcome.outcome u8 o = bitbuffer.at(s->w, 0);
    return (i32)(bitbuffer.length(s->w) + bitbuffer.capacity(s->w) + bitbuffer.bytes(s->w)) +
           bitbuffer.get(s->w, 1) + (i32)bitslice.length(v) + outcome.value(o);      /* 2 + 8 + 3 + 6 + 2 + 5 */
}
priv i32 pooled(const S *s, entity.entity e) {
    outcome.outcome i32 o = pool.at(s->p, e);
    return *pool.ptr(s->p, e) + outcome.value(o);
}
priv i32 copied(arena.arena *a, const S *s) {
    outcome.outcome buffer.buffer i32 c = buffer.clone(a, s->b) else { return -1; }
    buffer.buffer i32 d = outcome.value(c);
    return (i32)buffer.length(d);
}
pub int main(void) {
    array u8 mem[4096];
    i32 raw[3] = { 1, 2, 3 };
    arena.arena a;
    if (!arena.from_array(a, mem)) return 1;
    S s = {0};
    s.b = (buffer.buffer i32){ 3, 3, raw };
    bitbuffer.bitbuffer(3) u8 w = bitbuffer.make(a, 8);
    s.w = w;
    if (!bitbuffer.push(s.w, 5) || !bitbuffer.push(s.w, 6)) return 2;
    if (!pool.from_arena(s.p, a, 4)) return 3;
    outcome.outcome entity.entity e = pool.alloc(s.p);
    if (outcome.failed(e)) return 4;
    *pool.ptr(s.p, outcome.value(e)) = 21;
    if (reads(&s) != 17) return 5;
    if (travels(&s.b) != 12) return 6;
    if (bits(&s) != 26) return 7;
    if (pooled(&s, outcome.value(e)) != 42) return 8;
    if (copied(&a, &s) != 3) return 9;
    return 0;
}
K
for std in c11 c2x; do
    "$cgen" --base-dir "$base" -I. --dest-dir=g-$std -std=$std -Wall -Wextra -Werror cc.k -o run-$std > out 2>&1 ||
        { cat out; fail "$std: cgen or cc"; }
    ./run-$std || fail "$std: wrong result ($?)"
done

cat > wr.k <<'K'
module wr;
import keel.buffer as buffer;
pub void f(const buffer.buffer i32 *b) { buffer.clear(b); }
K
"$cgen" --base-dir "$base" -I. --dest-dir=g-wr -Werror -c wr.k -o wr.o > out 2>&1 && fail "clear accepted a const container"
echo ok
