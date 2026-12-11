/*
   FILE: keel.k
   DESC: The engine's entry point
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/parser/keel.k — the engine's entry point. For now, the token dump of `--stop-after=lex`
 * (cgen design §5.1). */
module parser.keel;
import_c "engine/lexer/lexer_types.h";
import_c <string.h>;
import lexer;
import lexer.peek;
import token;


typedef struct {
    keel_slice_char out;
    size_t n;                            /* bytes the dump needs so far */
} KOut;

priv void put_c(KOut *o, char c) {
    if (o->n < o->out.len) o->out.ptr[o->n] = c;
    o->n++;
}

priv void put_s(KOut *o, const char *s) {
    while (*s) put_c(o, *s++);
}

priv void put_uint(KOut *o, size_t v) {
    char digits[24];
    size_t k = 0;
    do { digits[k++] = (char)('0' + v % 10); v /= 10; } while (v > 0);
    while (k > 0) put_c(o, digits[--k]);
}

/* the physical spelling, escaped as a C literal (cgen design §5.1) */
priv void put_escaped(KOut *o, KToken t) {
    static const char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < t.len; ++i) {
        unsigned char c = (unsigned char)t.ptr[i];
        switch (c) {
            case '\\': put_s(o, "\\\\"); break;
            case '"':  put_s(o, "\\\""); break;
            case '\n': put_s(o, "\\n");  break;
            case '\r': put_s(o, "\\r");  break;
            case '\t': put_s(o, "\\t");  break;
            default:
                if (c < 0x20 || c == 0x7f) {
                    put_s(o, "\\x");
                    put_c(o, hex[c >> 4]);
                    put_c(o, hex[c & 15]);
                } else {
                    put_c(o, (char)c);
                }
        }
    }
}

priv bool is_punct_byte(int c) {
    return c > 0 && strchr("[](){}.&*+-~!/%<>^|?:;=,#", c) != NULL;
}

/* The class is computed on the logical spelling [D7], in the order of cgen
   design §5.1. */
priv const char *token_class(KToken t, bool directive, TKPpKind kind) {
    if (directive) {
        switch (kind) {
            case TK_PP_IF:    return "pp-if";
            case TK_PP_ELSE:  return "pp-else";
            case TK_PP_ENDIF: return "pp-endif";
            default:          return "pp-other";
        }
    }
    if (token.is_c_word(t)) return "cword";
    if (token.is_ident(t))  return "ident";
    if (token.is_number(t)) return "number";
    if (token.is_string(t)) return "string";
    if (token.is_char(t))   return "char";
    if (is_punct_byte(lexer.peek.at(t, 0, NULL))) return "punct";
    return "other";
}

/* The engine's entry point. For now it runs up to `--stop-after=lex`: it
 * writes every token of `input` to `output`, one per line, as
 * "<line>:<col>: <class> \"<spelling>\"\n" and a last "<line>:<col>: eof\n"
 * (cgen design §5.1, without the file name, which is the tool's). It writes
 * at most output.len bytes and returns how many the whole dump needs — call
 * it with an empty output to size the buffer. Lexical diagnostics go to
 * `diagnostics`, which may be NULL. */
pub size_t dump_tokens(keel_slice_char input, keel_slice_char output,
                     KDiagnosticSink *diagnostics) {
    KOut o = { output, 0 };
    KLexer lx;
    lexer.init(&lx, input, diagnostics);

    size_t line = 1, col = 1, at = 0;
    for (;;) {
        TKPpKind kind;
        KToken t = lexer.next(&lx, &kind);
        size_t off = input.len == 0 ? 0 : (size_t)(t.ptr - input.ptr);

        /* physical position: CRLF and a lone CR are one line break */
        for (; at < off; ++at) {
            char c = input.ptr[at];
            if (c == '\n' || (c == '\r' && !(at + 1 < input.len && input.ptr[at + 1] == '\n'))) {
                line++;
                col = 1;
            } else if (c != '\r') {
                col++;
            }
        }

        put_uint(&o, line);
        put_c(&o, ':');
        put_uint(&o, col);
        put_s(&o, ": ");
        if (t.len == 0) {
            put_s(&o, "eof\n");
            break;
        }
        put_s(&o, token_class(t, lx.directive, kind));
        put_s(&o, " \"");
        put_escaped(&o, t);
        put_s(&o, "\"\n");
    }
    return o.n;
}
