/* emit/emit_parallels.c — generated from emit/parallels.k by cgen, C11 profile. */
#include "emit/emit_parallels.h"
#include "emit/emit_common.h"
#include "emit/emit_defer_scope.h"
#include "emit/emit_indexing.h"
#include "emit/emit_shared.h"
#line 1 "emit/parallels.k"







































































static bool emit_parallels_word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}

static bool emit_parallels_ident(const KAst *ast, size_t i) {
    return i < ast->tokens.len && token_is_ident(emit_shared_tok(ast, i));
}

static size_t emit_parallels_line_start(const KAst *ast, size_t off) {
    while (off > 0 && ast->source.ptr[off - 1] != '\n') off--;
    return off;
}

static bool emit_parallels_ends_line(const KAst *ast, size_t off) {
    for (size_t p = off; p < ast->source.len && ast->source.ptr[p] != '\n'; p++)
        if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}

static bool emit_parallels_starts_line(const KAst *ast, size_t off) {
    for (size_t p = emit_parallels_line_start(ast, off); p < off; p++)
        if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}


static bool emit_parallels_newline_between(const KAst *ast, size_t a, size_t b) {
    for (size_t p = a; p < b; p++) if (ast->source.ptr[p] == '\n') return true;
    return false;
}


static bool emit_parallels_blanks(const KAst *ast, size_t a, size_t b) {
    for (size_t p = a; p < b; p++) if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}

static bool emit_parallels_decimal(KToken t) {
    if (!t.len) return false;
    for (size_t i = 0; i < t.len; i++) if (t.ptr[i] < '0' || t.ptr[i] > '9') return false;
    return true;
}

static bool emit_parallels_analyze(Emit *e, const KAst *ast, const KIsland *is, const KAstNode *fn, emit_parallels_Par *p) {
    if (is->kind != K_ISLAND_PARALLEL) return false;
    p->kw = is->anchor;
    if (!emit_parallels_word(ast, p->kw, "parallel") || !emit_parallels_ident(ast, p->kw + 1) || !emit_parallels_word(ast, p->kw + 3, "(")) return false;
    p->name = p->kw + 1;
    p->policy = p->kw + 2;
    p->open = p->kw + 3;


    KToken pol = emit_shared_tok(ast, p->policy);
    p->target = 0;
    if (emit_shared_text_is(pol, "ALL")) p->target = 0;
    else if (emit_shared_text_is(pol, "ANY")) p->target = 1;
    else if (emit_parallels_decimal(pol)) for (size_t i = 0; i < pol.len; i++) p->target = p->target * 10 + (size_t)(pol.ptr[i] - '0');
    else {
        long v = 0;
        if (!token_is_ident(pol) || !emit_indexing_constexpr_value(ast, fn, p->kw, p->policy, &v) || v < 0) return false;
        p->target = (size_t)v;
    }


    size_t c1 = NO_TOKEN;
    for (size_t i = p->open + 1; i < ast->tokens.len && c1 == NO_TOKEN; i++) {
        if (emit_parallels_word(ast, i, ":")) c1 = i;
        else if (emit_parallels_word(ast, i, ";") || emit_parallels_word(ast, i, "{")) return false;
    }
    if (c1 == NO_TOKEN || c1 < p->open + 3 || !emit_parallels_ident(ast, c1 - 1)) return false;
    p->wtype_a = p->open + 1; p->wtype_b = c1 - 1; p->wname = c1 - 1;
    p->zero = c1 + 1; p->dots = c1 + 2; p->count = c1 + 3;
    if (!emit_parallels_word(ast, p->zero, "0") || !emit_parallels_word(ast, p->dots, "..") || !emit_parallels_word(ast, p->count + 1, ";")) return false;
    long k = 0;
    if (emit_parallels_decimal(emit_shared_tok(ast, p->count))) {
        for (size_t i = 0; i < emit_shared_tok(ast, p->count).len; i++) k = k * 10 + (emit_shared_tok(ast, p->count).ptr[i] - '0');
    } else if (!emit_parallels_ident(ast, p->count) || !emit_indexing_constexpr_value(ast, fn, p->kw, p->count, &k) || k < 0) {
        return false;
    }
    if (token_is_inclusive_dots(emit_shared_tok(ast, p->dots))) k++;
    p->workers = (size_t)k;


    size_t c2 = NO_TOKEN;
    for (size_t i = p->count + 2; i < ast->tokens.len && c2 == NO_TOKEN; i++) {
        if (emit_parallels_word(ast, i, ":")) c2 = i;
        else if (emit_parallels_word(ast, i, ";") || emit_parallels_word(ast, i, "{") || emit_parallels_word(ast, i, ")")) return false;
    }
    if (c2 == NO_TOKEN || c2 < p->count + 4 || !emit_parallels_ident(ast, c2 - 1) || !emit_parallels_ident(ast, c2 + 1)) return false;
    p->ptype_a = p->count + 2; p->ptype_b = c2 - 1; p->pname = c2 - 1;
    p->cont = c2 + 1;


    size_t j = p->cont + 1;
    p->ncaps = 0;
    if (emit_parallels_word(ast, j, ";")) {
        if (!emit_parallels_word(ast, j + 1, "(")) return false;
        j += 2;
        while (!emit_parallels_word(ast, j, ")")) {
            if (p->ncaps == MAX_CAPS) { emit_shared_note_cap(e, "!a `parallel` capture list with more than 16 names: the emitter holds 16 (MAX_CAPS in engine/emit/parallels.k); capture fewer names, or one struct"); return false; }
            if (!emit_parallels_ident(ast, j)) return false;
            p->caps[p->ncaps++] = j++;
            if (emit_parallels_word(ast, j, ",")) j++;
            else if (!emit_parallels_word(ast, j, ")")) return false;
        }
        j++;
    }
    if (!emit_parallels_word(ast, j, ")") || !emit_parallels_word(ast, j + 1, "{")) return false;
    p->brace = j + 1;
    if (!emit_parallels_starts_line(ast, emit_shared_tok_off(ast, p->kw))) return false;
    p->close = emit_defer_scope_block_close(ast, p->brace);
    if (p->close == NO_TOKEN || !emit_parallels_ends_line(ast, emit_shared_tok_end(ast, p->close))) return false;


    p->one_line = !emit_parallels_newline_between(ast, emit_shared_tok_off(ast, p->kw), emit_shared_tok_end(ast, p->close));
    if (p->one_line) {

        if (p->close == p->brace + 1 || emit_shared_tok_off(ast, p->brace + 1) == emit_shared_tok_end(ast, p->brace) ||
                !emit_parallels_blanks(ast, emit_shared_tok_end(ast, p->brace), emit_shared_tok_off(ast, p->brace + 1)) ||
                !emit_parallels_blanks(ast, emit_shared_tok_end(ast, p->close - 1), emit_shared_tok_off(ast, p->close))) return false;
    } else if (!emit_parallels_ends_line(ast, emit_shared_tok_end(ast, p->brace)) || !emit_parallels_starts_line(ast, emit_shared_tok_off(ast, p->close))) return false;


    const char *t = k_text_at(&ast->island_text, is->text);
    size_t len = is->text_len, arrow = len;
    static const char ARROW[] = "\xE2\x86\x92";
    for (size_t q = 0; q + 3 <= len; q++) if (memcmp(t + q, ARROW, 3) == 0) { arrow = q; break; }
    if (arrow == len) return false;
    size_t s = arrow + 3;
    while (s < len && t[s] == ' ') s++;
    p->part = t + s; p->part_len = len - s;
    if (!p->part_len) return false;




    if (p->part_len < 3 || p->part[p->part_len - 3] != ' ' || p->part[p->part_len - 2] != '&' ||
        (p->part[p->part_len - 1] != '0' && p->part[p->part_len - 1] != '1'))
        return false;
    p->part_wants_pointer = p->part[p->part_len - 1] == '1';
    p->part_len -= 3;
    if (!p->part_len) return false;
    KToken cont = emit_shared_tok(ast, p->cont);
    size_t q = 0;
    for (; q + cont.len + 2 < arrow; q++)
        if (memcmp(t + q, cont.ptr, cont.len) == 0 && t[q + cont.len] == ' ' && t[q + cont.len + 1] == '(') break;
    if (q + cont.len + 2 >= arrow) return false;
    size_t ts = q + cont.len + 2, te = ts, depth2 = 1;
    while (te < arrow && depth2) { if (t[te] == '(') depth2++; else if (t[te] == ')') depth2--; te++; }
    if (depth2) return false;
    if (!emit_common_type_symbol(ast, t + ts, te - 1 - ts, &p->sym, &p->sym_len)) return false;


    KToken c = emit_shared_tok(ast, p->cont);
    bool found = false;
    for (size_t i = fn->first + 1; i < p->kw && !found; i++) {
        KToken x = emit_shared_tok(ast, i);
        if (x.len != c.len || memcmp(x.ptr, c.ptr, c.len) != 0) continue;
        p->is_const = emit_common_const_declared(ast, fn->first, i);
        if (emit_parallels_word(ast, i - 1, "*")) { p->by_pointer = true; found = true; }
        else if (emit_parallels_ident(ast, i - 1)) { p->by_pointer = false; found = true; }
    }
    if (!found) return false;

    for (size_t ci = 0; ci < p->ncaps; ci++) {
        KToken x = emit_shared_tok(ast, p->caps[ci]);
        bool d = false;
        for (size_t i = fn->first + 1; i < p->kw && !d; i++) {
            KToken y = emit_shared_tok(ast, i);
            d = y.len == x.len && memcmp(y.ptr, x.ptr, y.len) == 0 && (emit_parallels_word(ast, i - 1, "*") || emit_parallels_ident(ast, i - 1));
        }
        if (!d) return false;
    }
    return true;
}

static const KAstNode *emit_parallels_fn_of(const KAst *ast, size_t tok) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->body_first != NO_TOKEN && n->body_end != NO_TOKEN && tok >= n->body_first && tok < n->body_end)
            return n;
    }
    return NULL;
}

bool emit_parallels_handles_parallel(Emit *e, const KIsland *is) {
    const KAst *ast = e->ast;
    emit_parallels_Par p;
    const KAstNode *fn = is->kind == K_ISLAND_PARALLEL ? emit_parallels_fn_of(ast, is->anchor) : NULL;
    return fn && emit_parallels_analyze(e, ast, is, fn, &p);
}


static bool emit_parallels_block_of(const KAst *ast, size_t tok, emit_parallels_Par *out, size_t *ordinal) {
    const KAstNode *fn = emit_parallels_fn_of(ast, tok);
    if (!fn) return false;
    size_t n = 0;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        emit_parallels_Par p;
        if (is->kind != K_ISLAND_PARALLEL || is->anchor < fn->body_first || is->anchor >= tok ||
            !emit_parallels_analyze(NULL, ast, is, fn, &p)) continue;
        if (tok > p.brace && tok < p.close) { *out = p; *ordinal = n; return true; }
        n++;
    }
    return false;
}




bool emit_parallels_parallel_worker_target(const KAst *ast, size_t token, KEmJump *out) {
    emit_parallels_Par p;
    size_t ordinal;
    if (!emit_parallels_block_of(ast, token, &p, &ordinal)) return false;
    *out = (KEmJump){ .kind = K_EM_JUMP_WORKER, .target = p.brace, .ordinal = ordinal,
                      .worker_name = p.name, .worker_threshold = p.target };
    return true;
}

static size_t emit_parallels_put(char *w, size_t q, const char *s, size_t n) {
    memcpy(w + q, s, n);
    return q + n;
}


static size_t emit_parallels_put_uint(char *w, size_t q, size_t v) {
    char rev[24];
    size_t d = 0;
    do { rev[d++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (d) w[q++] = rev[--d];
    return q;
}

static size_t emit_parallels_spaces(char *w, size_t q, size_t n) {
    while (n--) w[q++] = ' ';
    return q;
}


static bool emit_parallels_captured_pointer(const KAst *ast, const KAstNode *fn, size_t before, KToken x) {
    for (size_t i = fn->first + 1; i < before; i++) {
        KToken y = emit_shared_tok(ast, i);
        if (y.len == x.len && memcmp(y.ptr, x.ptr, y.len) == 0 && emit_parallels_word(ast, i - 1, "*")) return true;
    }
    return false;
}

void emit_parallels_edits_parallel(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const char *src = ast->source.ptr;
    size_t ordinal = 0;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        emit_parallels_Par p;
        if (is->kind != K_ISLAND_PARALLEL || is->anchor < fn->body_first || is->anchor >= fn->body_end ||
            emit_shared_tok_off(ast, is->anchor) >= b || !emit_parallels_analyze(e, ast, is, fn, &p)) continue;
        size_t M = ordinal++;
        size_t N = emit_shared_capture_ordinal(ast, fn, p.kw);
        size_t kw_off = emit_shared_tok_off(ast, p.kw), close_off = emit_shared_tok_off(ast, p.close);
        size_t ind_n = kw_off - emit_parallels_line_start(ast, kw_off);
        size_t W = p.workers;
        KToken name = emit_shared_tok(ast, p.name);

        if (kw_off >= a && kw_off < b) {
            e->n = 0;
            char *w = emit_shared_scratch(e, PAR_HEADER_CAP);
            if (!w) return;
            size_t q = 0;
            q = LIT(w, q, "keel_parallel_control ");
            q = emit_parallels_put(w, q, name.ptr, name.len);
            q = LIT(w, q, " = { .workers = ");
            q = emit_parallels_put_uint(w, q, W);
            q = LIT(w, q, ", .target = ");
            q = emit_parallels_put_uint(w, q, p.target);
            q = LIT(w, q, " };\n");
            q = emit_parallels_spaces(w, q, ind_n);
            q = LIT(w, q, "{   ");
            if (p.is_const) q = LIT(w, q, "const ");
            q = emit_parallels_put(w, q, p.sym, p.sym_len);
            q = LIT(w, q, " *keel__c");
            q = emit_parallels_put_uint(w, q, N);
            q = LIT(w, q, " = ");
            if (!p.by_pointer) q = LIT(w, q, "&");
            KToken cont = emit_shared_tok(ast, p.cont);
            q = emit_parallels_put(w, q, cont.ptr, cont.len);
            q = LIT(w, q, ";\n\n");
            size_t directive = q;
            q = emit_parallels_spaces(w, q, ind_n + 4);
            q = LIT(w, q, "#pragma omp parallel for num_threads(");
            q = emit_parallels_put_uint(w, q, W);
            q = LIT(w, q, ") default(none) \\\n");
            q = emit_parallels_spaces(w, q, ind_n + 12);
            q = LIT(w, q, "shared(keel__c");
            q = emit_parallels_put_uint(w, q, N);
            q = LIT(w, q, ", ");
            q = emit_parallels_put(w, q, name.ptr, name.len);
            for (size_t c = 0; c < p.ncaps; c++)
                if (emit_parallels_captured_pointer(ast, fn, p.kw, emit_shared_tok(ast, p.caps[c]))) {
                    q = LIT(w, q, ", ");
                    q = emit_parallels_put(w, q, emit_shared_tok(ast, p.caps[c]).ptr, emit_shared_tok(ast, p.caps[c]).len);
                }
            q = LIT(w, q, ")");
            bool first = true;
            for (size_t c = 0; c < p.ncaps; c++)
                if (!emit_parallels_captured_pointer(ast, fn, p.kw, emit_shared_tok(ast, p.caps[c]))) {
                    q = first ? LIT(w, q, " firstprivate(") : LIT(w, q, ", ");
                    first = false;
                    q = emit_parallels_put(w, q, emit_shared_tok(ast, p.caps[c]).ptr, emit_shared_tok(ast, p.caps[c]).len);
                }
            if (!first) q = LIT(w, q, ")");
            q = LIT(w, q, "\n");
            if (!e->opt.omp) q = directive;
            q = emit_parallels_spaces(w, q, ind_n + 4);
            q = LIT(w, q, "for (");

            e->n = 0;
            emit_shared_put_range(e, p.wtype_a, p.wtype_b);
            if (!e->ok) return;
            if (q + e->n + 200 > PAR_HEADER_CAP) { emit_shared_limit(e, K_EMIT_LIMIT_HEADER); return; }
            q = emit_parallels_put(w, q, e->buf, e->n);
            e->n = 0;
            KToken wn = emit_shared_tok(ast, p.wname);
            q = LIT(w, q, " ");
            q = emit_parallels_put(w, q, wn.ptr, wn.len);
            q = LIT(w, q, " = 0; ");
            q = emit_parallels_put(w, q, wn.ptr, wn.len);
            q = LIT(w, q, " < ");
            q = emit_parallels_put_uint(w, q, W);
            q = LIT(w, q, "; ");
            q = emit_parallels_put(w, q, wn.ptr, wn.len);
            q = LIT(w, q, "++) {\n");
            q = emit_parallels_spaces(w, q, ind_n + 8);
            emit_shared_put_range(e, p.ptype_a, p.ptype_b);
            if (!e->ok) return;
            if (q + e->n + 300 > PAR_HEADER_CAP) { emit_shared_limit(e, K_EMIT_LIMIT_HEADER); return; }
            q = emit_parallels_put(w, q, e->buf, e->n);
            e->n = 0;
            KToken pn = emit_shared_tok(ast, p.pname);
            q = LIT(w, q, " ");
            q = emit_parallels_put(w, q, pn.ptr, pn.len);
            q = LIT(w, q, " = ");
            q = emit_parallels_put(w, q, p.part, p.part_len);
            q = LIT(w, q, "(");
            if (!p.part_wants_pointer) q = LIT(w, q, "*");
            q = LIT(w, q, "keel__c");
            q = emit_parallels_put_uint(w, q, N);
            q = LIT(w, q, ", ");
            q = emit_parallels_put_uint(w, q, W);
            q = LIT(w, q, ", ");
            q = emit_parallels_put(w, q, wn.ptr, wn.len);
            q = LIT(w, q, ");");
            if (p.one_line) q = LIT(w, q, "\n");
            if (q > PAR_HEADER_CAP) { emit_shared_limit(e, K_EMIT_LIMIT_HEADER); return; }

            size_t end = emit_shared_tok_end(ast, p.brace), j = 0;
            for (size_t c = 0; c < *cnt; c++)
                if (ed[c].at < kw_off || ed[c].at >= end) ed[j++] = ed[c];
            *cnt = j;
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = kw_off, .skip = end - kw_off, .text = w, .text_len = q });
        }


        size_t head_line = emit_parallels_line_start(ast, kw_off), close_line = emit_parallels_line_start(ast, close_off);
        if (a > head_line && a < close_line && a < b && src[a] != '\n') {
            size_t lead = 0;
            while (a + lead < b && (src[a + lead] == ' ' || src[a + lead] == '\t')) lead++;
            if (a + lead < b && src[a + lead] != '\n')
                emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = a, .skip = 0, .text = "    ", .text_len = 4 });
        }


        if (p.one_line && emit_shared_tok_end(ast, p.brace) >= a && emit_shared_tok_end(ast, p.brace) < b) {
            size_t cut = emit_shared_tok_end(ast, p.brace);
            char *w = emit_shared_scratch(e, ind_n + 8);
            if (!w) return;
            size_t q = emit_parallels_spaces(w, 0, ind_n + 8);
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = cut, .skip = emit_shared_tok_off(ast, p.brace + 1) - cut, .text = w, .text_len = q });
        }



        if (close_off >= a && close_off < b) {
            char *w = emit_shared_scratch(e, 3 * ind_n + 64);
            if (!w) return;
            size_t q = 0, at = close_off, skip = 1;
            if (p.one_line) {
                at = emit_shared_tok_end(ast, p.close - 1);
                skip = close_off + 1 - at;
                w[q++] = '\n';
                q = emit_parallels_spaces(w, q, ind_n);
            }
            q = emit_parallels_spaces(w, q, 8);
            q = LIT(w, q, "keel__end");
            q = emit_parallels_put_uint(w, q, M);
            q = LIT(w, q, ": ;\n");
            q = emit_parallels_spaces(w, q, ind_n + 4);
            q = LIT(w, q, "}\n");
            q = emit_parallels_spaces(w, q, ind_n);
            q = LIT(w, q, "}");
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = skip, .text = w, .text_len = q });
        }
    }
}

size_t emit_parallels_parallel_cut(const KAst *ast, size_t a, size_t b) {
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->kind != K_ISLAND_PARALLEL || emit_shared_tok_off(ast, is->anchor) < a || emit_shared_tok_off(ast, is->anchor) >= b) continue;
        const KAstNode *fn = emit_parallels_fn_of(ast, is->anchor);
        emit_parallels_Par p;
        if (fn && emit_parallels_analyze(NULL, ast, is, fn, &p) && p.one_line) return emit_shared_tok_end(ast, p.brace);
    }
    return 0;
}

bool emit_parallels_handles_worker_exit(const KAst *ast, const KIsland *is) {
    KEmJump jump;
    return is->kind == K_ISLAND_WORKER_EXIT && emit_parallels_word(ast, is->anchor + 1, ";") &&
           emit_parallels_parallel_worker_target(ast, is->anchor, &jump);
}


void emit_parallels_edits_worker_exit(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->kind != K_ISLAND_WORKER_EXIT || is->anchor < fn->body_first || is->anchor >= fn->body_end) continue;
        size_t kw = is->anchor;
        if (!emit_parallels_word(ast, kw + 1, ";") || emit_shared_tok_off(ast, kw) < a || emit_shared_tok_off(ast, kw) >= b) continue;
        KEmJump jump;
        if (!emit_parallels_parallel_worker_target(ast, kw, &jump)) { e->ok = false; return; }
        KToken name = emit_shared_tok(ast, jump.worker_name);
        bool is_win = emit_parallels_word(ast, kw, "win");
        bool brace = emit_parallels_word(ast, kw - 1, ")") || emit_parallels_word(ast, kw - 1, "else");
        char *w = emit_shared_scratch(e, 400);
        if (!w) return;
        size_t q = 0;
        if (brace) q = LIT(w, q, "{ ");
        if (!is_win) {
            q = LIT(w, q, "atomic_fetch_add_explicit(&");
            q = emit_parallels_put(w, q, name.ptr, name.len);
            q = LIT(w, q, ".fails, 1, memory_order_relaxed);");
        } else if (jump.worker_threshold == 0) {
            q = LIT(w, q, "atomic_fetch_add_explicit(&");
            q = emit_parallels_put(w, q, name.ptr, name.len);
            q = LIT(w, q, ".wins, 1, memory_order_relaxed);");
        } else {
            q = LIT(w, q, "if (atomic_fetch_add_explicit(&");
            q = emit_parallels_put(w, q, name.ptr, name.len);
            q = LIT(w, q, ".wins, 1, memory_order_relaxed) + 1 >= ");
            q = emit_parallels_put_uint(w, q, jump.worker_threshold);
            q = LIT(w, q, ") atomic_store_explicit(&");
            q = emit_parallels_put(w, q, name.ptr, name.len);
            q = LIT(w, q, ".flag, true, memory_order_relaxed);");
        }
        q = LIT(w, q, " goto keel__end");
        q = emit_parallels_put_uint(w, q, jump.ordinal);
        q = LIT(w, q, ";");
        if (brace) q = LIT(w, q, " }");
        emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, kw),
            .skip = emit_shared_tok_end(ast, kw + 1) - emit_shared_tok_off(ast, kw), .text = w, .text_len = q,
            .flow_exit = true, .flow_target = jump.target });
    }
}



bool emit_parallels_parallel_interrupted(Emit *e, const KIsland *is, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (is->kind != K_ISLAND_CALL) return false;
    const char *t = k_text_at(&ast->island_text, is->text);
    if (is->text_len < 20 || memcmp(t, "parallel.interrupted", 20) != 0) return false;
    emit_parallels_Par p;
    size_t M;
    if (!emit_parallels_block_of(ast, is->anchor, &p, &M)) return false;
    size_t open = is->anchor;
    while (open < ast->tokens.len && !emit_parallels_word(ast, open, "(")) open++;
    if (!emit_parallels_ident(ast, open + 1) || !emit_parallels_word(ast, open + 2, ")")) return false;
    KToken name = emit_shared_tok(ast, open + 1);
    size_t at = emit_shared_tok_off(ast, is->anchor);
    if (at < a || at >= b) return true;
    char *w = emit_shared_scratch(e, name.len + 64);
    if (!w) return true;
    size_t q = LIT(w, 0, "atomic_load_explicit(&");
    q = emit_parallels_put(w, q, name.ptr, name.len);
    q = LIT(w, q, ".flag, memory_order_relaxed)");
    emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit_shared_tok_end(ast, open + 2) - at, .text = w, .text_len = q });
    return true;
}
