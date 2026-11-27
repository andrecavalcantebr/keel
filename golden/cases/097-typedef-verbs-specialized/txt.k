module txt;
import keel.slice as slice;

pub typedef slice.slice const char text;
pub typedef slice.cursor cursor;

pub inline child cursor begin(parent text t) {
    slice.slice const char base = t;
    return slice.begin(base);
}
pub inline bool has_next(text t, cursor *c) {
    slice.slice const char base = t;
    return slice.has_next(base, c);
}
pub inline child const char *next(parent text t, cursor *c) {
    slice.slice const char base = t;
    return slice.next(base, c);
}
pub inline size_t length(text t) {
    slice.slice const char base = t;
    return slice.length(base);
}
pub inline char get(text t, size_t i) {
    slice.slice const char base = t;
    return slice.get(base, i);
}
