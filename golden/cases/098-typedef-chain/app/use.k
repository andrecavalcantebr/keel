module app.use;
import txt;
import outer types;

pub int main(void) {
    view v = {0};
    int n = 0;
    walk (const char *p, txt.cursor c : v) {
        n += *p;
    }
    foreach (char ch, size_t i : v) {
        n += ch + (int)i;
    }
    return n;
}
