module use;
import half types;

pub int run(void) {
    half h = {0};
    int n = 0;
    walk (const char *p, cursor c : h) { n += *p; }    /* DIAG: protocol-not-satisfied */
    foreach (char ch, size_t i : h) { n += ch; }       /* DIAG: protocol-not-satisfied */
    return n;
}
