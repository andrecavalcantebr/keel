module bits;
import keel.slice as slice;

pub typedef slice.slice const char bitview;

pub inline size_t length(bitview b) {
    slice.slice const char base = b;
    return slice.length(base);
}
pub inline child const char *ptr(parent bitview b, size_t i) {
    slice.slice const char base = b;
    return slice.ptr(base, i);
}
pub inline child bitview as_slice(parent bitview b, size_t a, size_t z) {
    slice.slice const char base = b;
    return slice.as_slice(base, a, z);
}
