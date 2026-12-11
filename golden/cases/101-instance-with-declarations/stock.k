module stock;
import coll types;

pub typedef struct { i32 qty; } Item;

instance coll.stack Item;

pub int main(int argc, char **argv) {
    array Item v[2];
    stack Item s;
    s.cap = 2; s.len = 0; s.ptr = v;
    Item a = { 7 };

    if (!push(s, a)) return 1;
    if (length(s) != 1) return 2;
    return 0;
}
