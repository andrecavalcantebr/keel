/*
   FILE: scan.k
   DESC: Lexer scanners for each token class
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module lexer.scan;
import_c "engine/lexer/lexer_types.h";
import_c <string.h>;
import lexer.peek;


/* WORKAROUND: the emitter does not cover a struct written inline as the element type of a static
   table (implementation-limit); the element gets a name, the table is the same. Report: cgen-em-keel L1. */
typedef struct { const char *word; TKPpKind kind; } KPpWord;
static const KPpWord k_pp_words[] = {
    { "if",       TK_PP_IF    },
    { "ifdef",    TK_PP_IF    },
    { "ifndef",   TK_PP_IF    },
    { "elif",     TK_PP_ELSE  },
    { "elifdef",  TK_PP_ELSE  },
    { "elifndef", TK_PP_ELSE  },
    { "else",     TK_PP_ELSE  },
    { "endif",    TK_PP_ENDIF },
};

pub size_t directive(keel_slice_char source, size_t pos, TKPpKind *pp_kind_out) {
    size_t start = pos;
    size_t offset = pos;

    // Skip the '#' itself
    offset += 1;

    // Skip horizontal whitespace (space or tab)
    size_t width;
    int ch;
    while ((ch = lexer.peek.at(source, offset, &width)) != -1) {
        if (ch == ' ' || ch == '\t') {
            offset += width;
        } else {
            break;
        }
    }

    // Read the keyword into a local buffer
    char keyword[9]; // 8 chars + null terminator
    size_t keyword_len = 0;
    size_t keyword_offset = offset;

    while (keyword_len < 8) {
        int c = lexer.peek.at(source, keyword_offset, &width);
        if (c == -1 || (!(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z'))) {
            break;
        }
        keyword[keyword_len++] = (char)c;
        keyword_offset += width;
    }

    // Null terminate for comparison
    keyword[keyword_len] = '\0';

    // Classify the directive
    TKPpKind kind = TK_PP_OTHER;
    if (pp_kind_out != NULL) {
        for (size_t i = 0; i < sizeof(k_pp_words)/sizeof(k_pp_words[0]); ++i) {
            const char *word = k_pp_words[i].word;
            size_t word_len = strlen(word);
            if (word_len == keyword_len && memcmp(word, keyword, keyword_len) == 0) {
                kind = k_pp_words[i].kind;
                break;
            }
        }
        *pp_kind_out = kind;
    }

    // Find the end of the token: scan to the next newline or end of input
    offset = start;
    while (1) {
        int c = lexer.peek.at(source, offset, &width);
        if (c == -1) {
            return offset;  // End of input
        }
        offset += width;
        if (c == '\n' || c == '\r') {
            // Include the newline in the token
            if (c == '\r') {
                int next = lexer.peek.at(source, offset, &width);
                if (next == '\n') {
                    offset += width;  // Skip \n after \r
                }
            }
            return offset;
        }
    }

    // Unreachable
    return offset;
}

pub size_t identifier(keel_slice_char source, size_t pos) {
    while (true) {
        size_t w0;
        int ch = lexer.peek.at(source, pos, &w0);
        if (ch == -1) {
            break;
        }

        // Rule 1: universal character name
        if (ch == '\\') {
            size_t width;
            int next_ch = lexer.peek.at(source, pos + w0, &width);
            if (next_ch == 'u' || next_ch == 'U') {
                size_t hex_pos = pos + w0 + width;
                bool valid = true;
                int hex_count = (next_ch == 'u') ? 4 : 8;

                for (int i = 0; i < hex_count; ++i) {
                    int hex_ch = lexer.peek.at(source, hex_pos, &width);
                    if (hex_ch == -1) {
                        valid = false;
                        break;
                    }
                    if (!((hex_ch >= '0' && hex_ch <= '9') ||
                          (hex_ch >= 'a' && hex_ch <= 'f') ||
                          (hex_ch >= 'A' && hex_ch <= 'F'))) {
                        valid = false;
                        break;
                    }
                    hex_pos += width;
                }

                if (valid) {
                    pos = hex_pos;
                    continue;
                } else {
                    // Malformed universal character name, stop here
                    break;
                }
            }
        }

        // Rule 2: ASCII letter, digit, or underscore
        if ((ch >= 'a' && ch <= 'z') ||
            (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') ||
            ch == '_') {
            pos += w0;
            continue;
        }

        // Rule 3: anything else stops the scan
        break;
    }

    return pos;
}

pub size_t number(keel_slice_char source, size_t pos) {
    int last_byte = -1;
    size_t current_pos = pos;

    while (true) {
        size_t width;
        int byte = lexer.peek.at(source, current_pos, &width);
        if (byte == -1) {
            break;
        }

        // Rule 1: digit, letter, or underscore
        if ((byte >= '0' && byte <= '9') ||
            (byte >= 'a' && byte <= 'z') ||
            (byte >= 'A' && byte <= 'Z') ||
            byte == '_') {
            current_pos += width;
            last_byte = byte;
            continue;
        }

        // Rule 2: Check for '..' sequence
        if (byte == '.') {
            size_t next_pos = current_pos + width;
            size_t next_width;
            int next_byte = lexer.peek.at(source, next_pos, &next_width);
            if (next_byte == '.') {
                break; // Stop before the dot
            } else {
                // Consume the dot and continue
                current_pos += width;
                last_byte = byte;
                continue;
            }
        }

        // Rule 3: '+' or '-' only if preceded by 'e', 'E', 'p', or 'P'
        if (byte == '+' || byte == '-') {
            if (last_byte == 'e' || last_byte == 'E' ||
                last_byte == 'p' || last_byte == 'P') {
                current_pos += width;
                last_byte = byte;
                continue;
            } else {
                break;
            }
        }

        // Anything else stops the scan
        break;
    }

    return current_pos;
}

pub size_t quoted(keel_slice_char source, size_t pos, bool *unterminated_out) {
    size_t current = pos;
    size_t width = 0;
    int ch = lexer.peek.at(source, pos, &width);
    char opener = 0;

    // Step 1: Skip prefix and find opener
    if (ch == '"' || ch == '\'') {
        opener = ch;
        current += width;
    } else if (ch == 'u' || ch == 'U' || ch == 'L') {
        size_t next_pos = current + width;
        int next_ch = lexer.peek.at(source, next_pos, &width);
        if (ch == 'u' && next_ch == '8') {
            // Skip u8 prefix
            current = next_pos + width;
            next_pos = current;
            next_ch = lexer.peek.at(source, next_pos, &width);
            if (next_ch != '"' && next_ch != '\'') {
                return current;
            }
            opener = next_ch;   /* u8 before a char is C23 */
            current = next_pos + width;
        } else {
            // Skip u, U, or L prefix
            current = next_pos + width;
            opener = next_ch;
        }
    } else {
        // No valid opener found
        return current;
    }

    // Step 2: Scan until end of literal
    while (1) {
        ch = lexer.peek.at(source, current, &width);
        if (ch == -1) {
            // End of input
            if (unterminated_out != NULL)
                *unterminated_out = true;
            return current;
        }

        if (ch == opener) {
            // Found closing quote
            current += width;
            if (unterminated_out != NULL)
                *unterminated_out = false;
            return current;
        } else if (ch == '\\') {
            // Escape sequence
            current += width;
            size_t next_pos = current;
            int next_ch = lexer.peek.at(source, current, &next_pos);
            if (next_ch == -1) {
                // Trailing backslash at end of input
                if (unterminated_out != NULL)
                    *unterminated_out = true;
                return current;
            }
            current += next_pos;
        } else if (ch == '\n' || ch == '\r') {
            // Unescaped newline
            if (unterminated_out != NULL)
                *unterminated_out = true;
            return current;
        } else {
            // Regular character
            current += width;
        }
    }

    // Should never reach here
    return current;
}

static const char *const k_punct_3[] = { "...", "<<=", ">>=" };

static const char *const k_punct_2[] = {
    "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||",
    "*=", "/=", "%=", "+=", "-=", "&=", "^=", "|=", "##", ".."
};

static const char *const k_punct_1[] = {
    "[", "]", "(", ")", "{", "}", ".", "&", "*", "+", "-", "~", "!", "/",
    "%", "<", ">", "^", "|", "?", ":", ";", "=", ",", "#"
};

pub size_t punct(keel_slice_char source, size_t pos) {
    size_t width_out;
    int b1 = lexer.peek.at(source, pos, &width_out);
    if (b1 == -1) return pos;

    size_t p1 = width_out;
    int b2 = lexer.peek.at(source, pos + p1, &width_out);
    if (b2 == -1) {
        // Only one byte available
        for (size_t i = 0; i < sizeof(k_punct_1)/sizeof(*k_punct_1); ++i) {
            if (k_punct_1[i][0] == b1) {
                return pos + p1;
            }
        }
        return pos + p1;
    }

    size_t p2 = p1 + width_out;
    int b3 = lexer.peek.at(source, pos + p2, &width_out);
    if (b3 == -1) {
        // Only two bytes available
        for (size_t i = 0; i < sizeof(k_punct_2)/sizeof(*k_punct_2); ++i) {
            if (k_punct_2[i][0] == b1 && k_punct_2[i][1] == b2) {
                return pos + p2;
            }
        }
        for (size_t i = 0; i < sizeof(k_punct_1)/sizeof(*k_punct_1); ++i) {
            if (k_punct_1[i][0] == b1) {
                return pos + p1;
            }
        }
        return pos + p1;
    }

    // Three bytes available
    /* the bound markers of a range (spec §4.5): `..<` and `..=` are one token with the `..`, so that the
       parser reads `a..<b` as `a`, the dots and `b`. `..<=` stays `..` and `<=`, which the parser refuses. */
    if (b1 == '.' && b2 == '.' && (b3 == '=' || b3 == '<')) {
        size_t after = pos + p2 + width_out;
        int b4 = lexer.peek.at(source, after, &width_out);
        if (b3 == '=' || b4 != '=') return after;
    }
    for (size_t i = 0; i < sizeof(k_punct_3)/sizeof(*k_punct_3); ++i) {
        if (k_punct_3[i][0] == b1 && k_punct_3[i][1] == b2 && k_punct_3[i][2] == b3) {
            return pos + p2 + width_out;
        }
    }

    for (size_t i = 0; i < sizeof(k_punct_2)/sizeof(*k_punct_2); ++i) {
        if (k_punct_2[i][0] == b1 && k_punct_2[i][1] == b2) {
            return pos + p2;
        }
    }

    for (size_t i = 0; i < sizeof(k_punct_1)/sizeof(*k_punct_1); ++i) {
        if (k_punct_1[i][0] == b1) {
            return pos + p1;
        }
    }

    // Fallback: consume one byte
    return pos + p1;
}

/* Spaces, tabs and comments (lexer-design §4). Newlines are the caller's,
   because they make the line clean. Every byte is peeked with its own width:
   a splice may sit before any of them, so `/` + splice + `*` still opens a
   comment and `*` + splice + `/` still closes one. */
pub size_t skip_trivia(keel_slice_char source, size_t pos) {
    while (pos < source.len) {
        size_t w1, w2;
        int c = lexer.peek.at(source, pos, &w1);
        if (c < 0) {
            break;
        }

        if (c == ' ' || c == '\t') {
            pos += w1;
            continue;
        }

        if (c != '/') {
            break;
        }
        int next = lexer.peek.at(source, pos + w1, &w2);

        /* line comment: up to, not including, the logical newline */
        if (next == '/') {
            pos += w1 + w2;
            for (;;) {
                int ch = lexer.peek.at(source, pos, &w1);
                if (ch < 0 || ch == '\n' || ch == '\r') {
                    break;
                }
                pos += w1;
            }
            continue;
        }

        /* block comment: up to the first `*` `/`; unclosed, up to EOF */
        if (next == '*') {
            pos += w1 + w2;
            for (;;) {
                int ch = lexer.peek.at(source, pos, &w1);
                if (ch < 0) {
                    return source.len;
                }
                if (ch == '*' && lexer.peek.at(source, pos + w1, &w2) == '/') {
                    pos += w1 + w2;
                    break;
                }
                pos += w1;
            }
            continue;
        }

        break;
    }

    return pos;
}
