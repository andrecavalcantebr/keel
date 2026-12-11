/* emit/emit_writer.c — generated from emit/writer.k by cgen, C11 profile. */
#include "emit/emit_writer.h"
#line 1 "emit/writer.k"















static void emit_writer_put_c(emit_writer_KOut *o, char c) {
    if (o->n < o->out.len) o->out.ptr[o->n] = c;
    o->n++;
}
static void emit_writer_put_s(emit_writer_KOut *o, const char *s) { while (*s) emit_writer_put_c(o, *s++); }

static void emit_writer_put_uint(emit_writer_KOut *o, size_t n) {
    char digits[24]; size_t dn = 0;
    do { digits[dn++] = (char)('0' + n % 10); n /= 10; } while (n);
    while (dn) emit_writer_put_c(o, digits[--dn]);
}




static void emit_writer_put_text(KWriter *w, keel_slice_char text, bool count) {
    emit_writer_KOut o = { w->out, w->n };
    for (size_t i = 0; i < text.len; i++) {
        emit_writer_put_c(&o, text.ptr[i]);
        if (count && text.ptr[i] == '\n' && w->mapped != 0) w->mapped++;
    }
    w->n = o.n;
    if (text.len != 0) w->at_bol = text.ptr[text.len - 1] == '\n';
}


void emit_writer_init(KWriter *w, keel_slice_char out, keel_slice_char src_path, bool line_on) {
    w->out = out;
    w->n = 0;
    w->mapped = 0;
    w->src_path = src_path;
    w->line_on = line_on;
    w->at_bol = true;
}





void emit_writer_raw(KWriter *w, keel_slice_char text) {
    emit_writer_put_text(w, text, true);
}










bool emit_writer_at(KWriter *w, size_t src_line, keel_slice_char text) {

    if (!w->at_bol || text.len == 0 || text.ptr[text.len - 1] != '\n') return false;


    if (w->line_on && (w->mapped == 0 || w->mapped != src_line)) {
        emit_writer_KOut o = { w->out, w->n };
        emit_writer_put_s(&o, "#line ");
        emit_writer_put_uint(&o, src_line);
        emit_writer_put_s(&o, " \"");


        for (size_t i = 0; i < w->src_path.len; i++) {
            char ch = w->src_path.ptr[i];
            if (ch == '\\' || ch == '"') emit_writer_put_c(&o, '\\');
            emit_writer_put_c(&o, ch);
        }
        emit_writer_put_s(&o, "\"\n");
        w->n = o.n;
    }



    w->mapped = src_line;
    emit_writer_put_text(w, text, true);
    return true;
}


size_t emit_writer_len(const KWriter *w) {
    return w->n;
}
