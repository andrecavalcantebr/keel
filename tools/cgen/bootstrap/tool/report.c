/* report.c — generated from report.k by cgen, C11 profile. */
#include "report.h"
#line 1 "report.k"


















static const char *const report_severity_name[K_SEVERITY_COUNT] = {
    [K_INFO] = "info", [K_WARNING] = "warning", [K_ERROR] = "error",
};


static void report_put_arg(keel_slice_char a) {
    size_t pos = 0, w;
    int c;
    while ((c = lexer_peek_at(a, pos, &w)) >= 0) {
        fputc(c, stderr);
        pos += w;
    }
}

static void report_put_message(const char *fmt, const KDiagArgs *args) {
    int next = 0;
    for (const char *p = fmt; *p; ++p) {
        if (p[0] == '%' && p[1] == 's') {
            if (next < K_DIAG_MAX_ARGS) report_put_arg(args->s[next++]);
            ++p;
        } else {
            fputc(*p, stderr);
        }
    }
}



static void report_position(keel_slice_char source, const char *at, size_t *line, size_t *col) {
    size_t off = (size_t)(at - source.ptr);
    *line = 1;
    *col = 1;
    for (size_t i = 0; i < off && i < source.len; ++i) {
        char c = source.ptr[i];
        if (c == '\n' || (c == '\r' && !(i + 1 < source.len && source.ptr[i + 1] == '\n'))) {
            ++*line;
            *col = 1;
        } else if (c != '\r') {
            ++*col;
        }
    }
}



void report_show(const char *path, keel_slice_char source, const KDiagnosticSink *sink) {
    for (size_t i = 0; i < sink->len; ++i) {
        const KDiagnostic *d = &sink->items[i];
        size_t line, col;
        report_position(source, d->at.ptr, &line, &col);
        fprintf(stderr, "%s:%zu:%zu: %s: ", path, line, col, report_severity_name[d->severity]);
        report_put_message(diag_message(d->id), &d->args);
        fprintf(stderr, " [%s]\n", diag_table[d->id].name);
    }
}
