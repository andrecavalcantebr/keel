module app.use;
import txt types;

pub int main(void) {
    text t = {0};
    int n = 0;
    walk (const char *p, cursor c : t) {
        n += *p;
    }
    foreach (char ch, size_t i : t) {
        n += ch + (int)i;
    }
    return n;
}
