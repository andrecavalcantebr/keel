module main;

pub typedef struct { int x; } Rec;
pub int base = 3;
pub int helper(Rec r) { return r.x; }

pub int main(void) {
    main.Rec r = {3};
    return main.helper(r) - main.base;
}
