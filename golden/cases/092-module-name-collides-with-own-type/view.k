module view;
import mybox types;

pub typedef mybox.box i32 view;

pub inline child i32 begin2(parent view v) { return mybox.begin(v); }

pub int main(void) {
    view v = mybox.make(7);
    return begin2(v) == 7 ? 0 : 1;
}
