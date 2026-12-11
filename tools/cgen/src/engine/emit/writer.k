/*
   FILE: writer.k
   DESC: KWriter (writer.h; backend §6, codegen-design §8 E4)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/writer.k — KWriter (writer.h; backend §6, codegen-design §8 E4).
 * The only code that writes `#line`. No I/O: the output goes to the slice
 * the caller hands in, and what does not fit is counted and dropped. */
module emit.writer;
import_c <string.h>;
import_c "engine/emit/writer.h";

typedef struct { keel_slice_char out; size_t n; } KOut;
priv void put_c(KOut *o, char c) {
    if (o->n < o->out.len) o->out.ptr[o->n] = c;
    o->n++;
}
priv void put_s(KOut *o, const char *s) { while (*s) put_c(o, *s++); }
/* the decimal of n, by hand: no snprintf in engine/ (parser/dump.k put_uint) */
priv void put_uint(KOut *o, size_t n) {
    char digits[24]; size_t dn = 0;
    do { digits[dn++] = (char)('0' + n % 10); n /= 10; } while (n);
    while (dn) put_c(o, digits[--dn]);
}

/* Copies `text` into w and updates at_bol. When `count` is set, each '\n'
 * advances mapped (only if mapped is not 0: raw text before any #line does
 * not move the counter, which is still "unknown"). */
priv void put_text(KWriter *w, keel_slice_char text, bool count) {
    KOut o = { w->out, w->n };
    for (size_t i = 0; i < text.len; i++) {
        put_c(&o, text.ptr[i]);
        if (count && text.ptr[i] == '\n' && w->mapped != 0) w->mapped++;
    }
    w->n = o.n;
    if (text.len != 0) w->at_bol = text.ptr[text.len - 1] == '\n';
}

/* Starts an empty file: n = 0, mapped = 0, at_bol = true. */
pub void init(KWriter *w, keel_slice_char out, keel_slice_char src_path, bool line_on) {
    w->out = out;
    w->n = 0;
    w->mapped = 0;
    w->src_path = src_path;
    w->line_on = line_on;
    w->at_bol = true;
}

/* Writes `text` that has no .k line of its own: synthetic includes, guards,
 * the header comment, injected code (backend §6, "sintético" and "código
 * injetado"). It never writes #line. Each '\n' in it still advances `mapped`
 * when `mapped` is not 0, because the compiler counts those lines too. */
pub void raw(KWriter *w, keel_slice_char text) {
    put_text(w, text, true);
}

/* Writes `text`, whose first line is line `src_line` of the .k, and whose
 * lines are consecutive in the .k (one source line may become several output
 * lines: then the counter runs ahead, and the next emit_writer_at resyncs).
 * Precondition: at_bol, and `text` ends in '\n'; otherwise nothing is written
 * and the function returns false.
 * When line_on and `mapped != src_line`, it first writes
 *     #line <src_line> "<src_path>"\n
 * Then it writes `text`, and `mapped` becomes src_line + (number of '\n' in
 * text). Returns true. */
pub bool at(KWriter *w, size_t src_line, keel_slice_char text) {
    /* refused before anything is written (writer.h: precondition) */
    if (!w->at_bol || text.len == 0 || text.ptr[text.len - 1] != '\n') return false;

    /* mapped == 0 means no #line yet, so the first one is always written */
    if (w->line_on && (w->mapped == 0 || w->mapped != src_line)) {
        KOut o = { w->out, w->n };
        put_s(&o, "#line ");
        put_uint(&o, src_line);
        put_s(&o, " \"");
        /* inside the string literal, `\u00e9` would read as a character and `\n` as a newline: the
         * path (a module may be named with a universal character name) goes out with `\` and `"` escaped */
        for (size_t i = 0; i < w->src_path.len; i++) {
            char ch = w->src_path.ptr[i];
            if (ch == '\\' || ch == '"') put_c(&o, '\\');
            put_c(&o, ch);
        }
        put_s(&o, "\"\n");
        w->n = o.n;
    }

    /* the text's first line is src_line; the #line above does not advance
     * mapped, it is what fixes it. The newlines of the text do. */
    w->mapped = src_line;
    put_text(w, text, true);
    return true;
}

/* Bytes produced: the size the file needs. */
pub size_t len(const KWriter *w) {
    return w->n;
}
