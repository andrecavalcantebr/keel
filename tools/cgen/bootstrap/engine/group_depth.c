/* group_depth.c — generated from group_depth.k by cgen, C11 profile. */
#include "group_depth.h"
#include "token.h"
#line 1 "group_depth.k"














void group_depth_init(KGroupDepth *d, KGroupKind kind) {
    d->depth = 0;
    d->kind = kind;
    d->groups = 0;
    d->over = 0;
}

static void group_depth_finish(KGroupDepth *d, int depth) {
    typeof(d->g[0]) *g = &d->g[d->groups - 1];
    if (!g->has_result) { g->result = depth; g->has_result = true; }
}


static int group_depth_delta(KGroupKind kind, KToken t) {
    bool brace = token_is_punct(t, "{") || token_is_punct(t, "}");
    bool paren = token_is_punct(t, "(") || token_is_punct(t, ")");
    bool bracket = token_is_punct(t, "[") || token_is_punct(t, "]");
    bool mine = kind == K_GROUP_KIND_ANY ? (brace || paren || bracket)
              : kind == K_GROUP_KIND_BRACE ? brace : kind == K_GROUP_KIND_PAREN ? paren : bracket;
    if (!mine) return 0;
    return (token_is_punct(t, "{") || token_is_punct(t, "(") || token_is_punct(t, "[")) ? 1 : -1;
}

void group_depth_feed(KGroupDepth *d, KToken t, TKPpKind pp) {
    if (pp == TK_PP_IF) {
        if (d->groups == K_GROUP_DEPTH_MAX) { d->over++; return; }
        typeof(d->g[0]) *g = &d->g[d->groups++];
        g->entry = d->depth;
        g->has_result = g->has_else = false;
        return;
    }
    if (pp == TK_PP_ELSE) {
        if (d->over || !d->groups) return;
        group_depth_finish(d, d->depth);
        if (token_is_plain_else(t)) d->g[d->groups - 1].has_else = true;
        d->depth = d->g[d->groups - 1].entry;
        return;
    }
    if (pp == TK_PP_ENDIF) {
        if (d->over) { d->over--; return; }
        if (!d->groups) return;
        group_depth_finish(d, d->depth);
        typeof(d->g[0]) *g = &d->g[--d->groups];
        d->depth = g->result;
        (void)g->has_else;
        return;
    }
    if (d->over) return;
    d->depth += group_depth_delta(d->kind, t);
}
