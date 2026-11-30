module static_priv;

static u64 calls = 0;
static u64 bump(void) { return ++calls; }
priv static u64 twice(void) { return bump() + bump(); }
priv static u64 both = 7;

pub u64 run(void) { return twice() + both; }
