/*
   FILE: shared.k
   DESC: The helpers that emit/core.k and the construction files
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/shared.k — the helpers that emit/core.k and the construction files
 * share: token offsets, line arithmetic, the line builder, the edit list
 * (emit_types.h). No I/O, no allocation. */
module emit.shared;
import_c <string.h>;
import emit.mangle;
import emit.generic;
import_c "engine/emit/emit_types.h";

#define NO_TOKEN ((size_t)-1)
#define CB_NAME_MAX 200     /* the source name; the generated one must fit NAME_CAP */

priv size_t off_of(const KAst *ast, const char *p) { return (size_t)(p - ast->source.ptr); }

pub KToken tok(const KAst *ast, size_t i) {
    return keel_buffer_KLexeme_ptr(&ast->tokens, i)->token;
}
pub size_t tok_off(const KAst *ast, size_t i) { return off_of(ast, tok(ast, i).ptr); }
pub size_t tok_end(const KAst *ast, size_t i) { return tok_off(ast, i) + tok(ast, i).len; }
/* the first token in [lo, hi) that starts at or after offset `off` (hi when none): the tokens are in
 * source order, so a line's loop over a long span starts here and not at the span's first token */
pub size_t first_tok_from(const KAst *ast, size_t lo, size_t hi, size_t off) {
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (tok_off(ast, mid) >= off) hi = mid; else lo = mid + 1;
    }
    return lo;
}
pub size_t first_off(const Emit *e, const KAstNode *n) { return tok_off(e->ast, n->first); }
pub size_t last_end(const Emit *e, const KAstNode *n) { return tok_end(e->ast, n->end - 1); }

pub bool text_is(KToken t, const char *s) {
    size_t n = strlen(s);
    /* `..` asks for the dots of a range, with or without the marker of its bound (`..<`, `..=`; spec §4.5);
       a site that treats the marker differently asks token_is_inclusive_dots */
    if (n == 2 && s[0] == '.' && s[1] == '.') return token_is_dots(t);
    return t.len == n && memcmp(t.ptr, s, n) == 0;
}
pub bool is_visibility(KToken t) { return text_is(t, "pub") || text_is(t, "priv"); }
pub bool is_keel(keel_slice_char m) { return m.len == 4 && memcmp(m.ptr, "keel", 4) == 0; }

pub size_t line_start(const Emit *e, size_t off) {
    const char *s = e->ast->source.ptr;
    while (off > 0 && s[off - 1] != '\n') off--;
    return off;
}
pub size_t line_end(const Emit *e, size_t off) {
    const char *s = e->ast->source.ptr;
    size_t len = e->ast->source.len;
    while (off < len && s[off] != '\n') off++;
    return off < len ? off + 1 : len;
}
/* the scan starts from the last answer, so calls in source order cost one pass
 * over the file */
pub size_t line_at(Emit *e, size_t off) {
    const char *s = e->ast->source.ptr;
    if (off < e->cache_off) { e->cache_off = 0; e->cache_line = 1; }
    for (size_t i = e->cache_off; i < off; i++)
        if (s[i] == '\n') e->cache_line++;
    e->cache_off = off;
    return e->cache_line;
}

/* ---- the line builder ---- */

pub void limit(Emit *e, size_t code) {
    e->ok = false;
    if (!e->limit) { e->limit = code; e->limit_line = e->at_line; }
}

/* An analyzer of defer or parallel says here that it refused on a capacity: the text (begins with `!`,
 * a whole message) is taken by the refusal that follows, and the message names the limit. */
pub void note_cap(Emit *e, const char *text) { if (e) e->pending_cap = text; }
pub const char *take_cap(Emit *e) { const char *t = e->pending_cap; e->pending_cap = NULL; return t; }

pub void refuse(Emit *e, size_t at_tok, const char *what) {
    e->ok = false;
    if (e->refuse_tok == SIZE_MAX) { e->refuse_tok = at_tok; e->refuse_what = what; }
}

pub void put_bytes(Emit *e, const char *p, size_t len) {
    for (size_t i = 0; i < len; i++) {
        if (e->n >= LINE_CAP) { limit(e, K_EMIT_LIMIT_LINE); return; }
        e->buf[e->n++] = p[i];
    }
}

/* the mangled name of a declaration, written at the end of buf */
pub void put_mangled(Emit *e, size_t name_tok, bool is_type) {
    const KAstNode *decl = e->inst && is_type ? declared_at(e, name_tok) : NULL;
    if (decl && is_extent(e->ast, decl) && emit.generic.generic_out(e->ast, decl)) {
        keel_slice_char prefix = e->inst->symbol;
        KToken name = tok(e->ast, name_tok);
        put_bytes(e, prefix.ptr, prefix.len);
        put_bytes(e, "_", 1);
        put_bytes(e, name.ptr, name.len);
        return;
    }
    size_t room = LINE_CAP - e->n;
    size_t need = emit.mangle.decl(e->module, tok(e->ast, name_tok), is_type,
                                (keel_slice_char){ room, e->buf + e->n });
    if (need > room) { limit(e, K_EMIT_LIMIT_LINE); return; }
    e->n += need;
}

/* Adds one edit to the list of a line; a list past MAX_EDITS makes the call
 * refused, with the limit named. */
pub void push_edit(Emit *e, Edit *ed, size_t *cnt, Edit x) {
    if (*cnt >= MAX_EDITS) { limit(e, K_EMIT_LIMIT_EDITS); return; }
    ed[(*cnt)++] = x;
}

/* Append an edit whose start is inside the requested source span. */
pub void push_in_line(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, Edit x) {
    if (x.at >= a && x.at < b) push_edit(e, ed, cnt, x);
}

/* Remove edits starting in a span that will be rewritten. */
pub void drop_edits(Edit *ed, size_t *cnt, size_t lo, size_t hi) {
    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < lo || ed[k].at >= hi) ed[j++] = ed[k];
    *cnt = j;
}

/* The same, for a span whose text takes its place: what goes before it stays (`f(x)[i]` puts `*ptr(` there). */
pub void drop_edits_within(Edit *ed, size_t *cnt, size_t lo, size_t hi) {
    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < lo || ed[k].at >= hi || (ed[k].at == lo && ed[k].skip == 0)) ed[j++] = ed[k];
    *cnt = j;
}

pub bool declares_value(KAstKind k) {
    return k == K_AST_FUNCTION || k == K_AST_VARIABLE || k == K_AST_CONSTEXPR;
}

/* The module-level declaration that token `i` names, or NULL. A name after
 * `.` or `->` is a member, not the declaration. This answers by spelling only; scope is the
 * parser's: a local or parameter spelled like a module declaration is renamed only where the
 * parser left an island on it (named_island_at), and it leaves none on a local. */
pub const KAstNode *declared_at(const Emit *e, size_t i) {
    const KAst *ast = e->ast;
    if (i > 0 && (text_is(tok(ast, i - 1), ".") || text_is(tok(ast, i - 1), "->"))) return NULL;
    KToken t = tok(ast, i);
    if (ast->decl_slots) return ast_decl_named(ast, t.ptr, t.len);
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (d->kind != K_AST_TYPE && d->kind != K_AST_TAGS && !declares_value(d->kind)) continue;
        if (d->name_first >= d->name_end) continue;
        KToken n = tok(ast, d->name_first);
        if (n.len == t.len && memcmp(n.ptr, t.ptr, t.len) == 0) return d;
    }
    return NULL;
}

/* Whether the parser left an island anchored on token `i`. The parser owns the
 * scopes, and it leaves an island on a name of the module and none on a local
 * or a parameter; the emitter renames where it says there is a module name, and
 * nowhere else (backend §5.1). A name island is the plain case; a call, a type,
 * an index and a column name the module on the same token. */
pub bool named_island_at(const KAst *ast, size_t i) {
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor > i) break;              /* sorted by anchor */
        /* The match keyword belongs to the construction even if a function has its name. */
        if (is->anchor == i && is->kind != K_ISLAND_MATCH) return true;
    }
    return false;
}

pub void sort_edits(Edit *ed, size_t from, size_t cnt) {
    for (size_t i = from; i < cnt; i++)
        /* at the same position an insertion (skip 0) goes before a replacement */
        for (size_t j = i; j > 0 && (ed[j - 1].at > ed[j].at ||
                (ed[j - 1].at == ed[j].at && ed[j - 1].skip != 0 && ed[j].skip == 0)); j--) {
            Edit t = ed[j]; ed[j] = ed[j - 1]; ed[j - 1] = t;
        }
}

pub char *scratch(Emit *e, size_t n) {
    if (e->scratch_n + n > sizeof e->scratch) { limit(e, K_EMIT_LIMIT_SCRATCH); return NULL; }
    char *p = e->scratch + e->scratch_n;
    e->scratch_n += n;
    return p;
}

/* Source [a, b) into the line, comments left out (backend §6, rule 3): a comment
 * goes, and so do the blanks before it when it ends the line; a line break stays.
 * The blanks are only taken back within this call, never before a. */
pub void put_source(Emit *e, size_t a, size_t b) {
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
        put_bytes(e, s + p, 1);
        p++;
    }
}

/* the text written since n0 with each line break of it made a continuation of a
 * `#define`: ` \` before it, and the blanks around it stay (backend §9.2, rule 1) */
pub void continue_from(Emit *e, size_t n0) {
    if (!e->ok) return;
    size_t len = e->n - n0;
    char *copy = scratch(e, len + 1);
    if (!copy) { e->ok = false; return; }
    memcpy(copy, e->buf + n0, len);
    e->n = n0;
    for (size_t i = 0; i < len; i++) {
        if (copy[i] == '\n') put_bytes(e, " \\", 2);
        put_bytes(e, copy + i, 1);
    }
}

/* put_range for the body of a `#define`: each line break of the source becomes `\` and a
 * line break, and the blanks around it stay (backend §9.2, rule 1). */
pub void put_continued(Emit *e, size_t tok_a, size_t tok_b) {
    size_t n0 = e->n;
    put_range(e, tok_a, tok_b);
    continue_from(e, n0);
}

pub void put_range(Emit *e, size_t tok_a, size_t tok_b) {
    const KAst *ast = e->ast;
    size_t amp[16], namp = 0;   /* the tokens that take `&` before them (uses.k) */
    size_t star[16], nstar = 0; /* the tokens that take `*` before them (uses.k) */
    for (size_t i = tok_a; i < tok_b && e->ok; i++) {
        if (i > tok_a) {   /* the gap between the two tokens, as written, without its comments */
            size_t g0 = tok_end(ast, i - 1), g1 = tok_off(ast, i);
            put_source(e, g0, g1);
        }
        for (size_t k = 0; k < namp; k++) if (amp[k] == i) put_bytes(e, "&", 1);
        for (size_t k = 0; k < nstar; k++) if (star[k] == i) put_bytes(e, "*", 1);
        KRangeUse u;
        int r = emit_uses_range_use(ast, i, &u);
        if (r < 0) { e->ok = false; return; }
        if (r > 0) {
            for (size_t k = 0; k < u.namp && namp < 16; k++) amp[namp++] = u.amp[k];
            for (size_t k = 0; k < u.nstar && nstar < 16; k++) star[nstar++] = u.star[k];
            if (u.sym) {
                if (u.end > tok_b) { e->ok = false; return; }
                put_bytes(e, u.sym, u.sym_len);
                i = u.end - 1;
                continue;
            }
        }
        char name[NAME_CAP];
        size_t len;
        const KAstNode *d;
        keel_slice_char arg;
        bool member = i > 0 && (text_is(tok(ast, i - 1), ".") || text_is(tok(ast, i - 1), "->"));
        if (e->inst && !member && token_is_ident(tok(ast, i)) && emit_instances_binder_arg(e, tok(ast, i), &arg))
            put_bytes(e, arg.ptr, arg.len);   /* the instance's argument (instance mode) */
        else if (constblock_rename(e, i, name, sizeof name, &len)) put_bytes(e, name, len);
        else if ((d = declared_at(e, i)) != NULL)
            put_mangled(e, d->name_first, d->kind == K_AST_TYPE || d->kind == K_AST_TAGS);
        else put_bytes(e, tok(ast, i).ptr, tok(ast, i).len);
    }
}

/* Where a loop over the nodes for the source line [a, b) starts, and where it stops. The lines come in
 * source order, so the nodes that ended at or before this one are not looked at again (the floor), and,
 * the nodes starting in source order, the ones that start past its end are not either (achados
 * 2026-11-25, A4): a module of N declarations costs N per line, not N lines of N. */
pub size_t nodes_from(Emit *e, size_t a) {
    const KAst *ast = e->ast;
    if (e->nodes_sorted == 0) {
        e->nodes_sorted = 1;
        for (size_t i = 1; i < ast->nodes.len; i++)
            if (first_off(e, keel_buffer_KAstNode_ptr(&ast->nodes, i)) < first_off(e, keel_buffer_KAstNode_ptr(&ast->nodes, i - 1))) e->nodes_sorted = 2;
    }
    if (a < e->floor_a) e->nodes_floor = 0;
    e->floor_a = a;
    while (e->nodes_floor < ast->nodes.len &&
           last_end(e, keel_buffer_KAstNode_ptr(&ast->nodes, e->nodes_floor)) <= a) e->nodes_floor++;
    return e->nodes_floor;
}
pub bool node_past(const Emit *e, const KAstNode *n, size_t b) {
    return e->nodes_sorted == 1 && first_off(e, n) >= b;
}

pub bool overlaps(const Emit *e, const KAstNode *n, size_t a, size_t b) {
    return first_off(e, n) < b && last_end(e, n) > a;
}

/* the foreach island anchored at token kw over a container (not a range literal) */
priv bool container_foreach_at(const KAst *ast, size_t kw) {
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->anchor != kw || (is->kind != K_ISLAND_FOREACH && is->kind != K_ISLAND_WALK && is->kind != K_ISLAND_PARALLEL)) continue;
        if (is->kind != K_ISLAND_FOREACH) return true;   /* `walk` and `parallel` always hold their container in a temporary */
        return emit_traversals_traversal(ast, is)->container != K_TRAV_RANGE_LITERAL;
    }
    return false;
}

pub size_t capture_ordinal(const KAst *ast, const KAstNode *fn, size_t at_tok) {
    size_t k = 0;
    for (size_t i = fn->body_first; i < at_tok; i++) {
        if (text_is(tok(ast, i), "defer") && i + 2 < ast->tokens.len &&
            text_is(tok(ast, i + 1), "[") && text_is(tok(ast, i + 2), "now")) k++;
        else if ((text_is(tok(ast, i), "foreach") || text_is(tok(ast, i), "walk") ||
                  text_is(tok(ast, i), "parallel")) && container_foreach_at(ast, i)) k++;
    }
    return k;
}

pub size_t aggregate_declarators(const KAst *ast, const KAstNode *ty) {
    if (ty->kind != K_AST_TYPE || ty->body_end == SIZE_MAX ||
        ty->body_end + 1 >= ty->end - 1)
        return SIZE_MAX;
    size_t first = ty->first;
    if (is_visibility(tok(ast, first))) first++;
    KToken kw = tok(ast, first);
    if ((!text_is(kw, "struct") && !text_is(kw, "union")) ||
        !text_is(tok(ast, ty->body_end), "}"))
        return SIZE_MAX;
    return ty->body_end + 1;
}

pub void put_aggregate_ref(Emit *e, const KAstNode *ty) {
    KToken kw = tok(e->ast, ty->name_first - 1);
    put_bytes(e, kw.ptr, kw.len);
    put_bytes(e, " ", 1);
    put_mangled(e, ty->name_first, true);
    put_bytes(e, " ", 1);
}

/* ---- moved from engine/emit/extents.k (L6): the recognizer of an extent declaration, used by shared.put_mangled and by the generic partition ---- */
pub bool tok_is(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && text_is(tok(ast, i), s);
}

pub bool ident(const KAst *ast, size_t i) {
    return i < ast->tokens.len && token_is_ident(tok(ast, i));
}

pub bool opens(const KAst *ast, size_t i) {
    return tok_is(ast, i, "[") || tok_is(ast, i, "(") || tok_is(ast, i, "{");
}

pub bool closes(const KAst *ast, size_t i) {
    return tok_is(ast, i, "]") || tok_is(ast, i, ")") || tok_is(ast, i, "}");
}

/* the token that closes the pair `open` starts, or NO_TOKEN */
pub size_t closer(const KAst *ast, size_t open, size_t limit) {
    int depth = 0;
    for (size_t i = open; i < limit; i++) {
        if (opens(ast, i)) depth++;
        else if (closes(ast, i) && --depth == 0) return i;
    }
    return NO_TOKEN;
}

/* the blanks that follow token i and leave with it */
pub size_t blanks_after(const KAst *ast, size_t i) {
    size_t p = tok_end(ast, i), lim = tok_off(ast, i + 1);
    const char *s = ast->source.ptr;
    while (p < lim && (s[p] == ' ' || s[p] == '\t')) p++;
    return p - tok_end(ast, i);
}

/* Whether the node is an `extent struct` declaration, and its parts (the shape
 * the parser already accepted: spec §4.11). */
pub bool extent_at(const KAst *ast, const KAstNode *n, Extent *x) {
    if (n->kind != K_AST_TYPE || n->name_first >= n->name_end) return false;
    size_t k = n->first + (is_visibility(tok(ast, n->first)) ? 1 : 0);
    if (!tok_is(ast, k, "extent") || !tok_is(ast, k + 1, "struct")) return false;
    x->kw = k;
    x->name = n->name_first;
    /* the groups, between the name and the body */
    x->groups = 0;
    size_t i = x->name + 1;
    while (tok_is(ast, i, "[")) {
        size_t c = closer(ast, i, n->end);
        if (c == NO_TOKEN || x->groups >= MAX_GROUPS) return false;
        if (!ident(ast, i + 1) || !tok_is(ast, i + 2, ",") || c != i + 4) return false;
        x->lbr[x->groups] = i;
        x->rbr[x->groups] = c;
        x->count[x->groups] = i + 1;
        x->cap[x->groups] = i + 3;
        x->groups++;
        i = c + 1;
    }
    if (!x->groups || !tok_is(ast, i, "{")) return false;
    x->open = i;
    x->close = closer(ast, i, n->end);
    if (x->close == NO_TOKEN) return false;
    /* the fields: each one ends at a `;`, each declarator at a `,` */
    x->columns = x->fields = 0;
    for (size_t f = x->open + 1; f < x->close; ) {
        size_t end = f;
        int depth = 0;
        while (end < x->close && !(depth == 0 && tok_is(ast, end, ";"))) {
            if (opens(ast, end)) depth++;
            else if (closes(ast, end)) depth--;
            end++;
        }
        bool column = tok_is(ast, f, "array");
        size_t type_a = column ? f + 1 : f;
        size_t name = NO_TOKEN, dims = NO_TOKEN;
        depth = 0;
        for (size_t p = f; p <= end; p++) {
            bool stop = p == end || (depth == 0 && tok_is(ast, p, ","));
            if (!stop) {
                if (tok_is(ast, p, "[") && depth == 0 && dims == NO_TOKEN) dims = p;
                if (opens(ast, p)) depth++;
                else if (closes(ast, p)) depth--;
                else if (depth == 0 && dims == NO_TOKEN && ident(ast, p)) name = p;
                continue;
            }
            if (name != NO_TOKEN) {
                if (x->fields < 32) x->field[x->fields++] = name;
                if (column) {
                    if (x->columns >= MAX_COLUMNS) return false;
                    x->arr[x->columns] = f;
                    x->col[x->columns] = name;
                    x->type_a[x->columns] = type_a;
                    x->type_b[x->columns] = name;   /* `f32 *` keeps the `*` out of the type */
                    x->embedded[x->columns] = dims != NO_TOKEN;
                    x->dlbr[x->columns] = dims;
                    x->drbr[x->columns] = dims == NO_TOKEN ? NO_TOKEN : closer(ast, dims, end + 1);
                    x->columns++;
                }
            }
            name = dims = NO_TOKEN;
        }
        f = end + 1;
    }
    return x->columns > 0;
}

pub bool is_extent(const KAst *ast, const KAstNode *n) {
    Extent x;
    return extent_at(ast, n, &x);
}

/* ---- moved from engine/emit/constexpr_block.k (L6): the name of a block constexpr's use, read by put_range ---- */
pub bool is_ident(KToken t) {
    char c = t.len > 0 ? t.ptr[0] : '\0';
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

/* The function whose body holds token i: [body_first, body_end), and the
 * closing `}` (body_end) too when `closing`. NULL for any other token. */
pub const KAstNode *body_of(const KAst *ast, size_t i, bool closing) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_FUNCTION || n->body_first == (size_t)-1 || n->body_end == (size_t)-1) continue;
        if (i >= n->body_first && (i < n->body_end || (closing && i == n->body_end))) return n;
    }
    return NULL;
}

/* `constexpr T N = INIT;` from the constexpr token c, in the form the C11 lowering
 * takes: a type (one or more tokens), an identifier, `=`, an initializer (one or
 * more tokens), `;`, all before `end`; the line breaks of the source stay (backend §9.2, rule 1). */
pub bool cb_parts(const KAst *ast, size_t end, size_t c, CbParts *p) {
    size_t eq = c + 1;
    while (eq < end && !text_is(tok(ast, eq), "=") && !text_is(tok(ast, eq), ";")) eq++;
    if (eq >= end || eq < c + 3 || !text_is(tok(ast, eq), "=")) return false;
    size_t semi = eq + 1;
    while (semi < end && !text_is(tok(ast, semi), ";")) semi++;
    if (semi >= end || semi < eq + 2) return false;
    KToken name = tok(ast, eq - 1);
    if (!is_ident(name) || name.len > CB_NAME_MAX) return false;
    p->name = eq - 1;
    p->eq = eq;
    p->semi = semi;
    return true;
}

/* How many block constexprs of the function holding token c come before it, in
 * token order: the <k> of keel__N_<k> (backend §2.3, rule 2: a counter per
 * function, restarted at each one). */
priv size_t cb_ordinal(const KAst *ast, size_t c) {
    size_t k = 0;
    for (size_t f = 0; f < ast->nodes.len; f++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, f);
        if (n->kind != K_AST_FUNCTION || n->body_first == (size_t)-1) continue;
        if (c < n->body_first || c >= n->body_end) continue;
        for (size_t i = n->body_first; i < c; i++)
            if (text_is(tok(ast, i), "constexpr")) k++;
        break;
    }
    return k;
}

/* keel__N_<k> for the constexpr at token c, written to out (cap bytes, length in
 * *len); false when c is not a constexpr of the lowered form or it does not fit. */
pub bool cb_name(const KAst *ast, size_t end, size_t c, char *out, size_t cap, size_t *len) {
    CbParts p;
    if (!cb_parts(ast, end, c, &p)) return false;
    KToken n = tok(ast, p.name);
    char digits[24];
    size_t dn = 0, k = cb_ordinal(ast, c);
    do { digits[dn++] = (char)('0' + k % 10); k /= 10; } while (k);
    size_t total = 6 + n.len + 1 + dn;
    if (total > cap) return false;
    size_t m = 0;
    memcpy(out, "keel__", 6); m = 6;
    memcpy(out + m, n.ptr, n.len); m += n.len;
    out[m++] = '_';
    while (dn) out[m++] = digits[--dn];
    *len = m;
    return true;
}

/* Whether token u of fn's body is a use of a block constexpr, and which one (its
 * constexpr token in *decl): the nearest constexpr of that name whose block still
 * holds u (backend §9.2, rules 4 and 5). A name after `.` or `->` is a member,
 * and a token of its own statement is not a use. */
pub bool cb_use(const KAst *ast, const KAstNode *fn, size_t u, size_t *decl) {
    if (u > 0 && (text_is(tok(ast, u - 1), ".") || text_is(tok(ast, u - 1), "->")))
        return false;
    KToken t = tok(ast, u);
    size_t depth = 0;
    for (size_t j = u; j > fn->body_first; ) {
        j--;
        if (text_is(tok(ast, j), "}")) depth++;
        else if (text_is(tok(ast, j), "{")) { if (depth > 0) depth--; }
        else if (depth == 0 && text_is(tok(ast, j), "constexpr")) {
            CbParts p;
            if (!cb_parts(ast, fn->body_end, j, &p)) continue;
            KToken nm = tok(ast, p.name);
            if (nm.len != t.len || memcmp(nm.ptr, t.ptr, t.len) != 0) continue;
            if (u <= p.semi) return false;      /* the name itself, or its own initializer */
            *decl = j;
            return true;
        }
    }
    return false;
}

pub bool constblock_rename(const Emit *e, size_t at, char *out, size_t cap, size_t *len) {
    if (e->opt.c23) return false;
    const KAstNode *fn = body_of(e->ast, at, false);
    size_t decl;
    if (!fn || !is_ident(tok(e->ast, at)) || !cb_use(e->ast, fn, at, &decl)) return false;
    return cb_name(e->ast, fn->body_end, decl, out, cap, len);
}
