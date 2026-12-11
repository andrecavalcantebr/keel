/*
   FILE: group_depth.k
   DESC: The depth of one delimiter kind as a scanner
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module group_depth;
import_c "engine/lexer/lexer_types.h";
import token;
/* engine/group_depth.k — the depth of one delimiter kind as a scanner
 * keeps it, per alternative of a conditional group (keel-spec §2.4;
 * lexer-design §7). No I/O, no allocation. */

pub void init(KGroupDepth *d, KGroupKind kind) {
    d->depth = 0;
    d->kind = kind;
    d->groups = 0;
    d->over = 0;
}

priv void finish(KGroupDepth *d, int depth) {
    typeof(d->g[0]) *g = &d->g[d->groups - 1];
    if (!g->has_result) { g->result = depth; g->has_result = true; }
}

/* +1 opens, -1 closes, 0 is not a delimiter of `kind` (or of any, for K_GROUP_KIND_ANY) */
priv int delta(KGroupKind kind, KToken t) {
    bool brace = token.is_punct(t, "{") || token.is_punct(t, "}");
    bool paren = token.is_punct(t, "(") || token.is_punct(t, ")");
    bool bracket = token.is_punct(t, "[") || token.is_punct(t, "]");
    bool mine = kind == K_GROUP_KIND_ANY ? (brace || paren || bracket)
              : kind == K_GROUP_KIND_BRACE ? brace : kind == K_GROUP_KIND_PAREN ? paren : bracket;
    if (!mine) return 0;
    return (token.is_punct(t, "{") || token.is_punct(t, "(") || token.is_punct(t, "[")) ? 1 : -1;
}

pub void feed(KGroupDepth *d, KToken t, TKPpKind pp) {
    if (pp == TK_PP_IF) {
        if (d->groups == K_GROUP_DEPTH_MAX) { d->over++; return; }
        typeof(d->g[0]) *g = &d->g[d->groups++];
        g->entry = d->depth;
        g->has_result = g->has_else = false;
        return;
    }
    if (pp == TK_PP_ELSE) {
        if (d->over || !d->groups) return;
        finish(d, d->depth);
        if (token.is_plain_else(t)) d->g[d->groups - 1].has_else = true;
        d->depth = d->g[d->groups - 1].entry;
        return;
    }
    if (pp == TK_PP_ENDIF) {
        if (d->over) { d->over--; return; }
        if (!d->groups) return;
        finish(d, d->depth);
        typeof(d->g[0]) *g = &d->g[--d->groups];
        d->depth = g->result;
        (void)g->has_else;      /* a group without #else has an empty alternative: it agrees, or parser.delimiters.check refused */
        return;
    }
    if (d->over) return;
    d->depth += delta(d->kind, t);
}
