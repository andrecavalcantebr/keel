/* parser/parser_scan.c — generated from parser/scan.k by cgen, C11 profile. */
#include "parser/parser_scan.h"
#include "group_depth.h"
#include "lexer.h"
#include "token.h"
#line 1 "parser/scan.k"

































void parser_scan_opaque_until(KLexer *lx, KToken first, const char *const *terminators,
                          size_t terminator_count, size_t *terminator_index_out,
                          KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken tok = first;
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_ANY);
    TKPpKind pp = TK_PP_OTHER;
    (void)pp;

    for (;;) {
        if (gd.depth == 0) {
            for (size_t i = 0; i < terminator_count; ++i) {
                if (token_is_punct(tok, terminators[i])) {
                    *terminator_index_out = i;
                    *next_out = tok;
                    return;
                }
            }
        }

        if (tok.len == 0) {
            *terminator_index_out = 0;
            *next_out = tok;
            return;
        }

        group_depth_feed(&gd, tok, pp);
        tok = lexer_next(lx, next_pp_kind_out);
        pp = *next_pp_kind_out;
    }
}























keel_slice_char parser_scan_braced_opaque(KLexer *lx, KToken open,
                                      KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken first;
    KToken last;
    bool seen_content = false;
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_BRACE);
    gd.depth = 1;

    while (true) {
        TKPpKind pp;
        KToken tok = lexer_next(lx, &pp);
        *next_pp_kind_out = pp;
        if (tok.len == 0) { *next_out = tok; break; }
        group_depth_feed(&gd, tok, pp);

        if (token_is_punct(tok, "}") && gd.depth == 0 && gd.groups == 0) {
            *next_out = lexer_next(lx, next_pp_kind_out);
            break;
        }
        if (!seen_content) {
            first = tok;
            seen_content = true;
        }
        last = tok;
    }

    if (!seen_content) {
        return (keel_slice_char){ .ptr = open.ptr + open.len, .len = 0 };
    }

    return (keel_slice_char){ .ptr = first.ptr, .len = (size_t)((last.ptr + last.len) - first.ptr) };
}












keel_slice_char parser_scan_qualified_name(KLexer *lx, KToken first,
                                       KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken last = first;
    KToken tok;

    while (true) {
        tok = lexer_next(lx, next_pp_kind_out);
        if (!token_is_punct(tok, ".")) {
            *next_out = tok;
            break;
        }
        last = lexer_next(lx, next_pp_kind_out);
    }

    return (keel_slice_char){ .ptr = first.ptr, .len = (last.ptr + last.len) - first.ptr };
}












bool parser_scan_ident_list(KLexer *lx, KToken first, KToken *out, size_t cap,
                        size_t *count_out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    size_t count = 0;
    out[count++] = first;

    while (true) {
        KToken tok = lexer_next(lx, next_pp_kind_out);
        if (!token_is_punct(tok, ",")) {
            *next_out = tok;
            break;
        }

        KToken ident = lexer_next(lx, next_pp_kind_out);
        if (count == cap) {
            *count_out = count;
            return false;
        }
        out[count++] = ident;
    }

    *count_out = count;
    return true;
}
