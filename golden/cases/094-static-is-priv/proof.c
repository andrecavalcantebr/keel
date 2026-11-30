/* proof.c — harness. `run` uses a `static` function and variable (no `pub`), and a `priv static`
   pair: all four are internal, so the .h declares only `run`. twice() is 1 + 2, plus 7. */
#include "keel.type.h"
#include "static_priv.h"

int main(void) {
    if (static_priv_run() != 10) return 1;
    return 0;
}
