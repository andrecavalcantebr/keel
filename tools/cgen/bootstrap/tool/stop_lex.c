/* stop_lex.c — generated from stop_lex.k by cgen, C11 profile. */
#include "stop_lex.h"
#include "output.h"
#include "read_source.h"
#include "report.h"
#line 1 "stop_lex.k"


























int stop_lex_run(keel_arena *arena, const char *path, const char *out) {
    keel_buffer_char source;
    if (!read_source_read(arena,path, &source)) return 2;

    keel_slice_char input = { source.len, source.ptr };
    keel_slice_char none = { 0, NULL };


    KDiagnosticSink counter;
    diag_init(&counter, NULL, 0);
    size_t need = parser_keel_dump_tokens(input, none, &counter);
    size_t ndiag = counter.count[K_INFO] + counter.count[K_WARNING] + counter.count[K_ERROR];

    char *dump = cgen_alloc(arena,need ? need : 1,1,1,false,"token dump");
    KDiagnostic *items = CGEN_NEW(arena,KDiagnostic,ndiag ? ndiag : 1);
    if (dump == NULL || items == NULL) {
        return 2;
    }
    KDiagnosticSink sink;
    diag_init(&sink, items, ndiag);
    keel_slice_char dumped = { need, dump };
    parser_keel_dump_tokens(input, dumped, &sink);


    size_t lines = 0, plen = strlen(path);
    for (size_t i = 0; i < need; ++i) if (dump[i] == '\n') lines++;
    size_t total = need + lines * (plen + 1);
    char *text = cgen_alloc(arena, total ? total : 1, 1, 1, false, "token dump");
    if (text == NULL) return 2;
    size_t start = 0, at = 0;
    for (size_t i = 0; i < need; ++i) {
        if (dump[i] == '\n') {
            memcpy(text + at, path, plen); at += plen;
            text[at++] = ':';
            memcpy(text + at, dump + start, i + 1 - start); at += i + 1 - start;
            start = i + 1;
        }
    }

    int status = diag_count(&sink, K_ERROR) > 0 ? 1 : 0;
    if (out == NULL || status == 0) {
        int w = output_write(out, text, at);
        if (w) status = w;
    }
    report_show(path, input, &sink);
    return status;
}
