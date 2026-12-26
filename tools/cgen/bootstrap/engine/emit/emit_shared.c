/* emit/emit_shared.c — generated from emit/shared.k by cgen, C11 profile. */
#include "emit/emit_shared.h"
#include "emit/emit_generic.h"
#include "emit/emit_mangle.h"
#line 1 "emit/shared.k"



















static size_t emit_shared_off_of(const KAst *ast, const char *p) { return (size_t)(p - ast->source.ptr); }

KToken emit_shared_tok(const KAst *ast, size_t i) {
    return keel_buffer_KLexeme_ptr(&ast->tokens, i)->token;
}
size_t emit_shared_tok_off(const KAst *ast, size_t i) { return emit_shared_off_of(ast, emit_shared_tok(ast, i).ptr); }
size_t emit_shared_tok_end(const KAst *ast, size_t i) { return emit_shared_tok_off(ast, i) + emit_shared_tok(ast, i).len; }


size_t emit_shared_first_tok_from(const KAst *ast, size_t lo, size_t hi, size_t off) {
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (emit_shared_tok_off(ast, mid) >= off) hi = mid; else lo = mid + 1;
    }
    return lo;
}
size_t emit_shared_first_off(const Emit *e, const KAstNode *n) { return emit_shared_tok_off(e->ast, n->first); }
size_t emit_shared_last_end(const Emit *e, const KAstNode *n) { return emit_shared_tok_end(e->ast, n->end - 1); }

bool emit_shared_text_is(KToken t, const char *s) {
    size_t n = strlen(s);


    if (n == 2 && s[0] == '.' && s[1] == '.') return token_is_dots(t);
    return t.len == n && memcmp(t.ptr, s, n) == 0;
}
bool emit_shared_is_visibility(KToken t) { return emit_shared_text_is(t, "pub") || emit_shared_text_is(t, "priv"); }
bool emit_shared_is_keel(keel_slice_char m) { return m.len == 4 && memcmp(m.ptr, "keel", 4) == 0; }

size_t emit_shared_line_start(const Emit *e, size_t off) {
    const char *s = e->ast->source.ptr;
    while (off > 0 && s[off - 1] != '\n') off--;
    return off;
}
size_t emit_shared_line_end(const Emit *e, size_t off) {
    const char *s = e->ast->source.ptr;
    size_t len = e->ast->source.len;
    while (off < len && s[off] != '\n') off++;
    return off < len ? off + 1 : len;
}


size_t emit_shared_line_at(Emit *e, size_t off) {
    const char *s = e->ast->source.ptr;
    if (off < e->cache_off) { e->cache_off = 0; e->cache_line = 1; }
    for (size_t i = e->cache_off; i < off; i++)
        if (s[i] == '\n') e->cache_line++;
    e->cache_off = off;
    return e->cache_line;
}



void emit_shared_limit(Emit *e, size_t code) {
    e->ok = false;
    if (!e->limit) { e->limit = code; e->limit_line = e->at_line; }
}



void emit_shared_note_cap(Emit *e, const char *text) { if (e) e->pending_cap = text; }
const char *emit_shared_take_cap(Emit *e) { const char *t = e->pending_cap; e->pending_cap = NULL; return t; }

void emit_shared_refuse(Emit *e, size_t at_tok, const char *what) {
    e->ok = false;
    if (e->refuse_tok == SIZE_MAX) { e->refuse_tok = at_tok; e->refuse_what = what; }
}

void emit_shared_put_bytes(Emit *e, const char *p, size_t len) {
    for (size_t i = 0; i < len; i++) {
        if (e->n >= LINE_CAP) { emit_shared_limit(e, K_EMIT_LIMIT_LINE); return; }
        e->buf[e->n++] = p[i];
    }
}


void emit_shared_put_mangled(Emit *e, size_t name_tok, bool is_type) {
    const KAstNode *decl = e->inst && is_type ? emit_shared_declared_at(e, name_tok) : NULL;
    if (decl && emit_shared_is_extent(e->ast, decl) && emit_generic_generic_out(e->ast, decl)) {
        keel_slice_char prefix = e->inst->symbol;
        KToken name = emit_shared_tok(e->ast, name_tok);
        emit_shared_put_bytes(e, prefix.ptr, prefix.len);
        emit_shared_put_bytes(e, "_", 1);
        emit_shared_put_bytes(e, name.ptr, name.len);
        return;
    }
    size_t room = LINE_CAP - e->n;
    size_t need = emit_mangle_decl(e->module, emit_shared_tok(e->ast, name_tok), is_type,
                                (keel_slice_char){ room, e->buf + e->n });
    if (need > room) { emit_shared_limit(e, K_EMIT_LIMIT_LINE); return; }
    e->n += need;
}



void emit_shared_push_edit(Emit *e, Edit *ed, size_t *cnt, Edit x) {
    if (*cnt >= MAX_EDITS) { emit_shared_limit(e, K_EMIT_LIMIT_EDITS); return; }
    ed[(*cnt)++] = x;
}


void emit_shared_push_in_line(Emit *e, Edit *ed, size_t *cnt, size_t a, size_t b, Edit x) {
    if (x.at >= a && x.at < b) emit_shared_push_edit(e, ed, cnt, x);
}


void emit_shared_drop_edits(Edit *ed, size_t *cnt, size_t lo, size_t hi) {
    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < lo || ed[k].at >= hi) ed[j++] = ed[k];
    *cnt = j;
}


void emit_shared_drop_edits_within(Edit *ed, size_t *cnt, size_t lo, size_t hi) {
    size_t j = 0;
    for (size_t k = 0; k < *cnt; k++)
        if (ed[k].at < lo || ed[k].at >= hi || (ed[k].at == lo && ed[k].skip == 0)) ed[j++] = ed[k];
    *cnt = j;
}

bool emit_shared_declares_value(KAstKind k) {
    return k == K_AST_FUNCTION || k == K_AST_VARIABLE || k == K_AST_CONSTEXPR;
}





const KAstNode *emit_shared_declared_at(const Emit *e, size_t i) {
    const KAst *ast = e->ast;
    if (i > 0 && (emit_shared_text_is(emit_shared_tok(ast, i - 1), ".") || emit_shared_text_is(emit_shared_tok(ast, i - 1), "->"))) return NULL;
    KToken t = emit_shared_tok(ast, i);
    if (ast->decl_slots) return ast_decl_named(ast, t.ptr, t.len);
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (d->kind != K_AST_TYPE && d->kind != K_AST_TAGS && !emit_shared_declares_value(d->kind)) continue;
        if (d->name_first >= d->name_end) continue;
        KToken n = emit_shared_tok(ast, d->name_first);
        if (n.len == t.len && memcmp(n.ptr, t.ptr, t.len) == 0) return d;
    }
    return NULL;
}






bool emit_shared_named_island_at(const KAst *ast, size_t i) {
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->anchor > i) break;

        if (is->anchor == i && is->kind != K_ISLAND_MATCH) return true;
    }
    return false;
}

void emit_shared_sort_edits(Edit *ed, size_t from, size_t cnt) {
    for (size_t i = from; i < cnt; i++)

        for (size_t j = i; j > 0 && (ed[j - 1].at > ed[j].at ||
                (ed[j - 1].at == ed[j].at && ed[j - 1].skip != 0 && ed[j].skip == 0)); j--) {
            Edit t = ed[j]; ed[j] = ed[j - 1]; ed[j - 1] = t;
        }
}

char *emit_shared_scratch(Emit *e, size_t n) {
    if (e->scratch_n + n > sizeof e->scratch) { emit_shared_limit(e, K_EMIT_LIMIT_SCRATCH); return NULL; }
    char *p = e->scratch + e->scratch_n;
    e->scratch_n += n;
    return p;
}




void emit_shared_put_source(Emit *e, size_t a, size_t b) {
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
        emit_shared_put_bytes(e, s + p, 1);
        p++;
    }
}



void emit_shared_continue_from(Emit *e, size_t n0) {
    if (!e->ok) return;
    size_t len = e->n - n0;
    char *copy = emit_shared_scratch(e, len + 1);
    if (!copy) { e->ok = false; return; }
    memcpy(copy, e->buf + n0, len);
    e->n = n0;
    for (size_t i = 0; i < len; i++) {
        if (copy[i] == '\n') emit_shared_put_bytes(e, " \\", 2);
        emit_shared_put_bytes(e, copy + i, 1);
    }
}



void emit_shared_put_continued(Emit *e, size_t tok_a, size_t tok_b) {
    size_t n0 = e->n;
    emit_shared_put_range(e, tok_a, tok_b);
    emit_shared_continue_from(e, n0);
}

void emit_shared_put_range(Emit *e, size_t tok_a, size_t tok_b) {
    const KAst *ast = e->ast;
    size_t amp[16], namp = 0;
    size_t star[16], nstar = 0;
    for (size_t i = tok_a; i < tok_b && e->ok; i++) {
        if (i > tok_a) {
            size_t g0 = emit_shared_tok_end(ast, i - 1), g1 = emit_shared_tok_off(ast, i);
            emit_shared_put_source(e, g0, g1);
        }
        for (size_t k = 0; k < namp; k++) if (amp[k] == i) emit_shared_put_bytes(e, "&", 1);
        for (size_t k = 0; k < nstar; k++) if (star[k] == i) emit_shared_put_bytes(e, "*", 1);
        KRangeUse u;
        int r = emit_uses_range_use(ast, i, &u);
        if (r < 0) { e->ok = false; return; }
        if (r > 0) {
            for (size_t k = 0; k < u.namp && namp < 16; k++) amp[namp++] = u.amp[k];
            for (size_t k = 0; k < u.nstar && nstar < 16; k++) star[nstar++] = u.star[k];
            if (u.sym) {
                if (u.end > tok_b) { e->ok = false; return; }
                emit_shared_put_bytes(e, u.sym, u.sym_len);
                i = u.end - 1;
                continue;
            }
        }
        char name[NAME_CAP];
        size_t len;
        const KAstNode *d;
        keel_slice_char arg;
        bool member = i > 0 && (emit_shared_text_is(emit_shared_tok(ast, i - 1), ".") || emit_shared_text_is(emit_shared_tok(ast, i - 1), "->"));
        if (e->inst && !member && token_is_ident(emit_shared_tok(ast, i)) && emit_instances_binder_arg(e, emit_shared_tok(ast, i), &arg))
            emit_shared_put_bytes(e, arg.ptr, arg.len);
        else if (emit_shared_constblock_rename(e, i, name, sizeof name, &len)) emit_shared_put_bytes(e, name, len);
        else if ((d = emit_shared_declared_at(e, i)) != NULL)
            emit_shared_put_mangled(e, d->name_first, d->kind == K_AST_TYPE || d->kind == K_AST_TAGS);
        else emit_shared_put_bytes(e, emit_shared_tok(ast, i).ptr, emit_shared_tok(ast, i).len);
    }
}





size_t emit_shared_nodes_from(Emit *e, size_t a) {
    const KAst *ast = e->ast;
    if (e->nodes_sorted == 0) {
        e->nodes_sorted = 1;
        for (size_t i = 1; i < ast->nodes.len; i++)
            if (emit_shared_first_off(e, keel_buffer_KAstNode_ptr(&ast->nodes, i)) < emit_shared_first_off(e, keel_buffer_KAstNode_ptr(&ast->nodes, i - 1))) e->nodes_sorted = 2;
    }
    if (a < e->floor_a) e->nodes_floor = 0;
    e->floor_a = a;
    while (e->nodes_floor < ast->nodes.len &&
           emit_shared_last_end(e, keel_buffer_KAstNode_ptr(&ast->nodes, e->nodes_floor)) <= a) e->nodes_floor++;
    return e->nodes_floor;
}
bool emit_shared_node_past(const Emit *e, const KAstNode *n, size_t b) {
    return e->nodes_sorted == 1 && emit_shared_first_off(e, n) >= b;
}

bool emit_shared_overlaps(const Emit *e, const KAstNode *n, size_t a, size_t b) {
    return emit_shared_first_off(e, n) < b && emit_shared_last_end(e, n) > a;
}


static bool emit_shared_container_foreach_at(const KAst *ast, size_t kw) {
    for (size_t i = 0; i < ast->islands.len; i++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, i);
        if (is->anchor != kw || (is->kind != K_ISLAND_FOREACH && is->kind != K_ISLAND_WALK && is->kind != K_ISLAND_PARALLEL)) continue;
        if (is->kind != K_ISLAND_FOREACH) return true;
        return emit_traversals_traversal(ast, is)->container != K_TRAV_RANGE_LITERAL;
    }
    return false;
}

size_t emit_shared_capture_ordinal(const KAst *ast, const KAstNode *fn, size_t at_tok) {
    size_t k = 0;
    for (size_t i = fn->body_first; i < at_tok; i++) {
        if (emit_shared_text_is(emit_shared_tok(ast, i), "defer") && i + 2 < ast->tokens.len &&
            emit_shared_text_is(emit_shared_tok(ast, i + 1), "[") && emit_shared_text_is(emit_shared_tok(ast, i + 2), "now")) k++;
        else if ((emit_shared_text_is(emit_shared_tok(ast, i), "foreach") || emit_shared_text_is(emit_shared_tok(ast, i), "walk") ||
                  emit_shared_text_is(emit_shared_tok(ast, i), "parallel")) && emit_shared_container_foreach_at(ast, i)) k++;
    }
    return k;
}

size_t emit_shared_aggregate_declarators(const KAst *ast, const KAstNode *ty) {
    if (ty->kind != K_AST_TYPE || ty->body_end == SIZE_MAX ||
        ty->body_end + 1 >= ty->end - 1)
        return SIZE_MAX;
    size_t first = ty->first;
    if (emit_shared_is_visibility(emit_shared_tok(ast, first))) first++;
    KToken kw = emit_shared_tok(ast, first);
    if ((!emit_shared_text_is(kw, "struct") && !emit_shared_text_is(kw, "union")) ||
        !emit_shared_text_is(emit_shared_tok(ast, ty->body_end), "}"))
        return SIZE_MAX;
    return ty->body_end + 1;
}

void emit_shared_put_aggregate_ref(Emit *e, const KAstNode *ty) {
    KToken kw = emit_shared_tok(e->ast, ty->name_first - 1);
    emit_shared_put_bytes(e, kw.ptr, kw.len);
    emit_shared_put_bytes(e, " ", 1);
    emit_shared_put_mangled(e, ty->name_first, true);
    emit_shared_put_bytes(e, " ", 1);
}


bool emit_shared_tok_is(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}

bool emit_shared_ident(const KAst *ast, size_t i) {
    return i < ast->tokens.len && token_is_ident(emit_shared_tok(ast, i));
}

bool emit_shared_opens(const KAst *ast, size_t i) {
    return emit_shared_tok_is(ast, i, "[") || emit_shared_tok_is(ast, i, "(") || emit_shared_tok_is(ast, i, "{");
}

bool emit_shared_closes(const KAst *ast, size_t i) {
    return emit_shared_tok_is(ast, i, "]") || emit_shared_tok_is(ast, i, ")") || emit_shared_tok_is(ast, i, "}");
}


size_t emit_shared_closer(const KAst *ast, size_t open, size_t limit) {
    int depth = 0;
    for (size_t i = open; i < limit; i++) {
        if (emit_shared_opens(ast, i)) depth++;
        else if (emit_shared_closes(ast, i) && --depth == 0) return i;
    }
    return NO_TOKEN;
}


size_t emit_shared_blanks_after(const KAst *ast, size_t i) {
    size_t p = emit_shared_tok_end(ast, i), lim = emit_shared_tok_off(ast, i + 1);
    const char *s = ast->source.ptr;
    while (p < lim && (s[p] == ' ' || s[p] == '\t')) p++;
    return p - emit_shared_tok_end(ast, i);
}



bool emit_shared_extent_at(const KAst *ast, const KAstNode *n, Extent *x) {
    if (n->kind != K_AST_TYPE || n->name_first >= n->name_end) return false;
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
    if (!emit_shared_tok_is(ast, k, "extent") || !emit_shared_tok_is(ast, k + 1, "struct")) return false;
    x->kw = k;
    x->name = n->name_first;

    x->groups = 0;
    size_t i = x->name + 1;
    while (emit_shared_tok_is(ast, i, "[")) {
        size_t c = emit_shared_closer(ast, i, n->end);
        if (c == NO_TOKEN || x->groups >= MAX_GROUPS) return false;
        if (!emit_shared_ident(ast, i + 1) || !emit_shared_tok_is(ast, i + 2, ",") || c != i + 4) return false;
        x->lbr[x->groups] = i;
        x->rbr[x->groups] = c;
        x->count[x->groups] = i + 1;
        x->cap[x->groups] = i + 3;
        x->groups++;
        i = c + 1;
    }
    if (!x->groups || !emit_shared_tok_is(ast, i, "{")) return false;
    x->open = i;
    x->close = emit_shared_closer(ast, i, n->end);
    if (x->close == NO_TOKEN) return false;

    x->columns = x->fields = 0;
    for (size_t f = x->open + 1; f < x->close; ) {
        size_t end = f;
        int depth = 0;
        while (end < x->close && !(depth == 0 && emit_shared_tok_is(ast, end, ";"))) {
            if (emit_shared_opens(ast, end)) depth++;
            else if (emit_shared_closes(ast, end)) depth--;
            end++;
        }
        bool column = emit_shared_tok_is(ast, f, "array");
        size_t type_a = column ? f + 1 : f;
        size_t name = NO_TOKEN, dims = NO_TOKEN;
        depth = 0;
        for (size_t p = f; p <= end; p++) {
            bool stop = p == end || (depth == 0 && emit_shared_tok_is(ast, p, ","));
            if (!stop) {
                if (emit_shared_tok_is(ast, p, "[") && depth == 0 && dims == NO_TOKEN) dims = p;
                if (emit_shared_opens(ast, p)) depth++;
                else if (emit_shared_closes(ast, p)) depth--;
                else if (depth == 0 && dims == NO_TOKEN && emit_shared_ident(ast, p)) name = p;
                continue;
            }
            if (name != NO_TOKEN) {
                if (x->fields < 32) x->field[x->fields++] = name;
                if (column) {
                    if (x->columns >= MAX_COLUMNS) return false;
                    x->arr[x->columns] = f;
                    x->col[x->columns] = name;
                    x->type_a[x->columns] = type_a;
                    x->type_b[x->columns] = name;
                    x->embedded[x->columns] = dims != NO_TOKEN;
                    x->dlbr[x->columns] = dims;
                    x->drbr[x->columns] = dims == NO_TOKEN ? NO_TOKEN : emit_shared_closer(ast, dims, end + 1);
                    x->columns++;
                }
            }
            name = dims = NO_TOKEN;
        }
        f = end + 1;
    }
    return x->columns > 0;
}

bool emit_shared_is_extent(const KAst *ast, const KAstNode *n) {
    Extent x;
    return emit_shared_extent_at(ast, n, &x);
}


bool emit_shared_is_ident(KToken t) {
    char c = t.len > 0 ? t.ptr[0] : '\0';
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}



const KAstNode *emit_shared_body_of(const KAst *ast, size_t i, bool closing) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_FUNCTION || n->body_first == (size_t)-1 || n->body_end == (size_t)-1) continue;
        if (i >= n->body_first && (i < n->body_end || (closing && i == n->body_end))) return n;
    }
    return NULL;
}




bool emit_shared_cb_parts(const KAst *ast, size_t end, size_t c, CbParts *p) {
    size_t eq = c + 1;
    while (eq < end && !emit_shared_text_is(emit_shared_tok(ast, eq), "=") && !emit_shared_text_is(emit_shared_tok(ast, eq), ";")) eq++;
    if (eq >= end || eq < c + 3 || !emit_shared_text_is(emit_shared_tok(ast, eq), "=")) return false;
    size_t semi = eq + 1;
    while (semi < end && !emit_shared_text_is(emit_shared_tok(ast, semi), ";")) semi++;
    if (semi >= end || semi < eq + 2) return false;
    KToken name = emit_shared_tok(ast, eq - 1);
    if (!emit_shared_is_ident(name) || name.len > CB_NAME_MAX) return false;
    p->name = eq - 1;
    p->eq = eq;
    p->semi = semi;
    return true;
}




static size_t emit_shared_cb_ordinal(const KAst *ast, size_t c) {
    size_t k = 0;
    for (size_t f = 0; f < ast->nodes.len; f++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, f);
        if (n->kind != K_AST_FUNCTION || n->body_first == (size_t)-1) continue;
        if (c < n->body_first || c >= n->body_end) continue;
        for (size_t i = n->body_first; i < c; i++)
            if (emit_shared_text_is(emit_shared_tok(ast, i), "constexpr")) k++;
        break;
    }
    return k;
}



bool emit_shared_cb_name(const KAst *ast, size_t end, size_t c, char *out, size_t cap, size_t *len) {
    CbParts p;
    if (!emit_shared_cb_parts(ast, end, c, &p)) return false;
    KToken n = emit_shared_tok(ast, p.name);
    char digits[24];
    size_t dn = 0, k = emit_shared_cb_ordinal(ast, c);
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





bool emit_shared_cb_use(const KAst *ast, const KAstNode *fn, size_t u, size_t *decl) {
    if (u > 0 && (emit_shared_text_is(emit_shared_tok(ast, u - 1), ".") || emit_shared_text_is(emit_shared_tok(ast, u - 1), "->")))
        return false;
    KToken t = emit_shared_tok(ast, u);
    size_t depth = 0;
    for (size_t j = u; j > fn->body_first; ) {
        j--;
        if (emit_shared_text_is(emit_shared_tok(ast, j), "}")) depth++;
        else if (emit_shared_text_is(emit_shared_tok(ast, j), "{")) { if (depth > 0) depth--; }
        else if (depth == 0 && emit_shared_text_is(emit_shared_tok(ast, j), "constexpr")) {
            CbParts p;
            if (!emit_shared_cb_parts(ast, fn->body_end, j, &p)) continue;
            KToken nm = emit_shared_tok(ast, p.name);
            if (nm.len != t.len || memcmp(nm.ptr, t.ptr, t.len) != 0) continue;
            if (u <= p.semi) return false;
            *decl = j;
            return true;
        }
    }
    return false;
}

bool emit_shared_constblock_rename(const Emit *e, size_t at, char *out, size_t cap, size_t *len) {
    if (e->opt.c23) return false;
    const KAstNode *fn = emit_shared_body_of(e->ast, at, false);
    size_t decl;
    if (!fn || !emit_shared_is_ident(emit_shared_tok(e->ast, at)) || !emit_shared_cb_use(e->ast, fn, at, &decl)) return false;
    return emit_shared_cb_name(e->ast, fn->body_end, decl, out, cap, len);
}
