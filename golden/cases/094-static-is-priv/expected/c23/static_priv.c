/* static_priv.c — generated from static_priv.k by cgen, C23 profile. */
#include "static_priv.h"
#line 1 "static_priv.k"


static u64 static_priv_calls = 0;
static u64 static_priv_bump(void) { return ++static_priv_calls; }
static u64 static_priv_twice(void) { return static_priv_bump() + static_priv_bump(); }
static u64 static_priv_both = 7;

u64 static_priv_run(void) { return static_priv_twice() + static_priv_both; }
