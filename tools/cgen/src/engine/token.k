/*
   FILE: token.k
   DESC: Token predicates and keel words
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module token;
import_c "engine/lexer/lexer_types.h";
import_c <string.h>;
import lexer.peek;

static const char *const k_c_words[] = {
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

/* Whether the logical spelling of t — splices skipped (lexer-design §5,
   [D7]) — begins with `prefix`; and the position just past it. */
priv bool spelled_prefix(KToken t, const char *prefix, size_t *end) {
    size_t pos = 0, w;
    for (; *prefix; prefix++) {
        if (lexer.peek.at(t, pos, &w) != (unsigned char)*prefix) return false;
        pos += w;
    }
    *end = pos;
    return true;
}

pub bool starts_with(KToken t, const char *prefix) {
    size_t end;
    return spelled_prefix(t, prefix, &end);
}

pub bool spelled(KToken t, const char *s) {
    /* the first byte decides most of the comparisons; only a splice may stand before the logical one */
    if (t.len > 0 && t.ptr[0] != '\\' && t.ptr[0] != s[0]) return false;
    size_t end;
    return spelled_prefix(t, s, &end) && lexer.peek.at(t, end, NULL) < 0;
}

priv bool is_ident_byte(int c, bool first) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
           (!first && c >= '0' && c <= '9');
}

priv bool is_hex(int c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

pub bool is_c_word(KToken t) {
    size_t n = sizeof(k_c_words) / sizeof(k_c_words[0]);
    for (size_t i = 0; i < n; ++i) {
        if (spelled(t, k_c_words[i])) return true;
    }
    return false;
}

/* The C form of an identifier: ASCII letters, digits and `_`, plus the
   universal character names `\uXXXX` and `\UXXXXXXXX` (lexer-design §5); and
   not a C word. */
pub bool is_ident(KToken t) {
    size_t pos = 0, w;
    bool first = true;
    int c;
    while ((c = lexer.peek.at(t, pos, &w)) >= 0) {
        pos += w;
        if (c == '\\') {
            int u = lexer.peek.at(t, pos, &w);
            if (u != 'u' && u != 'U') return false;
            pos += w;
            for (int k = u == 'u' ? 4 : 8; k > 0; k--) {
                if (!is_hex(lexer.peek.at(t, pos, &w))) return false;
                pos += w;
            }
        } else if (!is_ident_byte(c, first)) {
            return false;
        }
        first = false;
    }
    return !first && !is_c_word(t);
}

pub bool is_ident_named(KToken t, const char *name) {
    return is_ident(t) && spelled(t, name);
}

pub bool is_c_word_named(KToken t, const char *name) {
    return is_c_word(t) && spelled(t, name);
}

/* The predicates read the logical spelling: splices are skipped (lexer-design
   §5, [D7]). `c` is the n-th logical byte of t, or -1 past the end. */
priv int logical_at(KToken t, size_t n) {
    size_t pos = 0, w;
    int c = lexer.peek.at(t, pos, &w);
    while (c >= 0 && n > 0) {
        pos += w;
        c = lexer.peek.at(t, pos, &w);
        n--;
    }
    return c;
}

priv bool is_digit(int c) {
    return c >= '0' && c <= '9';
}

/* how many logical bytes the u8, u, U or L prefix takes, if the literal
   has one */
priv size_t prefix_len(KToken t) {
    int c0 = logical_at(t, 0);
    if (c0 == 'u' && logical_at(t, 1) == '8') return 2;
    if (c0 == 'u' || c0 == 'U' || c0 == 'L') return 1;
    return 0;
}

pub bool is_number(KToken t) {
    int c0 = logical_at(t, 0);
    return is_digit(c0) || (c0 == '.' && is_digit(logical_at(t, 1)));
}

pub bool is_string(KToken t) {
    return logical_at(t, prefix_len(t)) == '"';
}

/* u8 is a char prefix since C23 */
pub bool is_char(KToken t) {
    return logical_at(t, prefix_len(t)) == '\'';
}

pub bool is_punct(KToken t, const char *spelling) {
    if (spelling == NULL) return false;
    size_t pos = 0, w;
    for (; *spelling; spelling++) {
        if (lexer.peek.at(t, pos, &w) != (unsigned char)*spelling) return false;
        pos += w;
    }
    return lexer.peek.at(t, pos, NULL) < 0;
}

/* `..`, `..<` and `..=`: the dots of a range, with the marker of its upper bound (spec §4.5) */
pub bool is_dots(KToken t) {
    return is_punct(t, "..") || is_punct(t, "..<") || is_punct(t, "..=");
}
/* `..=`: the upper bound is included */
pub bool is_inclusive_dots(KToken t) { return is_punct(t, "..="); }
pub bool is_plain_else(KToken t) {
    const char *p = t.ptr, *end = t.ptr + t.len;
    if (p >= end || *p != '#') return false;
    for (p++; p < end && (*p == ' ' || *p == '\t'); p++) ;
    if (end - p < 4 || memcmp(p, "else", 4) != 0) return false;
    p += 4;
    return p == end || !((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_');
}

/* the contextual words of keel (lexer-design §4), sorted by strcmp */
static const char *const k_contextual_words[] = {
    "ALL", "ANY", "array", "as", "byref", "constexpr", "defer",
    "dim", "else", "extent", "extern_c", "fail", "foreach", "import",
    "import_c", "instance", "keel_code", "later", "match", "modifier", "module", "now",
    "parallel", "priv", "protocol", "pub", "ref", "tags", "type", "type_h", "types",
    "walk", "win"
};

pub bool is_keel_word(KToken t) {
    for (size_t i = 0; i < sizeof k_contextual_words / sizeof *k_contextual_words; ++i)
        if (spelled(t, k_contextual_words[i])) return true;
    return false;
}
