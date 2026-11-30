module half;
import keel.slice as slice;

pub typedef slice.slice const char half;
pub typedef slice.cursor cursor;

pub inline child cursor begin(parent half h) {
    slice.slice const char base = h;
    return slice.begin(base);
}
pub inline bool has_next(half h, cursor *c) {
    slice.slice const char base = h;
    return slice.has_next(base, c);
}
pub inline size_t length(half h) {
    slice.slice const char base = h;
    return slice.length(base);
}
