/* emit/emit_defer_scope.c — generated from emit/defer_scope.k by cgen, C11 profile. */
#include "emit/emit_defer_scope.h"
#include "emit/emit_shared.h"
#line 1 "emit/defer_scope.k"














static bool emit_defer_scope_word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}


bool emit_defer_scope_word_like(const KAst *ast, size_t i) {
    if (i >= ast->tokens.len) return false;
    KToken t = emit_shared_tok(ast, i);
    char c = t.len ? t.ptr[0] : 0;
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool emit_defer_scope_same_text(KToken a, KToken b) {
    return a.len == b.len && memcmp(a.ptr, b.ptr, a.len) == 0;
}


size_t emit_defer_scope_close_square(const KAst *ast, size_t open) {
    size_t depth = 0;
    for (size_t i = open; i < ast->tokens.len; i++) {
        if (emit_defer_scope_word(ast, i, "[")) depth++;
        else if (emit_defer_scope_word(ast, i, "]") && --depth == 0) return i;
    }
    return NO_TOKEN;
}


const KAstNode *emit_defer_scope_fn_of(const KAst *ast, size_t tok) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->body_first != NO_TOKEN && n->body_end != NO_TOKEN &&
            tok >= n->body_first && tok < n->body_end) return n;
    }
    return NULL;
}


static bool emit_defer_scope_ident(const KAst *ast, size_t i) {
    return i < ast->tokens.len && token_is_ident(emit_shared_tok(ast, i));
}











size_t emit_defer_scope_block_open(const KAst *ast, size_t from, size_t lo) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_BRACE);
    size_t stack[K_DEFER_BRACE_STACK_MAX];
    int top = 0;
    for (size_t j = lo; j < from; j++) {
        const KLexeme *l = keel_buffer_KLexeme_ptr(&ast->tokens, j);
        int before = gd.depth;
        group_depth_feed(&gd, l->token, l->pp_kind);
        while (gd.depth > before && top < K_DEFER_BRACE_STACK_MAX) { stack[top++] = j; before++; }
        while (gd.depth < before && top > 0) { top--; before--; }
    }
    return top > 0 ? stack[top - 1] : NO_TOKEN;
}


size_t emit_defer_scope_block_close(const KAst *ast, size_t open) {
    KGroupDepth gd;
    group_depth_init(&gd, K_GROUP_KIND_BRACE);
    for (size_t j = open; j < ast->tokens.len; j++) {
        const KLexeme *l = keel_buffer_KLexeme_ptr(&ast->tokens, j);
        group_depth_feed(&gd, l->token, l->pp_kind);
        if (gd.depth == 0 && emit_defer_scope_word(ast, j, "}")) return j;
    }
    return NO_TOKEN;
}



static int emit_defer_scope_block_kind(const KAst *ast, size_t open) {
    if (open == NO_TOKEN || open == 0) return 0;
    if (emit_defer_scope_word(ast, open - 1, "do")) return 1;
    if (!emit_defer_scope_word(ast, open - 1, ")")) return 0;
    size_t depth = 0;
    for (size_t q = open - 1; q-- > 0; ) {
        if (emit_defer_scope_word(ast, q, ")")) depth++;
        else if (emit_defer_scope_word(ast, q, "(")) {
            if (depth > 0) { depth--; continue; }
            if (q == 0) return 0;
            if (emit_defer_scope_word(ast, q - 1, "for") || emit_defer_scope_word(ast, q - 1, "while") || emit_defer_scope_word(ast, q - 1, "foreach")) return 1;
            if (emit_defer_scope_word(ast, q - 1, "switch")) return 2;
            return 0;
        }
    }
    return 0;
}



size_t emit_defer_scope_exit_target(const KAst *ast, const KAstNode *fn, size_t p, bool want_switch) {
    size_t lo = fn->body_first - 1;
    size_t o = emit_defer_scope_block_open(ast, p, lo);
    while (o != NO_TOKEN && o != lo) {
        int k = emit_defer_scope_block_kind(ast, o);
        if (k == 1 || (k == 2 && want_switch)) return o;
        o = emit_defer_scope_block_open(ast, o, lo);
    }
    return NO_TOKEN;
}



bool emit_defer_scope_at_fn_scope(const KAst *ast, const KAstNode *fn, size_t j) {
    size_t lo = fn->body_first - 1;
    return emit_defer_scope_block_open(ast, j, lo) == lo;
}





size_t emit_defer_scope_goto_target(const KAst *ast, const KAstNode *fn, size_t g) {
    if (!emit_defer_scope_word(ast, g + 1, ";") && !emit_defer_scope_ident(ast, g + 1)) return NO_TOKEN;
    KToken name = emit_shared_tok(ast, g + 1);
    if (name.len == 0 || !emit_defer_scope_word(ast, g + 2, ";")) return NO_TOKEN;
    size_t lo = fn->body_first - 1, label = NO_TOKEN;
    for (size_t i = fn->body_first; i < fn->body_end; i++) {
        KToken t = emit_shared_tok(ast, i);
        if (t.len != name.len || memcmp(t.ptr, name.ptr, t.len) != 0) continue;
        if (!emit_defer_scope_word(ast, i + 1, ":")) continue;
        if (!(emit_defer_scope_word(ast, i - 1, ";") || emit_defer_scope_word(ast, i - 1, "{") || emit_defer_scope_word(ast, i - 1, "}") || emit_defer_scope_word(ast, i - 1, ":")))
            continue;
        label = i;
        break;
    }
    if (label == NO_TOKEN) return NO_TOKEN;
    size_t o = emit_defer_scope_block_open(ast, label, lo);
    if (o == NO_TOKEN) return NO_TOKEN;

    for (size_t q = emit_defer_scope_block_open(ast, g, lo); q != NO_TOKEN; q = emit_defer_scope_block_open(ast, q, lo)) {
        if (q == o) return o;
        if (q == lo) break;
    }
    return o == lo ? lo : NO_TOKEN;
}

KEmJump emit_defer_scope_jump_target(const KAst *ast, const KAstNode *fn, size_t token) {
    KEmJump out = { .kind = K_EM_JUMP_INVALID, .target = NO_TOKEN };
    if (!fn) return out;
    if (emit_defer_scope_word(ast, token, "return")) {
        out.kind = K_EM_JUMP_BLOCK;
        out.target = fn->body_first - 1;
    } else if (emit_defer_scope_word(ast, token, "goto")) {
        out.target = emit_defer_scope_goto_target(ast, fn, token);
        if (out.target != NO_TOKEN) out.kind = K_EM_JUMP_BLOCK;
    } else if (emit_defer_scope_word(ast, token, "break")) {
        size_t open = NO_TOKEN;
        int owner = k_em_match_break_owner(ast, fn, token, &open);
        if (owner == 1) return (KEmJump){ .kind = K_EM_JUMP_MATCH, .target = open };
        out.target = emit_defer_scope_exit_target(ast, fn, token, true);
        if (out.target != NO_TOKEN) out.kind = K_EM_JUMP_BLOCK;
        else if (owner == 2) out.kind = K_EM_JUMP_LOCAL;
    } else if (emit_defer_scope_word(ast, token, "continue")) {
        out.target = emit_defer_scope_exit_target(ast, fn, token, false);
        if (out.target != NO_TOKEN) out.kind = K_EM_JUMP_BLOCK;
    }
    return out;
}

KEmExit emit_defer_scope_lowered_exit(const KAst *ast, const KAstNode *fn,
                          const Edit *ed, size_t count, size_t token) {
    size_t at = emit_shared_tok_off(ast, token);
    for (size_t i = 0; i < count; i++) {
        if (ed[i].flow_exit && ed[i].at == at)
            return (KEmExit){ K_EM_EXIT_GOTO,
                { .kind = K_EM_JUMP_BLOCK, .target = ed[i].flow_target } };
    }
    KEmExitKind kind = K_EM_EXIT_NONE;
    if (emit_defer_scope_word(ast, token, "return")) kind = K_EM_EXIT_RETURN;
    else if (emit_defer_scope_word(ast, token, "break")) kind = K_EM_EXIT_BREAK;
    else if (emit_defer_scope_word(ast, token, "continue")) kind = K_EM_EXIT_CONTINUE;
    else if (emit_defer_scope_word(ast, token, "goto")) kind = K_EM_EXIT_GOTO;
    if (kind == K_EM_EXIT_NONE) return (KEmExit){0};
    return (KEmExit){ kind, emit_defer_scope_jump_target(ast, fn, token) };
}
