/*
   FILE: delimiters.k
   DESC: Parser: delimiter balance across conditional groups
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module parser.delimiters;
/* The structural consumer of lexer-design §7 and keel-spec §2.4: `()`, `[]`
 * and `{}` balance in every alternative of a conditional group, and all the
 * alternatives of a group leave the same openings behind. The lexer only
 * delimits; this pass pairs. */
import_c "engine/ast_types.h";
import_c "engine/parser/parser_types.h";
import_c <string.h>;
import token;
import diag;


#define K_OPEN_MAX 256
#define K_GROUP_MAX 64      /* C requires 63 levels of conditional nesting (C11 5.2.4.1) */

typedef struct {
    size_t entry[K_OPEN_MAX], entry_n;      /* the openings when the group began */
    size_t result[K_OPEN_MAX], result_n;    /* those the first alternative left */
    bool has_result, has_else, told;
    size_t at;                              /* the `#if` */
} Group;

priv char kind_of(KToken t) {
    if (token.is_punct(t, "(") || token.is_punct(t, ")")) return '(';
    if (token.is_punct(t, "[") || token.is_punct(t, "]")) return '[';
    if (token.is_punct(t, "{") || token.is_punct(t, "}")) return '{';
    return 0;
}

priv KToken tok_at(const KAst *a, size_t i) { return keel_buffer_KLexeme_ptr(&a->tokens, i)->token; }

/* two stacks of openings agree when they open the same kinds, in order */
priv bool same(const KAst *a, const size_t *x, size_t xn, const size_t *y, size_t yn) {
    if (xn != yn) return false;
    for (size_t i = 0; i < xn; i++) if (kind_of(tok_at(a, x[i])) != kind_of(tok_at(a, y[i]))) return false;
    return true;
}

priv void finish(const KAst *a, Group *g, const size_t *open, size_t n, KDiagnosticSink *sink) {
    if (!g->has_result) {
        memcpy(g->result, open, n * sizeof *open);
        g->result_n = n;
        g->has_result = true;
    } else if (!g->told && !same(a, g->result, g->result_n, open, n)) {
        KToken at = tok_at(a, g->at);
        diag.emit(sink, K_DIAG_DELIMITER_MISMATCH_ACROSS_BRANCHES, at, (KDiagArgs){{ at }});
        g->told = true;
    }
}

/* keel-spec §2.4: `()`, `[]` and `{}` pair in every alternative of a
   conditional group, and the alternatives agree (unmatched-delimiter,
   delimiter-mismatch-across-branches). */
pub bool check(const KAst *a, KDiagnosticSink *sink) {
    static size_t open[K_OPEN_MAX];
    static Group groups[K_GROUP_MAX];
    size_t n = 0, ng = 0, over = 0;     /* over: groups nested past K_GROUP_MAX, whose #else/#endif must not reach the others */
    bool ok = true;
    for (size_t i = 0; i < a->tokens.len; i++) {
        const KLexeme *l = keel_buffer_KLexeme_ptr(&a->tokens, i);
        if (l->pp_kind == TK_PP_IF) {
            if (ng == K_GROUP_MAX) { over++; continue; }
            Group *g = &groups[ng++];
            memcpy(g->entry, open, n * sizeof *open);
            g->entry_n = n;
            g->has_result = g->has_else = g->told = false;
            g->at = i;
            continue;
        }
        if (l->pp_kind == TK_PP_ELSE && over) continue;
        if (l->pp_kind == TK_PP_ELSE && ng) {
            Group *g = &groups[ng - 1];
            finish(a, g, open, n, sink);
            if (token.is_plain_else(l->token)) g->has_else = true;
            memcpy(open, g->entry, g->entry_n * sizeof *open);
            n = g->entry_n;
            continue;
        }
        if (l->pp_kind == TK_PP_ENDIF && over) { over--; continue; }
        if (l->pp_kind == TK_PP_ENDIF && ng) {
            Group *g = &groups[--ng];
            finish(a, g, open, n, sink);
            if (!g->has_else) finish(a, g, g->entry, g->entry_n, sink);     /* the empty alternative */
            if (g->told) ok = false;
            memcpy(open, g->result, g->result_n * sizeof *open);
            n = g->result_n;
            continue;
        }
        if (l->directive) continue;
        char k = kind_of(l->token);
        if (!k) continue;
        if (token.is_punct(l->token, "(") || token.is_punct(l->token, "[") || token.is_punct(l->token, "{")) {
            if (n == K_OPEN_MAX) {
                /* dropping the opening would make its closing look unpaired: say the limit instead, once */
                diag.emit(sink, K_DIAG_CAPACITY, l->token, (KDiagArgs){{ diag.text("delimiters nested deeper than 256: the cgen holds 256 open delimiters at once; flatten the nesting") }});
                return false;
            }
            open[n++] = i;
            continue;
        }
        if (!n) {
            diag.emit(sink, K_DIAG_UNMATCHED_DELIMITER, l->token, (KDiagArgs){{ l->token, diag.text("nothing") }});
            ok = false;
            continue;
        }
        if (kind_of(tok_at(a, open[n - 1])) != k) {
            KToken opener = tok_at(a, open[n - 1]);
            diag.emit(sink, K_DIAG_UNMATCHED_DELIMITER, l->token, (KDiagArgs){{ l->token, opener }});
            ok = false;
        }
        n--;
    }
    for (size_t i = 0; i < n; i++) {
        KToken t = tok_at(a, open[i]);
        diag.emit(sink, K_DIAG_UNMATCHED_DELIMITER, t, (KDiagArgs){{ t, diag.text("the end of the file") }});
        ok = false;
    }
    return ok;
}
