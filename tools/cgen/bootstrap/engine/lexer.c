/* lexer.c — generated from lexer.k by cgen, C11 profile. */
#include "lexer.h"
#include "diag.h"
#include "lexer/lexer_peek.h"
#include "lexer/lexer_scan.h"
#include "token.h"
#line 1 "lexer.k"
















static bool lexer_is_letter(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool lexer_is_digit(int c) {
    return c >= '0' && c <= '9';
}

void lexer_init(KLexer *lexer, keel_slice_char source, KDiagnosticSink *diagnostics) {
    lexer->source = source;
    lexer->cursor.i = 0;
    lexer->line_clean = true;
    lexer->directive = false;
    lexer->diagnostics = diagnostics;
    lexer->leading = 0;
    lexer->keel_module = false;
}


static KToken lexer_word_at(keel_slice_char src, size_t *pos) {
    size_t first = lexer_scan_skip_trivia(src, *pos);
    size_t end = lexer_scan_identifier(src, first);
    *pos = end;
    KToken t = { end - first, src.ptr + first };
    return t;
}




static void lexer_check_define(KLexer *lexer, KToken directive) {
    if (lexer->diagnostics == NULL || lexer->keel_module) return;
    size_t pos, w;
    lexer_peek_at(directive, 0, &w);
    pos = w;
    KToken verb = lexer_word_at(directive, &pos);
    if (!token_spelled(verb, "define") && !token_spelled(verb, "undef")) return;
    KToken name = lexer_word_at(directive, &pos);
    if (name.len == 0) return;





    if (token_starts_with(name, "keel_") || token_starts_with(name, "KEEL_")) {
        KDiagArgs args = { { verb, name, diag_text("names starting with `keel_` or `KEEL_` are reserved to keel") } };
        diag_emit(lexer->diagnostics, K_DIAG_DEFINE_OVER_KEEL_NAME, name, args);
        return;
    }
    if (token_is_keel_word(name)) {
        KDiagArgs args = { { verb, name } };
        diag_emit(lexer->diagnostics, K_DIAG_DEFINE_OVER_KEEL_WORD, name, args);
    }
}


static void lexer_track_leading(KLexer *lexer, KToken t) {
    if (lexer->leading == 0) {
        lexer->leading = token_spelled(t, "module") ? 1 : 2;
    } else if (lexer->leading == 1) {
        lexer->keel_module = token_spelled(t, "keel");
        lexer->leading = 2;
    }
}



static bool lexer_starts_quoted(keel_slice_char src, size_t pos, int c, size_t w) {
    if (c == '"' || c == '\'') return true;
    if (c != 'u' && c != 'U' && c != 'L') return false;
    size_t w1;
    int c1 = lexer_peek_at(src, pos + w, &w1);
    if (c1 == '"' || c1 == '\'') return true;
    if (c == 'u' && c1 == '8') {
        int c2 = lexer_peek_at(src, pos + w + w1, NULL);
        return c2 == '"' || c2 == '\'';
    }
    return false;
}

KToken lexer_next(KLexer *lexer, TKPpKind *pp_kind) {
    keel_slice_char src = lexer->source;
    size_t pos = lexer->cursor.i;
    size_t w = 0;
    int c;

    if (pp_kind != NULL) *pp_kind = TK_PP_OTHER;
    lexer->directive = false;



    for (;;) {
        pos = lexer_scan_skip_trivia(src, pos);
        c = lexer_peek_at(src, pos, &w);
        if (c == '\n') {
            pos += w;
            lexer->line_clean = true;
        } else if (c == '\r') {
            pos += w;
            size_t w2;
            if (lexer_peek_at(src, pos, &w2) == '\n') pos += w2;
            lexer->line_clean = true;
        } else if (c == '\v' || c == '\f') {
            pos += w;
        } else {
            break;
        }
    }

    if (c == -1) {
        lexer->cursor.i = src.len;
        KToken eof = { 0, src.ptr + src.len };
        return eof;
    }

    size_t first = pos;
    size_t end;

    if (c == '#' && lexer->line_clean) {
        TKPpKind kind = TK_PP_OTHER;
        end = lexer_scan_directive(src, pos, &kind);
        if (pp_kind != NULL) *pp_kind = kind;
        lexer->directive = true;
        lexer->line_clean = true;
        KToken d = { end - first, src.ptr + first };
        lexer_check_define(lexer, d);
    } else {
        lexer->line_clean = false;
        if (lexer_starts_quoted(src, pos, c, w)) {
            bool unterminated = false;
            end = lexer_scan_quoted(src, pos, &unterminated);
            int stop = lexer_peek_at(src, end, NULL);
            if (unterminated && (stop == '\n' || stop == '\r')) {
                KToken lit = { end - first, src.ptr + first };
                bool str = token_is_string(lit);
                KDiagArgs args = { { diag_text(str ? "string" : "character"),
                                     diag_text(str ? "\"" : "'") } };
                diag_emit(lexer->diagnostics, K_DIAG_LITERAL_WITH_NEWLINE, lit, args);
            }
        } else if (lexer_is_letter(c) ||
                   (c == '\\' && (lexer_peek_at(src, pos + w, NULL) == 'u' ||
                                  lexer_peek_at(src, pos + w, NULL) == 'U'))) {
            end = lexer_scan_identifier(src, pos);
        } else if (lexer_is_digit(c) ||
                   (c == '.' && lexer_is_digit(lexer_peek_at(src, pos + w, NULL)))) {
            end = lexer_scan_number(src, pos);
        } else {
            end = lexer_scan_punct(src, pos);

            if (end - pos == 2 && lexer_peek_at(src, pos, NULL) == '.' && lexer_peek_at(src, pos + 1, NULL) == '.' &&
                lexer_peek_at(src, end, NULL) == '<' && lexer_peek_at(src, end + 1, NULL) == '=') {
                KToken bad = { end + 2 - first, src.ptr + first };
                KDiagArgs args = {0};
                diag_emit(lexer->diagnostics, K_DIAG_INVALID_RANGE_MARKER, bad, args);
            }
        }
    }

    if (end <= first) end = first + w;
    if (end > src.len) end = src.len;

    lexer->cursor.i = end;
    KToken tok = { end - first, src.ptr + first };
    if (!lexer->directive) lexer_track_leading(lexer, tok);
    return tok;
}
