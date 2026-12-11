/* parser/parser_keel.c — generated from parser/keel.k by cgen, C11 profile. */
#include "parser/parser_keel.h"
#include "lexer.h"
#include "lexer/lexer_peek.h"
#include "token.h"
#line 1 "parser/keel.k"






















static void parser_keel_put_c(parser_keel_KOut *o, char c) {
    if (o->n < o->out.len) o->out.ptr[o->n] = c;
    o->n++;
}

static void parser_keel_put_s(parser_keel_KOut *o, const char *s) {
    while (*s) parser_keel_put_c(o, *s++);
}

static void parser_keel_put_uint(parser_keel_KOut *o, size_t v) {
    char digits[24];
    size_t k = 0;
    do { digits[k++] = (char)('0' + v % 10); v /= 10; } while (v > 0);
    while (k > 0) parser_keel_put_c(o, digits[--k]);
}


static void parser_keel_put_escaped(parser_keel_KOut *o, KToken t) {
    static const char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < t.len; ++i) {
        unsigned char c = (unsigned char)t.ptr[i];
        switch (c) {
            case '\\': parser_keel_put_s(o, "\\\\"); break;
            case '"':  parser_keel_put_s(o, "\\\""); break;
            case '\n': parser_keel_put_s(o, "\\n");  break;
            case '\r': parser_keel_put_s(o, "\\r");  break;
            case '\t': parser_keel_put_s(o, "\\t");  break;
            default:
                if (c < 0x20 || c == 0x7f) {
                    parser_keel_put_s(o, "\\x");
                    parser_keel_put_c(o, hex[c >> 4]);
                    parser_keel_put_c(o, hex[c & 15]);
                } else {
                    parser_keel_put_c(o, (char)c);
                }
        }
    }
}

static bool parser_keel_is_punct_byte(int c) {
    return c > 0 && strchr("[](){}.&*+-~!/%<>^|?:;=,#", c) != NULL;
}



static const char *parser_keel_token_class(KToken t, bool directive, TKPpKind kind) {
    if (directive) {
        switch (kind) {
            case TK_PP_IF:    return "pp-if";
            case TK_PP_ELSE:  return "pp-else";
            case TK_PP_ENDIF: return "pp-endif";
            default:          return "pp-other";
        }
    }
    if (token_is_c_word(t)) return "cword";
    if (token_is_ident(t))  return "ident";
    if (token_is_number(t)) return "number";
    if (token_is_string(t)) return "string";
    if (token_is_char(t))   return "char";
    if (parser_keel_is_punct_byte(lexer_peek_at(t, 0, NULL))) return "punct";
    return "other";
}








size_t parser_keel_dump_tokens(keel_slice_char input, keel_slice_char output,
                     KDiagnosticSink *diagnostics) {
    parser_keel_KOut o = { output, 0 };
    KLexer lx;
    lexer_init(&lx, input, diagnostics);

    size_t line = 1, col = 1, at = 0;
    for (;;) {
        TKPpKind kind;
        KToken t = lexer_next(&lx, &kind);
        size_t off = input.len == 0 ? 0 : (size_t)(t.ptr - input.ptr);


        for (; at < off; ++at) {
            char c = input.ptr[at];
            if (c == '\n' || (c == '\r' && !(at + 1 < input.len && input.ptr[at + 1] == '\n'))) {
                line++;
                col = 1;
            } else if (c != '\r') {
                col++;
            }
        }

        parser_keel_put_uint(&o, line);
        parser_keel_put_c(&o, ':');
        parser_keel_put_uint(&o, col);
        parser_keel_put_s(&o, ": ");
        if (t.len == 0) {
            parser_keel_put_s(&o, "eof\n");
            break;
        }
        parser_keel_put_s(&o, parser_keel_token_class(t, lx.directive, kind));
        parser_keel_put_s(&o, " \"");
        parser_keel_put_escaped(&o, t);
        parser_keel_put_s(&o, "\"\n");
    }
    return o.n;
}
