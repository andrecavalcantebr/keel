module app.use;
import mybox;
import boxview types;

pub int main(void) {
    array i32 storage[1];
    storage[0] = 7;
    view v = mybox.make(&storage[0], 1);
    int result = 2;
    walk (i32 *p, cursor c : v) {
        result = *p == 7 ? 0 : 1;
    }
    return result;
}
