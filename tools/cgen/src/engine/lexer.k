/*
   FILE: lexer.k
   DESC: The lexer: tokens from source text
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module lexer;
import_c "engine/lexer/lexer_types.h";
import diag;
import token;
import lexer.peek;
import lexer.scan;
/* engine/lexer.k — lexer.next: one token per call, built from the
 * recognizers (lexer-design §1, §3, §4). */

priv bool is_letter(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

priv bool is_digit(int c) {
    return c >= '0' && c <= '9';
}

pub void init(KLexer *lexer, keel_slice_char source, KDiagnosticSink *diagnostics) {
    lexer->source = source;
    lexer->cursor.i = 0;
    lexer->line_clean = true;
    lexer->directive = false;
    lexer->diagnostics = diagnostics;
    lexer->leading = 0;
    lexer->keel_module = false;
}

/* the identifier at pos in src, after spaces, tabs and comments */
priv KToken word_at(keel_slice_char src, size_t *pos) {
    size_t first = lexer.scan.skip_trivia(src, *pos);
    size_t end = lexer.scan.identifier(src, first);
    *pos = end;
    KToken t = { end - first, src.ptr + first };
    return t;
}

/* define-over-keel-name (lexer-design §4): the target of `#define` or
   `#undef` may not be a keel word nor start with `keel_` or `KEEL_`. The
   body is not read. The base's own modules own the KEEL_ names. */
priv void check_define(KLexer *lexer, KToken directive) {
    if (lexer->diagnostics == NULL || lexer->keel_module) return;
    size_t pos, w;
    lexer.peek.at(directive, 0, &w);              /* the `#` */
    pos = w;
    KToken verb = word_at(directive, &pos);
    if (!token.spelled(verb, "define") && !token.spelled(verb, "undef")) return;
    KToken name = word_at(directive, &pos);
    if (name.len == 0) return;

    /* `keel_`/`KEEL_` is the generated C's namespace: an error. A keel word
       never reaches the C and keel does not expand macros, so it is a warning:
       a macro named like a construction is read by keel as the construction
       where it stands (keel-spec §2.5). */
    if (token.starts_with(name, "keel_") || token.starts_with(name, "KEEL_")) {
        KDiagArgs args = { { verb, name, diag.text("names starting with `keel_` or `KEEL_` are reserved to keel") } };
        diag.emit(lexer->diagnostics, K_DIAG_DEFINE_OVER_KEEL_NAME, name, args);
        return;
    }
    if (token.is_keel_word(name)) {
        KDiagArgs args = { { verb, name } };
        diag.emit(lexer->diagnostics, K_DIAG_DEFINE_OVER_KEEL_WORD, name, args);
    }
}

/* `module keel` or `module keel.<name>` as the first two tokens */
priv void track_leading(KLexer *lexer, KToken t) {
    if (lexer->leading == 0) {
        lexer->leading = token.spelled(t, "module") ? 1 : 2;
    } else if (lexer->leading == 1) {
        lexer->keel_module = token.spelled(t, "keel");
        lexer->leading = 2;
    }
}

/* Whether a string or char literal starts at pos: a quote, or a u8/u/U/L
   prefix right before one (u8 before a char is C23). */
priv bool starts_quoted(keel_slice_char src, size_t pos, int c, size_t w) {
    if (c == '"' || c == '\'') return true;
    if (c != 'u' && c != 'U' && c != 'L') return false;
    size_t w1;
    int c1 = lexer.peek.at(src, pos + w, &w1);
    if (c1 == '"' || c1 == '\'') return true;
    if (c == 'u' && c1 == '8') {
        int c2 = lexer.peek.at(src, pos + w + w1, NULL);
        return c2 == '"' || c2 == '\'';
    }
    return false;
}

pub KToken next(KLexer *lexer, TKPpKind *pp_kind) {
    keel_slice_char src = lexer->source;
    size_t pos = lexer->cursor.i;
    size_t w = 0;
    int c;

    if (pp_kind != NULL) *pp_kind = TK_PP_OTHER;
    lexer->directive = false;

    /* trivia: skip_trivia takes spaces, tabs and comments; newlines are
       counted here, because they make the line clean (lexer-design §3) */
    for (;;) {
        pos = lexer.scan.skip_trivia(src, pos);
        c = lexer.peek.at(src, pos, &w);
        if (c == '\n') {
            pos += w;
            lexer->line_clean = true;
        } else if (c == '\r') {
            pos += w;
            size_t w2;
            if (lexer.peek.at(src, pos, &w2) == '\n') pos += w2;
            lexer->line_clean = true;
        } else if (c == '\v' || c == '\f') {
            pos += w;
        } else {
            break;
        }
    }

    if (c == -1) {                       /* EOF: an empty token at the end */
        lexer->cursor.i = src.len;
        KToken eof = { 0, src.ptr + src.len };
        return eof;
    }

    size_t first = pos;
    size_t end;

    if (c == '#' && lexer->line_clean) {
        TKPpKind kind = TK_PP_OTHER;
        end = lexer.scan.directive(src, pos, &kind);
        if (pp_kind != NULL) *pp_kind = kind;
        lexer->directive = true;
        lexer->line_clean = true;        /* the token took the newline */
        KToken d = { end - first, src.ptr + first };
        check_define(lexer, d);
    } else {
        lexer->line_clean = false;
        if (starts_quoted(src, pos, c, w)) {
            bool unterminated = false;
            end = lexer.scan.quoted(src, pos, &unterminated);
            int stop = lexer.peek.at(src, end, NULL);
            if (unterminated && (stop == '\n' || stop == '\r')) {
                KToken lit = { end - first, src.ptr + first };
                bool str = token.is_string(lit);
                KDiagArgs args = { { diag.text(str ? "string" : "character"),
                                     diag.text(str ? "\"" : "'") } };
                diag.emit(lexer->diagnostics, K_DIAG_LITERAL_WITH_NEWLINE, lit, args);
            }
        } else if (is_letter(c) ||
                   (c == '\\' && (lexer.peek.at(src, pos + w, NULL) == 'u' ||
                                  lexer.peek.at(src, pos + w, NULL) == 'U'))) {
            end = lexer.scan.identifier(src, pos);
        } else if (is_digit(c) ||
                   (c == '.' && is_digit(lexer.peek.at(src, pos + w, NULL)))) {
            end = lexer.scan.number(src, pos);
        } else {
            end = lexer.scan.punct(src, pos);
            /* `..<=` is no marker (spec §4.5): the lexer leaves `..` and `<=`, and says so here */
            if (end - pos == 2 && lexer.peek.at(src, pos, NULL) == '.' && lexer.peek.at(src, pos + 1, NULL) == '.' &&
                lexer.peek.at(src, end, NULL) == '<' && lexer.peek.at(src, end + 1, NULL) == '=') {
                KToken bad = { end + 2 - first, src.ptr + first };
                KDiagArgs args = {0};
                diag.emit(lexer->diagnostics, K_DIAG_INVALID_RANGE_MARKER, bad, args);
            }
        }
    }

    if (end <= first) end = first + w;   /* every call makes progress */
    if (end > src.len) end = src.len;

    lexer->cursor.i = end;
    KToken tok = { end - first, src.ptr + first };
    if (!lexer->directive) track_leading(lexer, tok);
    return tok;
}
