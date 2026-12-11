/* parser/parser_delimiters.c — generated from parser/delimiters.k by cgen, C11 profile. */
#include "parser/parser_delimiters.h"
#include "diag.h"
#include "token.h"
#line 1 "parser/delimiters.k"





























static char parser_delimiters_kind_of(KToken t) {
    if (token_is_punct(t, "(") || token_is_punct(t, ")")) return '(';
    if (token_is_punct(t, "[") || token_is_punct(t, "]")) return '[';
    if (token_is_punct(t, "{") || token_is_punct(t, "}")) return '{';
    return 0;
}

static KToken parser_delimiters_tok_at(const KAst *a, size_t i) { return keel_buffer_KLexeme_ptr(&a->tokens, i)->token; }


static bool parser_delimiters_same(const KAst *a, const size_t *x, size_t xn, const size_t *y, size_t yn) {
    if (xn != yn) return false;
    for (size_t i = 0; i < xn; i++) if (parser_delimiters_kind_of(parser_delimiters_tok_at(a, x[i])) != parser_delimiters_kind_of(parser_delimiters_tok_at(a, y[i]))) return false;
    return true;
}

static void parser_delimiters_finish(const KAst *a, parser_delimiters_Group *g, const size_t *open, size_t n, KDiagnosticSink *sink) {
    if (!g->has_result) {
        memcpy(g->result, open, n * sizeof *open);
        g->result_n = n;
        g->has_result = true;
    } else if (!g->told && !parser_delimiters_same(a, g->result, g->result_n, open, n)) {
        KToken at = parser_delimiters_tok_at(a, g->at);
        diag_emit(sink, K_DIAG_DELIMITER_MISMATCH_ACROSS_BRANCHES, at, (KDiagArgs){{ at }});
        g->told = true;
    }
}




bool parser_delimiters_check(const KAst *a, KDiagnosticSink *sink) {
    static size_t open[K_OPEN_MAX];
    static parser_delimiters_Group groups[K_GROUP_MAX];
    size_t n = 0, ng = 0, over = 0;
    bool ok = true;
    for (size_t i = 0; i < a->tokens.len; i++) {
        const KLexeme *l = keel_buffer_KLexeme_ptr(&a->tokens, i);
        if (l->pp_kind == TK_PP_IF) {
            if (ng == K_GROUP_MAX) { over++; continue; }
            parser_delimiters_Group *g = &groups[ng++];
            memcpy(g->entry, open, n * sizeof *open);
            g->entry_n = n;
            g->has_result = g->has_else = g->told = false;
            g->at = i;
            continue;
        }
        if (l->pp_kind == TK_PP_ELSE && over) continue;
        if (l->pp_kind == TK_PP_ELSE && ng) {
            parser_delimiters_Group *g = &groups[ng - 1];
            parser_delimiters_finish(a, g, open, n, sink);
            if (token_is_plain_else(l->token)) g->has_else = true;
            memcpy(open, g->entry, g->entry_n * sizeof *open);
            n = g->entry_n;
            continue;
        }
        if (l->pp_kind == TK_PP_ENDIF && over) { over--; continue; }
        if (l->pp_kind == TK_PP_ENDIF && ng) {
            parser_delimiters_Group *g = &groups[--ng];
            parser_delimiters_finish(a, g, open, n, sink);
            if (!g->has_else) parser_delimiters_finish(a, g, g->entry, g->entry_n, sink);
            if (g->told) ok = false;
            memcpy(open, g->result, g->result_n * sizeof *open);
            n = g->result_n;
            continue;
        }
        if (l->directive) continue;
        char k = parser_delimiters_kind_of(l->token);
        if (!k) continue;
        if (token_is_punct(l->token, "(") || token_is_punct(l->token, "[") || token_is_punct(l->token, "{")) {
            if (n == K_OPEN_MAX) {

                diag_emit(sink, K_DIAG_CAPACITY, l->token, (KDiagArgs){{ diag_text("delimiters nested deeper than 256: the cgen holds 256 open delimiters at once; flatten the nesting") }});
                return false;
            }
            open[n++] = i;
            continue;
        }
        if (!n) {
            diag_emit(sink, K_DIAG_UNMATCHED_DELIMITER, l->token, (KDiagArgs){{ l->token, diag_text("nothing") }});
            ok = false;
            continue;
        }
        if (parser_delimiters_kind_of(parser_delimiters_tok_at(a, open[n - 1])) != k) {
            KToken opener = parser_delimiters_tok_at(a, open[n - 1]);
            diag_emit(sink, K_DIAG_UNMATCHED_DELIMITER, l->token, (KDiagArgs){{ l->token, opener }});
            ok = false;
        }
        n--;
    }
    for (size_t i = 0; i < n; i++) {
        KToken t = parser_delimiters_tok_at(a, open[i]);
        diag_emit(sink, K_DIAG_UNMATCHED_DELIMITER, t, (KDiagArgs){{ t, diag_text("the end of the file") }});
        ok = false;
    }
    return ok;
}
