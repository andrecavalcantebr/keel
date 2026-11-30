module app.use;
import bits types;

pub int main(void) {
    const char buf[3] = {5, 6, 7};
    bitview b = {3, buf};
    char first = b[0];
    bitview head = b[0..2];
    return first - 5 + (int)head.len - 2;
}
