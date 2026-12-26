/* token.c — generated from token.k by cgen, C11 profile. */
#include "token.h"
#include "lexer/lexer_peek.h"
#line 1 "token.k"












static const char *const token_k_c_words[] = {
    "_Alignas", "_Alignof", "_Atomic", "_BitInt", "_Bool", "_Complex",
    "_Decimal128", "_Decimal32", "_Decimal64", "_Generic", "_Imaginary",
    "_Noreturn", "_Static_assert", "_Thread_local",
    "alignas", "alignof", "auto", "bool", "break", "case", "char", "const",
    "constexpr", "continue", "default", "do", "double", "else", "enum",
    "extern", "false", "float", "for", "goto", "if", "inline", "int", "long",
    "nullptr", "register", "restrict", "return", "short", "signed", "sizeof",
    "static", "static_assert", "struct", "switch", "thread_local", "true",
    "typedef", "typeof", "typeof_unqual", "union", "unsigned", "void",
    "volatile", "while"
};



static bool token_spelled_prefix(KToken t, const char *prefix, size_t *end) {
    size_t pos = 0, w;
    for (; *prefix; prefix++) {
        if (lexer_peek_at(t, pos, &w) != (unsigned char)*prefix) return false;
        pos += w;
    }
    *end = pos;
    return true;
}

bool token_starts_with(KToken t, const char *prefix) {
    size_t end;
    return token_spelled_prefix(t, prefix, &end);
}

bool token_spelled(KToken t, const char *s) {

    if (t.len > 0 && t.ptr[0] != '\\' && t.ptr[0] != s[0]) return false;
    size_t end;
    return token_spelled_prefix(t, s, &end) && lexer_peek_at(t, end, NULL) < 0;
}

static bool token_is_ident_byte(int c, bool first) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
           (!first && c >= '0' && c <= '9');
}

static bool token_is_hex(int c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

bool token_is_c_word(KToken t) {
    size_t n = sizeof(token_k_c_words) / sizeof(token_k_c_words[0]);
    for (size_t i = 0; i < n; ++i) {
        if (token_spelled(t, token_k_c_words[i])) return true;
    }
    return false;
}




bool token_is_ident(KToken t) {
    size_t pos = 0, w;
    bool first = true;
    int c;
    while ((c = lexer_peek_at(t, pos, &w)) >= 0) {
        pos += w;
        if (c == '\\') {
            int u = lexer_peek_at(t, pos, &w);
            if (u != 'u' && u != 'U') return false;
            pos += w;
            for (int k = u == 'u' ? 4 : 8; k > 0; k--) {
                if (!token_is_hex(lexer_peek_at(t, pos, &w))) return false;
                pos += w;
            }
        } else if (!token_is_ident_byte(c, first)) {
            return false;
        }
        first = false;
    }
    return !first && !token_is_c_word(t);
}

bool token_is_ident_named(KToken t, const char *name) {
    return token_is_ident(t) && token_spelled(t, name);
}

bool token_is_c_word_named(KToken t, const char *name) {
    return token_is_c_word(t) && token_spelled(t, name);
}



static int token_logical_at(KToken t, size_t n) {
    size_t pos = 0, w;
    int c = lexer_peek_at(t, pos, &w);
    while (c >= 0 && n > 0) {
        pos += w;
        c = lexer_peek_at(t, pos, &w);
        n--;
    }
    return c;
}

static bool token_is_digit(int c) {
    return c >= '0' && c <= '9';
}



static size_t token_prefix_len(KToken t) {
    int c0 = token_logical_at(t, 0);
    if (c0 == 'u' && token_logical_at(t, 1) == '8') return 2;
    if (c0 == 'u' || c0 == 'U' || c0 == 'L') return 1;
    return 0;
}

bool token_is_number(KToken t) {
    int c0 = token_logical_at(t, 0);
    return token_is_digit(c0) || (c0 == '.' && token_is_digit(token_logical_at(t, 1)));
}

bool token_is_string(KToken t) {
    return token_logical_at(t, token_prefix_len(t)) == '"';
}


bool token_is_char(KToken t) {
    return token_logical_at(t, token_prefix_len(t)) == '\'';
}

bool token_is_punct(KToken t, const char *spelling) {
    if (spelling == NULL) return false;
    size_t pos = 0, w;
    for (; *spelling; spelling++) {
        if (lexer_peek_at(t, pos, &w) != (unsigned char)*spelling) return false;
        pos += w;
    }
    return lexer_peek_at(t, pos, NULL) < 0;
}


bool token_is_dots(KToken t) {
    return token_is_punct(t, "..") || token_is_punct(t, "..<") || token_is_punct(t, "..=");
}

bool token_is_inclusive_dots(KToken t) { return token_is_punct(t, "..="); }
bool token_is_plain_else(KToken t) {
    const char *p = t.ptr, *end = t.ptr + t.len;
    if (p >= end || *p != '#') return false;
    for (p++; p < end && (*p == ' ' || *p == '\t'); p++) ;
    if (end - p < 4 || memcmp(p, "else", 4) != 0) return false;
    p += 4;
    return p == end || !((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_');
}


static const char *const token_k_contextual_words[] = {
    "ALL", "ANY", "array", "as", "byref", "constexpr", "defer",
    "dim", "else", "extent", "extern_c", "fail", "foreach", "import",
    "import_c", "instance", "keel_code", "later", "match", "modifier", "module", "now",
    "parallel", "priv", "protocol", "pub", "ref", "tags", "type", "type_h", "types",
    "walk", "win"
};

bool token_is_keel_word(KToken t) {
    for (size_t i = 0; i < sizeof token_k_contextual_words / sizeof *token_k_contextual_words; ++i)
        if (token_spelled(t, token_k_contextual_words[i])) return true;
    return false;
}
