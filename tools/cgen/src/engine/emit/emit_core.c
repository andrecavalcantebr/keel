/* engine/emit/emit_core.c — the helpers that emit.c and the construction files
 * share: token offsets, line arithmetic, the line builder, the edit list
 * (emit_internal.h). No I/O, no allocation. */
#include <string.h>
#include "engine/emit/emit_internal.h"

static size_t off_of(const KAst *ast, const char *p) { return (size_t)(p - ast->source.ptr); }

KToken k_em_tok(const KAst *ast, size_t i) {
    return keel_buffer_KLexeme_ptr(&ast->tokens, i)->token;
}
size_t k_em_tok_off(const KAst *ast, size_t i) { return off_of(ast, k_em_tok(ast, i).ptr); }
size_t k_em_tok_end(const KAst *ast, size_t i) { return k_em_tok_off(ast, i) + k_em_tok(ast, i).len; }
/* the first token in [lo, hi) that starts at or after offset `off` (hi when none): the tokens are in
 * source order, so a line's loop over a long span starts here and not at the span's first token */
size_t k_em_first_tok_from(const KAst *ast, size_t lo, size_t hi, size_t off) {
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (k_em_tok_off(ast, mid) >= off) hi = mid; else lo = mid + 1;
    }
    return lo;
}
size_t k_em_first_off(const Emit *e, const KAstNode *n) { return k_em_tok_off(e->ast, n->first); }
size_t k_em_last_end(const Emit *e, const KAstNode *n) { return k_em_tok_end(e->ast, n->end - 1); }

bool k_em_text_is(KToken t, const char *s) {
    size_t n = strlen(s);
    /* `..` asks for the dots of a range, with or without the marker of its bound (`..<`, `..=`; spec §4.5);
       a site that treats the marker differently asks k_token_is_inclusive_dots */
    if (n == 2 && s[0] == '.' && s[1] == '.') return k_token_is_dots(t);
    return t.len == n && memcmp(t.ptr, s, n) == 0;
}
bool k_em_is_visibility(KToken t) { return k_em_text_is(t, "pub") || k_em_text_is(t, "priv"); }
bool k_em_is_keel(keel_slice_char m) { return m.len == 4 && memcmp(m.ptr, "keel", 4) == 0; }

size_t k_em_line_start(const Emit *e, size_t off) {
    const char *s = e->ast->source.ptr;
    while (off > 0 && s[off - 1] != '\n') off--;
    return off;
}
size_t k_em_line_end(const Emit *e, size_t off) {
    const char *s = e->ast->source.ptr;
    size_t len = e->ast->source.len;
    while (off < len && s[off] != '\n') off++;
    return off < len ? off + 1 : len;
}
/* the scan starts from the last answer, so calls in source order cost one pass
 * over the file */
size_t k_em_line_at(Emit *e, size_t off) {
    const char *s = e->ast->source.ptr;
    if (off < e->cache_off) { e->cache_off = 0; e->cache_line = 1; }
    for (size_t i = e->cache_off; i < off; i++)
        if (s[i] == '\n') e->cache_line++;
    e->cache_off = off;
    return e->cache_line;
}

/* ---- the line builder ---- */

void k_em_limit(Emit *e, size_t code) {
    e->ok = false;
    if (!e->limit) { e->limit = code; e->limit_line = e->at_line; }
}

/* A scan that has no Emit (the analyzers of defer and parallel) says here that it refused on a capacity: the text
 * (begins with `!`, a whole message) is taken by the refusal that follows, and the message names the limit. */
static const char *pending_cap;
void k_em_note_cap(const char *text) { pending_cap = text; }
const char *k_em_take_cap(void) { const char *t = pending_cap; pending_cap = NULL; return t; }

void k_em_refuse(Emit *e, size_t tok, const char *what) {
    e->ok = false;
    if (e->refuse_tok == SIZE_MAX) { e->refuse_tok = tok; e->refuse_what = what; }
}

void k_em_put_bytes(Emit *e, const char *p, size_t len) {
    for (size_t i = 0; i < len; i++) {
        if (e->n >= LINE_CAP) { k_em_limit(e, K_EMIT_LIMIT_LINE); return; }
        e->buf[e->n++] = p[i];
    }
}

/* the mangled name of a declaration, written at the end of buf */
void k_em_put_mangled(Emit *e, size_t name_tok, bool is_type) {
    const KAstNode *decl = e->inst && is_type ? k_em_declared_at(e, name_tok) : NULL;
    if (decl && k_em_is_extent(e->ast, decl) && k_em_generic_out(e->ast, decl)) {
        keel_slice_char prefix = e->inst->symbol;
        KToken name = k_em_tok(e->ast, name_tok);
        k_em_put_bytes(e, prefix.ptr, prefix.len);
        k_em_put_bytes(e, "_", 1);
        k_em_put_bytes(e, name.ptr, name.len);
        return;
    }
    size_t room = LINE_CAP - e->n;
    size_t need = k_mangle_decl(e->module, k_em_tok(e->ast, name_tok), is_type,
                                (keel_slice_char){ room, e->buf + e->n });
    if (need > room) { k_em_limit(e, K_EMIT_LIMIT_LINE); return; }
    e->n += need;
}

/* Adds one edit to the list of a line; a list past MAX_EDITS makes the call
 * refused, with the limit named. */
void k_em_push_edit(Emit *e, Edit *ed, size_t *cnt, Edit x) {
    if (*cnt >= MAX_EDITS) { k_em_limit(e, K_EMIT_LIMIT_EDITS); return; }
    ed[(*cnt)++] = x;
}

/* Append an edit whose start is inside the requested source span. */
void k_em_push_in_line(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, Edit x) {
    if (x.at >= a && x.at < b) k_em_push_edit(e, ed, cnt, x);
}

/* Remove edits starting in a span that will be rewritten. */
void k_em_drop_edits(Edit *ed, size_t *cnt, size_t lo, size_t hi) {
    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < lo || ed[k].at >= hi) ed[j++] = ed[k];
    *cnt = j;
}

bool k_em_declares_value(KAstKind k) {
    return k == K_AST_FUNCTION || k == K_AST_VARIABLE || k == K_AST_CONSTEXPR;
}

/* The module-level declaration that token `i` names, or NULL. A name after
 * `.` or `->` is a member, not the declaration. Scope is not tracked: a local
 * or parameter spelled like a module declaration is renamed too (a limit of
 * the slice, M5 brings the symbol table). */
const KAstNode *k_em_declared_at(const Emit *e, size_t i) {
    const KAst *ast = e->ast;
    if (i > 0 && (k_em_text_is(k_em_tok(ast, i - 1), ".") || k_em_text_is(k_em_tok(ast, i - 1), "->"))) return NULL;
    KToken t = k_em_tok(ast, i);
    if (ast->decl_slots) return k_ast_decl_named(ast, t.ptr, t.len);
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (d->kind != K_AST_TYPE && d->kind != K_AST_TAGS && !k_em_declares_value(d->kind)) continue;
        if (d->name_first >= d->name_end) continue;
        KToken n = k_em_tok(ast, d->name_first);
        if (n.len == t.len && memcmp(n.ptr, t.ptr, t.len) == 0) return d;
    }
    return NULL;
}

/* Whether the parser left an island anchored on token `i`. The parser owns the
 * scopes, and it leaves an island on a name of the module and none on a local
 * or a parameter; the emitter renames where it says there is a module name, and
 * nowhere else (backend §5.1). A name island is the plain case; a call, a type,
 * an index and a column name the module on the same token. */
bool k_em_named_island_at(const KAst *ast, size_t i) {
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor > i) break;              /* sorted by anchor */
        /* The match keyword belongs to the construction even if a function has its name. */
        if (is->anchor == i && is->kind != K_ISLAND_MATCH) return true;
    }
    return false;
}

void k_em_sort_edits(Edit *ed, size_t from, size_t cnt) {
    for (size_t i = from; i < cnt; i++)
        /* at the same position an insertion (skip 0) goes before a replacement */
        for (size_t j = i; j > 0 && (ed[j - 1].at > ed[j].at ||
                (ed[j - 1].at == ed[j].at && ed[j - 1].skip != 0 && ed[j].skip == 0)); j--) {
            Edit t = ed[j]; ed[j] = ed[j - 1]; ed[j - 1] = t;
        }
}

char *k_em_scratch(Emit *e, size_t n) {
    if (e->scratch_n + n > sizeof e->scratch) { k_em_limit(e, K_EMIT_LIMIT_SCRATCH); return NULL; }
    char *p = e->scratch + e->scratch_n;
    e->scratch_n += n;
    return p;
}

/* Source [a, b) into the line, comments left out (backend §6, rule 3): a comment
 * goes, and so do the blanks before it when it ends the line; a line break stays.
 * The blanks are only taken back within this call, never before a. */
void k_em_put_source(Emit *e, size_t a, size_t b) {
    const char *s = e->ast->source.ptr;
    size_t start = e->n;
    size_t p = a;
    while (p < b && e->ok) {
        if (s[p] == '/' && p + 1 < b && (s[p + 1] == '/' || s[p + 1] == '*')) {
            size_t ce;
            if (s[p + 1] == '/') {
                ce = p;
                while (ce < b && s[ce] != '\n') ce++;
            } else {
                ce = p + 2;
                while (ce + 1 < b && !(s[ce] == '*' && s[ce + 1] == '/')) ce++;
                ce = ce + 2 < b ? ce + 2 : b;
            }
            size_t rest = ce;
            while (rest < b && (s[rest] == ' ' || s[rest] == '\t')) rest++;
            if (rest >= b || s[rest] == '\n')
                while (e->n > start && (e->buf[e->n - 1] == ' ' || e->buf[e->n - 1] == '\t')) e->n--;
            p = ce;
            continue;
        }
        k_em_put_bytes(e, s + p, 1);
        p++;
    }
}

/* the text written since n0 with each line break of it made a continuation of a
 * `#define`: ` \` before it, and the blanks around it stay (backend §9.2, rule 1) */
void k_em_continue_from(Emit *e, size_t n0) {
    if (!e->ok) return;
    size_t len = e->n - n0;
    char *copy = k_em_scratch(e, len + 1);
    if (!copy) { e->ok = false; return; }
    memcpy(copy, e->buf + n0, len);
    e->n = n0;
    for (size_t i = 0; i < len; i++) {
        if (copy[i] == '\n') k_em_put_bytes(e, " \\", 2);
        k_em_put_bytes(e, copy + i, 1);
    }
}

/* k_em_put_range for the body of a `#define`: each line break of the source becomes `\` and a
 * line break, and the blanks around it stay (backend §9.2, rule 1). */
void k_em_put_continued(Emit *e, size_t tok_a, size_t tok_b) {
    size_t n0 = e->n;
    k_em_put_range(e, tok_a, tok_b);
    k_em_continue_from(e, n0);
}

void k_em_put_range(Emit *e, size_t tok_a, size_t tok_b) {
    const KAst *ast = e->ast;
    size_t amp[16], namp = 0;   /* the tokens that take `&` before them (uses.c) */
    size_t star[16], nstar = 0; /* the tokens that take `*` before them (uses.c) */
    for (size_t i = tok_a; i < tok_b && e->ok; i++) {
        if (i > tok_a) {   /* the gap between the two tokens, as written, without its comments */
            size_t g0 = k_em_tok_end(ast, i - 1), g1 = k_em_tok_off(ast, i);
            k_em_put_source(e, g0, g1);
        }
        for (size_t k = 0; k < namp; k++) if (amp[k] == i) k_em_put_bytes(e, "&", 1);
        for (size_t k = 0; k < nstar; k++) if (star[k] == i) k_em_put_bytes(e, "*", 1);
        KRangeUse u;
        int r = k_em_range_use(ast, i, &u);
        if (r < 0) { e->ok = false; return; }
        if (r > 0) {
            for (size_t k = 0; k < u.namp && namp < 16; k++) amp[namp++] = u.amp[k];
            for (size_t k = 0; k < u.nstar && nstar < 16; k++) star[nstar++] = u.star[k];
            if (u.sym) {
                if (u.end > tok_b) { e->ok = false; return; }
                k_em_put_bytes(e, u.sym, u.sym_len);
                i = u.end - 1;
                continue;
            }
        }
        char name[NAME_CAP];
        size_t len;
        const KAstNode *d;
        keel_slice_char arg;
        bool member = i > 0 && (k_em_text_is(k_em_tok(ast, i - 1), ".") || k_em_text_is(k_em_tok(ast, i - 1), "->"));
        if (e->inst && !member && k_token_is_ident(k_em_tok(ast, i)) && k_em_binder_arg(e, k_em_tok(ast, i), &arg))
            k_em_put_bytes(e, arg.ptr, arg.len);   /* the instance's argument (instance mode) */
        else if (k_em_constblock_rename(e, i, name, sizeof name, &len)) k_em_put_bytes(e, name, len);
        else if ((d = k_em_declared_at(e, i)) != NULL)
            k_em_put_mangled(e, d->name_first, d->kind == K_AST_TYPE || d->kind == K_AST_TAGS);
        else k_em_put_bytes(e, k_em_tok(ast, i).ptr, k_em_tok(ast, i).len);
    }
}

/* Where a loop over the nodes for the source line [a, b) starts, and where it stops. The lines come in
 * source order, so the nodes that ended at or before this one are not looked at again (the floor), and,
 * the nodes starting in source order, the ones that start past its end are not either (achados
 * 2026-11-25, A4): a module of N declarations costs N per line, not N lines of N. */
size_t k_em_nodes_from(Emit *e, size_t a) {
    const KAst *ast = e->ast;
    if (e->nodes_sorted == 0) {
        e->nodes_sorted = 1;
        for (size_t i = 1; i < ast->nodes.len; i++)
            if (k_em_first_off(e, keel_buffer_KAstNode_ptr(&ast->nodes, i)) < k_em_first_off(e, keel_buffer_KAstNode_ptr(&ast->nodes, i - 1))) e->nodes_sorted = 2;
    }
    if (a < e->floor_a) e->nodes_floor = 0;
    e->floor_a = a;
    while (e->nodes_floor < ast->nodes.len &&
           k_em_last_end(e, keel_buffer_KAstNode_ptr(&ast->nodes, e->nodes_floor)) <= a) e->nodes_floor++;
    return e->nodes_floor;
}
bool k_em_node_past(const Emit *e, const KAstNode *n, size_t b) {
    return e->nodes_sorted == 1 && k_em_first_off(e, n) >= b;
}

bool k_em_overlaps(const Emit *e, const KAstNode *n, size_t a, size_t b) {
    return k_em_first_off(e, n) < b && k_em_last_end(e, n) > a;
}

/* the foreach island anchored at token kw over a container (its detail has no `..`) */
static bool container_foreach_at(const KAst *ast, size_t kw) {
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->anchor != kw || (is->kind != K_ISLAND_FOREACH && is->kind != K_ISLAND_WALK && is->kind != K_ISLAND_PARALLEL)) continue;
        if (is->kind != K_ISLAND_FOREACH) return true;   /* `walk` and `parallel` always hold their container in a temporary */
        const char *d = keel_buffer_char_ptr(&ast->island_text, is->text);
        for (size_t k = 0; k + 1 < is->text_len; k++)
            if (d[k] == '.' && d[k + 1] == '.') return false;
        return true;
    }
    return false;
}

size_t k_em_capture_ordinal(const KAst *ast, const KAstNode *fn, size_t tok) {
    size_t k = 0;
    for (size_t i = fn->body_first; i < tok; i++) {
        if (k_em_text_is(k_em_tok(ast, i), "defer") && i + 2 < ast->tokens.len &&
            k_em_text_is(k_em_tok(ast, i + 1), "[") && k_em_text_is(k_em_tok(ast, i + 2), "now")) k++;
        else if ((k_em_text_is(k_em_tok(ast, i), "foreach") || k_em_text_is(k_em_tok(ast, i), "walk") ||
                  k_em_text_is(k_em_tok(ast, i), "parallel")) && container_foreach_at(ast, i)) k++;
    }
    return k;
}
