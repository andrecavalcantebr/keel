module app.use;
import id types;
import holder types;

pub int main(void) {
    Id x = 7;
    box Id b = holder.make(&x);
    return holder.ok(b) ? 0 : 1;
}
