module bview;
import keel.slice as slice;

pub typedef slice.slice const char bview;

pub inline size_t length(bview b) {
    slice.slice const char base = b;
    return slice.length(base);
}
pub inline child const char *ptr(parent bview b, size_t i) {
    slice.slice const char base = b;
    return slice.ptr(base, i);
}
pub inline child bview as_slice(parent bview b, size_t a, size_t z) {
    slice.slice const char base = b;
    return slice.as_slice(base, a, z);
}
