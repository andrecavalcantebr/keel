/* lexer/lexer_scan.c — generated from lexer/scan.k by cgen, C11 profile. */
#include "lexer/lexer_scan.h"
#include "lexer/lexer_peek.h"
#line 1 "lexer/scan.k"
















static const lexer_scan_KPpWord lexer_scan_k_pp_words[] = {
    { "if",       TK_PP_IF    },
    { "ifdef",    TK_PP_IF    },
    { "ifndef",   TK_PP_IF    },
    { "elif",     TK_PP_ELSE  },
    { "elifdef",  TK_PP_ELSE  },
    { "elifndef", TK_PP_ELSE  },
    { "else",     TK_PP_ELSE  },
    { "endif",    TK_PP_ENDIF },
};

size_t lexer_scan_directive(keel_slice_char source, size_t pos, TKPpKind *pp_kind_out) {
    size_t start = pos;
    size_t offset = pos;


    offset += 1;


    size_t width;
    int ch;
    while ((ch = lexer_peek_at(source, offset, &width)) != -1) {
        if (ch == ' ' || ch == '\t') {
            offset += width;
        } else {
            break;
        }
    }


    char keyword[9];
    size_t keyword_len = 0;
    size_t keyword_offset = offset;

    while (keyword_len < 8) {
        int c = lexer_peek_at(source, keyword_offset, &width);
        if (c == -1 || (!(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z'))) {
            break;
        }
        keyword[keyword_len++] = (char)c;
        keyword_offset += width;
    }


    keyword[keyword_len] = '\0';


    TKPpKind kind = TK_PP_OTHER;
    if (pp_kind_out != NULL) {
        for (size_t i = 0; i < sizeof(lexer_scan_k_pp_words)/sizeof(lexer_scan_k_pp_words[0]); ++i) {
            const char *word = lexer_scan_k_pp_words[i].word;
            size_t word_len = strlen(word);
            if (word_len == keyword_len && memcmp(word, keyword, keyword_len) == 0) {
                kind = lexer_scan_k_pp_words[i].kind;
                break;
            }
        }
        *pp_kind_out = kind;
    }


    offset = start;
    while (1) {
        int c = lexer_peek_at(source, offset, &width);
        if (c == -1) {
            return offset;
        }
        offset += width;
        if (c == '\n' || c == '\r') {

            if (c == '\r') {
                int next = lexer_peek_at(source, offset, &width);
                if (next == '\n') {
                    offset += width;
                }
            }
            return offset;
        }
    }


    return offset;
}

size_t lexer_scan_identifier(keel_slice_char source, size_t pos) {
    while (true) {
        size_t w0;
        int ch = lexer_peek_at(source, pos, &w0);
        if (ch == -1) {
            break;
        }


        if (ch == '\\') {
            size_t width;
            int next_ch = lexer_peek_at(source, pos + w0, &width);
            if (next_ch == 'u' || next_ch == 'U') {
                size_t hex_pos = pos + w0 + width;
                bool valid = true;
                int hex_count = (next_ch == 'u') ? 4 : 8;

                for (int i = 0; i < hex_count; ++i) {
                    int hex_ch = lexer_peek_at(source, hex_pos, &width);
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

                    break;
                }
            }
        }


        if ((ch >= 'a' && ch <= 'z') ||
            (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') ||
            ch == '_') {
            pos += w0;
            continue;
        }


        break;
    }

    return pos;
}

size_t lexer_scan_number(keel_slice_char source, size_t pos) {
    int last_byte = -1;
    size_t current_pos = pos;

    while (true) {
        size_t width;
        int byte = lexer_peek_at(source, current_pos, &width);
        if (byte == -1) {
            break;
        }


        if ((byte >= '0' && byte <= '9') ||
            (byte >= 'a' && byte <= 'z') ||
            (byte >= 'A' && byte <= 'Z') ||
            byte == '_') {
            current_pos += width;
            last_byte = byte;
            continue;
        }


        if (byte == '.') {
            size_t next_pos = current_pos + width;
            size_t next_width;
            int next_byte = lexer_peek_at(source, next_pos, &next_width);
            if (next_byte == '.') {
                break;
            } else {

                current_pos += width;
                last_byte = byte;
                continue;
            }
        }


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


        break;
    }

    return current_pos;
}

size_t lexer_scan_quoted(keel_slice_char source, size_t pos, bool *unterminated_out) {
    size_t current = pos;
    size_t width = 0;
    int ch = lexer_peek_at(source, pos, &width);
    char opener = 0;


    if (ch == '"' || ch == '\'') {
        opener = ch;
        current += width;
    } else if (ch == 'u' || ch == 'U' || ch == 'L') {
        size_t next_pos = current + width;
        int next_ch = lexer_peek_at(source, next_pos, &width);
        if (ch == 'u' && next_ch == '8') {

            current = next_pos + width;
            next_pos = current;
            next_ch = lexer_peek_at(source, next_pos, &width);
            if (next_ch != '"' && next_ch != '\'') {
                return current;
            }
            opener = next_ch;
            current = next_pos + width;
        } else {

            current = next_pos + width;
            opener = next_ch;
        }
    } else {

        return current;
    }


    while (1) {
        ch = lexer_peek_at(source, current, &width);
        if (ch == -1) {

            if (unterminated_out != NULL)
                *unterminated_out = true;
            return current;
        }

        if (ch == opener) {

            current += width;
            if (unterminated_out != NULL)
                *unterminated_out = false;
            return current;
        } else if (ch == '\\') {

            current += width;
            size_t next_pos = current;
            int next_ch = lexer_peek_at(source, current, &next_pos);
            if (next_ch == -1) {

                if (unterminated_out != NULL)
                    *unterminated_out = true;
                return current;
            }
            current += next_pos;
        } else if (ch == '\n' || ch == '\r') {

            if (unterminated_out != NULL)
                *unterminated_out = true;
            return current;
        } else {

            current += width;
        }
    }


    return current;
}

static const char *const lexer_scan_k_punct_3[] = { "...", "<<=", ">>=" };

static const char *const lexer_scan_k_punct_2[] = {
    "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||",
    "*=", "/=", "%=", "+=", "-=", "&=", "^=", "|=", "##", ".."
};

static const char *const lexer_scan_k_punct_1[] = {
    "[", "]", "(", ")", "{", "}", ".", "&", "*", "+", "-", "~", "!", "/",
    "%", "<", ">", "^", "|", "?", ":", ";", "=", ",", "#"
};

size_t lexer_scan_punct(keel_slice_char source, size_t pos) {
    size_t width_out;
    int b1 = lexer_peek_at(source, pos, &width_out);
    if (b1 == -1) return pos;

    size_t p1 = width_out;
    int b2 = lexer_peek_at(source, pos + p1, &width_out);
    if (b2 == -1) {

        for (size_t i = 0; i < sizeof(lexer_scan_k_punct_1)/sizeof(*lexer_scan_k_punct_1); ++i) {
            if (lexer_scan_k_punct_1[i][0] == b1) {
                return pos + p1;
            }
        }
        return pos + p1;
    }

    size_t p2 = p1 + width_out;
    int b3 = lexer_peek_at(source, pos + p2, &width_out);
    if (b3 == -1) {

        for (size_t i = 0; i < sizeof(lexer_scan_k_punct_2)/sizeof(*lexer_scan_k_punct_2); ++i) {
            if (lexer_scan_k_punct_2[i][0] == b1 && lexer_scan_k_punct_2[i][1] == b2) {
                return pos + p2;
            }
        }
        for (size_t i = 0; i < sizeof(lexer_scan_k_punct_1)/sizeof(*lexer_scan_k_punct_1); ++i) {
            if (lexer_scan_k_punct_1[i][0] == b1) {
                return pos + p1;
            }
        }
        return pos + p1;
    }




    if (b1 == '.' && b2 == '.' && (b3 == '=' || b3 == '<')) {
        size_t after = pos + p2 + width_out;
        int b4 = lexer_peek_at(source, after, &width_out);
        if (b3 == '=' || b4 != '=') return after;
    }
    for (size_t i = 0; i < sizeof(lexer_scan_k_punct_3)/sizeof(*lexer_scan_k_punct_3); ++i) {
        if (lexer_scan_k_punct_3[i][0] == b1 && lexer_scan_k_punct_3[i][1] == b2 && lexer_scan_k_punct_3[i][2] == b3) {
            return pos + p2 + width_out;
        }
    }

    for (size_t i = 0; i < sizeof(lexer_scan_k_punct_2)/sizeof(*lexer_scan_k_punct_2); ++i) {
        if (lexer_scan_k_punct_2[i][0] == b1 && lexer_scan_k_punct_2[i][1] == b2) {
            return pos + p2;
        }
    }

    for (size_t i = 0; i < sizeof(lexer_scan_k_punct_1)/sizeof(*lexer_scan_k_punct_1); ++i) {
        if (lexer_scan_k_punct_1[i][0] == b1) {
            return pos + p1;
        }
    }


    return pos + p1;
}





size_t lexer_scan_skip_trivia(keel_slice_char source, size_t pos) {
    while (pos < source.len) {
        size_t w1, w2;
        int c = lexer_peek_at(source, pos, &w1);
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
        int next = lexer_peek_at(source, pos + w1, &w2);


        if (next == '/') {
            pos += w1 + w2;
            for (;;) {
                int ch = lexer_peek_at(source, pos, &w1);
                if (ch < 0 || ch == '\n' || ch == '\r') {
                    break;
                }
                pos += w1;
            }
            continue;
        }


        if (next == '*') {
            pos += w1 + w2;
            for (;;) {
                int ch = lexer_peek_at(source, pos, &w1);
                if (ch < 0) {
                    return source.len;
                }
                if (ch == '*' && lexer_peek_at(source, pos + w1, &w2) == '/') {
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
