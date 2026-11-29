module app.use;
import bview types;

pub int main(void) {
    const char buf[3] = {5, 6, 7};
    bview b = {3, buf};
    char first = b[0];
    bview head = b[0..2];
    return first - 5 + (int)head.len - 2;
}
