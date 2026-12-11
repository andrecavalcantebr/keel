/* emit/emit_matches.c — generated from emit/matches.k by cgen, C11 profile. */
#include "emit/emit_matches.h"
#include "emit/emit_common.h"
#include "emit/emit_defer_scope.h"
#include "emit/emit_extents.h"
#include "emit/emit_mangle.h"
#include "emit/emit_shared.h"
#line 1 "emit/matches.k"

















































































static bool emit_matches_word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit_shared_text_is(emit_shared_tok(ast, i), s);
}

static bool emit_matches_ident(const KAst *ast, size_t i) {
    return i < ast->tokens.len && token_is_ident(emit_shared_tok(ast, i));
}


static size_t emit_matches_line_start(const KAst *ast, size_t off) {
    while (off > 0 && ast->source.ptr[off - 1] != '\n') off--;
    return off;
}


static bool emit_matches_starts_line(const KAst *ast, size_t off) {
    for (size_t p = emit_matches_line_start(ast, off); p < off; p++)
        if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}


static bool emit_matches_ends_line(const KAst *ast, size_t off) {
    for (size_t p = off; p < ast->source.len && ast->source.ptr[p] != '\n'; p++)
        if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}


static bool emit_matches_has_newline(const KAst *ast, size_t a, size_t b) {
    for (size_t p = a; p < b && p < ast->source.len; p++)
        if (ast->source.ptr[p] == '\n') return true;
    return false;
}


static size_t emit_matches_line_end(const KAst *ast, size_t off) {
    while (off < ast->source.len && ast->source.ptr[off] != '\n') off++;
    return off;
}


static bool emit_matches_word_like(const KAst *ast, size_t i) {
    KToken t = emit_shared_tok(ast, i);
    return t.len && ((t.ptr[0] >= 'a' && t.ptr[0] <= 'z') || (t.ptr[0] >= 'A' && t.ptr[0] <= 'Z') || t.ptr[0] == '_');
}

static bool emit_matches_same_text(KToken a, KToken b) {
    return a.len == b.len && memcmp(a.ptr, b.ptr, a.len) == 0;
}



static bool emit_matches_decl_of(const KAst *ast, size_t kw, KToken name, size_t *out) {
    size_t from = 0;
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *fn = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (fn->kind == K_AST_FUNCTION && kw >= fn->first && kw < fn->end) from = fn->first;
    }
    for (size_t j = from ? from : 1; j < kw; j++) {
        KToken x = emit_shared_tok(ast, j);
        if (x.len != name.len || memcmp(x.ptr, name.ptr, x.len) != 0 || j == 0) continue;
        bool star = emit_matches_word(ast, j - 1, "*");

        if (!star && !emit_matches_word_like(ast, j - 1)) continue;
        *out = j;
        return true;
    }
    return false;
}


static const KAstNode *emit_matches_struct_type(const KAst *own, keel_slice_char name) {
    for (size_t k = 0; k < own->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&own->nodes, k);
        if (n->kind != K_AST_TYPE || n->name_end != n->name_first + 1) continue;
        KToken t = emit_shared_tok(own, n->name_first);
        if (t.len == name.len && memcmp(t.ptr, name.ptr, name.len) == 0) return n;
    }
    return NULL;
}




static const KSymbol *emit_matches_field_set(const KAst *ast, const KModule *owner, KToken setk) {
    keel_slice_char name = { setk.len, (char *)setk.ptr };
    if (!owner) {
        const KSymbol *s = ast->symbols ? names_resolve(ast->symbols, name) : NULL;
        return s && s->kind == K_SYM_TAGS ? s : NULL;
    }
    for (size_t i = 0; i < owner->symbol_count; i++)
        if (owner->symbols[i].kind == K_SYM_TAGS && k_symtab_same_name(owner->symbols[i].name, name)) return &owner->symbols[i];
    return NULL;
}







static bool emit_matches_field_operand(const KAst *ast, emit_matches_Match *m) {
    KToken var = emit_shared_tok(ast, m->operand), op = emit_shared_tok(ast, m->kw + 3), fld = emit_shared_tok(ast, m->kw + 4);
    size_t dj;
    if (!emit_matches_decl_of(ast, m->kw, var, &dj) || dj < 2) return false;
    size_t tt = emit_matches_word(ast, dj - 1, "*") ? dj - 2 : dj - 1;

    if (tt == 0 || !emit_matches_word_like(ast, tt) || emit_matches_word(ast, tt - 1, ".")) return false;
    KToken tname = emit_shared_tok(ast, tt);
    const KAst *own = ast;
    const KModule *owner = NULL;
    const KAstNode *n = emit_matches_struct_type(ast, (keel_slice_char){ tname.len, (char *)tname.ptr });
    if (!n) {
        const KSymbol *ts = ast->symbols ? names_resolve(ast->symbols, (keel_slice_char){ tname.len, (char *)tname.ptr }) : NULL;
        if (!ts || ts->kind != K_SYM_TYPE || !ts->origin || !ts->origin->ast || ts->origin->ast == ast) return false;
        own = ts->origin->ast;
        owner = ts->origin;
        n = emit_matches_struct_type(own, ts->name);
        if (!n) return false;
    }
    size_t o = NO_TOKEN, c = NO_TOKEN, depth = 0, s = NO_TOKEN;
    for (size_t j = n->first; j < n->end && o == NO_TOKEN; j++) {
        if (emit_matches_word(own, j, "struct")) s = j;
        if (emit_matches_word(own, j, "{")) o = j;
    }
    if (o == NO_TOKEN || s == NO_TOKEN) return false;
    for (size_t j = o; j < n->end && c == NO_TOKEN; j++) {
        if (emit_matches_word(own, j, "{")) depth++;
        else if (emit_matches_word(own, j, "}") && --depth == 0) c = j;
    }
    if (c == NO_TOKEN) return false;

    depth = 0;
    for (size_t j = o + 1; j < c; j++) {
        if (emit_matches_word(own, j, "{") || emit_matches_word(own, j, "(") || emit_matches_word(own, j, "[")) depth++;
        else if (emit_matches_word(own, j, "}") || emit_matches_word(own, j, ")") || emit_matches_word(own, j, "]")) depth--;
        else if (!depth && emit_matches_word(own, j, "tagged") && (emit_matches_word(own, j - 1, "{") || emit_matches_word(own, j - 1, ";"))) {
            size_t semi = j;
            while (semi < c && !emit_matches_word(own, semi, ";")) semi++;
            if (semi >= c || semi < j + 4 || !emit_matches_same_text(emit_shared_tok(own, semi - 1), fld)) continue;
            size_t name = semi - 1;
            if (!emit_matches_ident(own, j + 1) || !(emit_matches_word_like(own, name - 1) || emit_matches_word(own, name - 1, "*"))) return false;
            const KSymbol *sym = emit_matches_field_set(own, owner, emit_shared_tok(own, j + 1));
            if (!sym) return false;
            m->set_len = names_mangle(sym, (keel_slice_char){ sizeof m->set, m->set });
            if (m->set_len == 0 || m->set_len > sizeof m->set) return false;
            bool fptr = emit_matches_word(own, name - 1, "*");
            const char *label = fptr ? "->tag" : ".tag";
            size_t q = 0;
            if (var.len + op.len + fld.len + 6 > sizeof m->disc) return false;
            memcpy(m->disc + q, var.ptr, var.len); q += var.len;
            memcpy(m->disc + q, op.ptr, op.len); q += op.len;
            memcpy(m->disc + q, fld.ptr, fld.len); q += fld.len;
            memcpy(m->disc + q, label, strlen(label)); q += strlen(label);
            m->disc_len = q;
            return true;
        }
    }
    return false;
}






static int emit_matches_break_owner(const KAst *ast, size_t open, size_t close, size_t target) {
    bool owned[BLOCK_CAP];
    size_t nb = 0, paren = 0;
    int hdr = 0;
    size_t hdr_paren = 0;
    bool unb = false;
    size_t unb_depth = 0, unb_paren = 0;
    for (size_t j = open + 1; j < close; j++) {
        if (j == target) {
            if (hdr == 2 || unb) return BREAK_OWN;
            for (size_t b = 0; b < nb; b++)
                if (owned[b]) return BREAK_OWN;
            return BREAK_ARM;
        }
        if (hdr == 1) {
            if (emit_matches_word(ast, j, "(")) paren++;
            else if (emit_matches_word(ast, j, ")") && --paren == hdr_paren) hdr = 2;
            continue;
        }
        if (hdr == 2) {
            hdr = 0;
            if (emit_matches_word(ast, j, "{")) {
                if (nb == BLOCK_CAP) return BREAK_DEEP;
                owned[nb++] = true;
                continue;
            }
            unb = true;
            unb_depth = nb;
            unb_paren = paren;
        }
        if (emit_matches_word(ast, j, "for") || emit_matches_word(ast, j, "while") || emit_matches_word(ast, j, "switch") ||
            emit_matches_word(ast, j, "foreach") || emit_matches_word(ast, j, "match") || emit_matches_word(ast, j, "do")) {
            if (emit_matches_word(ast, j + 1, "(")) {
                hdr = 1;
                hdr_paren = paren;
            } else {
                hdr = 2;
            }
            continue;
        }
        if (emit_matches_word(ast, j, "{")) {
            if (nb == BLOCK_CAP) return BREAK_DEEP;
            owned[nb++] = false;
        } else if (emit_matches_word(ast, j, "}")) {
            if (nb == 0) return BREAK_DEEP;
            nb--;
            if (unb && nb == unb_depth && !emit_matches_word(ast, j + 1, "else")) unb = false;
        } else if (emit_matches_word(ast, j, "(")) {
            paren++;
        } else if (emit_matches_word(ast, j, ")")) {
            if (paren == 0) return BREAK_DEEP;
            paren--;
        } else if (emit_matches_word(ast, j, ";") && unb && nb == unb_depth && paren == unb_paren && !emit_matches_word(ast, j + 1, "else")) {
            unb = false;
        }
    }
    return BREAK_DEEP;
}







static bool emit_matches_resolve_operand(const KAst *ast, const KIsland *is, emit_matches_Match *m, KToken name) {
    const char *t = keel_buffer_char_ptr(&ast->island_text, is->text);
    size_t len = is->text_len, p = 0;
    while (p < len && t[p] != '(') p++;
    size_t ts = p + 1, te = ts;
    while (te + 1 < len && !(t[te] == ')' && t[te + 1] == ':')) te++;
    if (p >= len || te + 1 >= len) return false;
    size_t q = 0;
    if (te - ts > 7 && memcmp(t + ts, "tagged ", 7) == 0) {
        size_t s = ts + 7, e = s;
        while (e < te && t[e] != ' ') e++;
        if (e == s) return false;
        for (size_t k = s; k < e; k++) if (t[k] == '.') return false;
        const KSymbol *sym = ast->symbols ? names_resolve(ast->symbols, (keel_slice_char){ e - s, (char *)t + s }) : NULL;
        if (!sym) return false;
        m->set_len = names_mangle(sym, (keel_slice_char){ sizeof m->set, m->set });
        if (m->set_len == 0 || m->set_len > sizeof m->set) return false;
        memcpy(m->disc, name.ptr, name.len);
        q = name.len;
        const char *f = m->ptr ? "->tag" : ".tag";
        memcpy(m->disc + q, f, strlen(f));
        m->disc_len = q + strlen(f);
        return true;
    }
    const char *sym;
    size_t sym_len;
    if (!ast->symbols || !emit_common_type_symbol(ast, t + ts, te - ts, &sym, &sym_len)) return false;

    const KSymbol *by_name = names_resolve(ast->symbols, (keel_slice_char){ te - ts, (char *)t + ts });
    for (size_t i = 0; i < ast->symbols->len + 1; i++) {
        const KSymbol *s = i < ast->symbols->len ? keel_buffer_KSymbol_ptr(ast->symbols, i) : by_name;
        if (!s) continue;
        char ms[NAME_CAP];
        size_t ml = names_mangle(s, (keel_slice_char){ sizeof ms, ms });
        if (ml != sym_len || memcmp(ms, sym, ml) != 0) continue;
        if (s->kind == K_SYM_TAGS) {
            memcpy(m->set, ms, ml);
            m->set_len = ml;
            if (m->ptr) m->disc[q++] = '*';
            memcpy(m->disc + q, name.ptr, name.len);
            m->disc_len = q + name.len;
            return true;
        }
        if ((s->kind != K_SYM_TYPE && s->kind != K_SYM_MODIFIER) || !s->origin || !s->origin->ast) return false;
        const KAst *own = s->origin->ast;
        for (size_t n = 0; n < own->nodes.len; n++) {
            const KAstNode *fn = keel_buffer_KAstNode_ptr(&own->nodes, n);
            if (fn->kind != K_AST_FUNCTION || fn->name_first >= fn->name_end || !emit_shared_text_is(emit_shared_tok(own, fn->name_first), "tag")) continue;

            size_t r = fn->first;
            while (r < fn->name_first && (emit_shared_is_visibility(emit_shared_tok(own, r)) || emit_shared_text_is(emit_shared_tok(own, r), "inline"))) r++;
            if (r + 1 != fn->name_first) return false;
            KToken ret = emit_shared_tok(own, r);
            bool vptr = false;
            for (size_t j = fn->name_first + 1; j < fn->body_first && !emit_shared_text_is(emit_shared_tok(own, j), ")"); j++)
                if (emit_shared_text_is(emit_shared_tok(own, j), "*")) vptr = true;
            size_t sl = emit_mangle_decl(s->origin->name, (keel_slice_char){ ret.len, (char *)ret.ptr }, true, (keel_slice_char){ sizeof m->set, m->set });
            if (sl == 0 || sl > sizeof m->set) return false;
            m->set_len = sl;
            char verb[NAME_CAP];
            size_t vl = emit_mangle_decl(s->origin->name, (keel_slice_char){ 3, (char *)"tag" }, false, (keel_slice_char){ sizeof verb, verb });
            if (vl > sizeof verb || vl + 4 + name.len + 2 > sizeof m->disc) return false;
            memcpy(m->disc, verb, vl);
            q = vl;
            m->disc[q++] = '(';
            if (vptr && !m->ptr) m->disc[q++] = '&';
            if (!vptr && m->ptr) m->disc[q++] = '*';
            memcpy(m->disc + q, name.ptr, name.len);
            q += name.len;
            m->disc[q++] = ')';
            m->disc_len = q;
            return true;
        }
        return false;
    }
    return false;
}

static bool emit_matches_analyze(const KAst *ast, const KIsland *is, emit_matches_Match *m) {
    if (is->kind != K_ISLAND_MATCH) return false;
    m->kw = is->anchor;
    if (!emit_matches_word(ast, m->kw, "match") || !emit_matches_word(ast, m->kw + 1, "(")) return false;
    m->operand = m->kw + 2;
    m->column = false;
    m->field = false;
    if (emit_matches_ident(ast, m->kw + 2) && emit_matches_word(ast, m->kw + 3, ")")) {
        m->rp = m->kw + 3;
    } else if (emit_matches_ident(ast, m->kw + 2) && (emit_matches_word(ast, m->kw + 3, "->") || emit_matches_word(ast, m->kw + 3, ".")) &&
               emit_matches_ident(ast, m->kw + 4) && emit_matches_word(ast, m->kw + 5, ")")) {
        m->rp = m->kw + 5;
        m->field = true;
    } else {

        size_t depth = 0, j = m->kw + 1;
        for (; j < ast->tokens.len; j++) {
            if (emit_matches_word(ast, j, "(")) depth++;
            else if (emit_matches_word(ast, j, ")") && --depth == 0) break;
        }
        if (j >= ast->tokens.len) return false;
        m->rp = j;
        for (size_t k = 0; k < ast->islands.len && !m->column; k++) {
            const KIsland *c = keel_buffer_KIsland_ptr(&ast->islands, k);
            size_t close;
            if (c->kind != K_ISLAND_COLUMN || c->anchor != m->operand) continue;
            if (!emit_extents_column_set(ast, c, m->set, sizeof m->set, &m->set_len, &close) || close + 1 != m->rp) return false;
            m->column = true;
        }
        if (!m->column) return false;
    }
    if (!emit_matches_word(ast, m->rp + 1, "{")) return false;
    m->open = m->rp + 1;
    m->close = emit_defer_scope_block_close(ast, m->open);
    if (m->close == NO_TOKEN) return false;

    m->oneline = !emit_matches_has_newline(ast, emit_shared_tok_off(ast, m->open), emit_shared_tok_off(ast, m->close));
    if (m->oneline) {
        if (m->column || !emit_matches_ends_line(ast, emit_shared_tok_end(ast, m->close))) return false;
    } else if (!emit_matches_ends_line(ast, emit_shared_tok_end(ast, m->open)) || !emit_matches_starts_line(ast, emit_shared_tok_off(ast, m->close)) ||
               !emit_matches_ends_line(ast, emit_shared_tok_end(ast, m->close))) {
        return false;
    }


    KToken name = emit_shared_tok(ast, m->operand);
    if (m->column) goto labels;
    if (m->field) {
        if (!emit_matches_field_operand(ast, m)) return false;
        goto labels;
    }
    size_t dj;
    if (!emit_matches_decl_of(ast, m->kw, name, &dj)) return false;
    m->ptr = emit_matches_word(ast, dj - 1, "*");
    if (!emit_matches_resolve_operand(ast, is, m, name)) return false;

labels:

    m->n = 0;
    size_t depth = 0;
    for (size_t j = m->open + 1; j < m->close; j++) {
        if (emit_matches_word(ast, j, "{") || emit_matches_word(ast, j, "(") || emit_matches_word(ast, j, "[")) depth++;
        else if (emit_matches_word(ast, j, "}") || emit_matches_word(ast, j, ")") || emit_matches_word(ast, j, "]")) depth--;
        else if (!depth && emit_matches_ident(ast, j) && emit_matches_word(ast, j + 1, ":") &&
                 (emit_matches_word(ast, j - 1, "{") || emit_matches_word(ast, j - 1, ";") || emit_matches_word(ast, j - 1, "}") || emit_matches_word(ast, j - 1, ":"))) {
            if (m->n == MAX_LABELS) return false;


            size_t off = emit_shared_tok_off(ast, j);
            bool stacked = m->n > 0 && j == m->colon[m->n - 1] + 1 &&
                           !emit_matches_has_newline(ast, emit_shared_tok_end(ast, m->colon[m->n - 1]), off);
            if (!m->oneline && !stacked && !emit_matches_starts_line(ast, off)) return false;
            m->label[m->n] = j;
            m->colon[m->n++] = j + 1;
        }
    }
    if (m->n == 0) return false;





    for (size_t i = 0; i < m->n; i++) {
        bool stacked_after = i + 1 < m->n && m->label[i + 1] == m->colon[i] + 1;
        m->inl[i] = !stacked_after && !emit_matches_ends_line(ast, emit_shared_tok_end(ast, m->colon[i]));
    }
    for (size_t i = 0; i < m->n; i++) {
        if (!m->inl[i]) continue;
        size_t lim = i + 1 < m->n ? m->label[i + 1] : m->close;
        if (lim <= m->colon[i] + 1) return false;
        size_t last = lim - 1;
        if (!m->oneline && emit_shared_tok_off(ast, last) >= emit_matches_line_end(ast, emit_shared_tok_end(ast, m->colon[i]))) return false;
        if (!emit_matches_word(ast, last, ";") && !emit_matches_word(ast, last, "}")) return false;
    }


    for (size_t j = m->open + 1; j < m->close; j++)
        if (emit_matches_word(ast, j, "break") && emit_matches_break_owner(ast, m->open, m->close, j) == BREAK_DEEP) return false;
    return true;
}

int emit_matches_match_break_owner(const KAst *ast, const KAstNode *fn, size_t token, size_t *open) {
    size_t best = 0;
    int owner = 0;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        emit_matches_Match m;
        if (is->kind != K_ISLAND_MATCH || is->anchor < fn->body_first || is->anchor >= fn->body_end ||
            !emit_matches_analyze(ast, is, &m) || token <= m.open || token >= m.close || m.open < best) continue;
        best = m.open;
        *open = m.open;
        int b = emit_matches_break_owner(ast, m.open, m.close, token);
        owner = b == BREAK_ARM ? 1 : b == BREAK_OWN ? 2 : -1;
    }
    return owner;
}

bool emit_matches_handles_match(const KAst *ast, const KIsland *is) {
    emit_matches_Match m;
    return is->kind == K_ISLAND_MATCH && emit_matches_analyze(ast, is, &m);
}

static size_t emit_matches_put(char *w, size_t q, const char *s, size_t n) {
    memcpy(w + q, s, n);
    return q + n;
}

static size_t emit_matches_put_uint(char *w, size_t q, size_t v) {
    char rev[24];
    size_t d = 0;
    do { rev[d++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (d) w[q++] = rev[--d];
    return q;
}





KEmJump emit_matches_jump_target(const KAst *ast, const KAstNode *fn, size_t token) {
    KEmJump out = { .kind = K_EM_JUMP_INVALID, .target = NO_TOKEN };
    if (!fn) return out;
    if (emit_matches_word(ast, token, "return")) {
        out.kind = K_EM_JUMP_BLOCK;
        out.target = fn->body_first - 1;
    } else if (emit_matches_word(ast, token, "goto")) {
        out.target = emit_defer_scope_goto_target(ast, fn, token);
        if (out.target != NO_TOKEN) out.kind = K_EM_JUMP_BLOCK;
    } else if (emit_matches_word(ast, token, "break")) {
        size_t open = NO_TOKEN;
        int owner = emit_matches_match_break_owner(ast, fn, token, &open);
        if (owner == 1) return (KEmJump){ .kind = K_EM_JUMP_MATCH, .target = open };
        out.target = emit_defer_scope_exit_target(ast, fn, token, true);
        if (out.target != NO_TOKEN) out.kind = K_EM_JUMP_BLOCK;
        else if (owner == 2) out.kind = K_EM_JUMP_LOCAL;
    } else if (emit_matches_word(ast, token, "continue")) {
        out.target = emit_defer_scope_exit_target(ast, fn, token, false);
        if (out.target != NO_TOKEN) out.kind = K_EM_JUMP_BLOCK;
    }
    return out;
}


void emit_matches_edits_match(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const char *src = ast->source.ptr;
    size_t ordinal = 0;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        emit_matches_Match m;
        if (is->kind != K_ISLAND_MATCH || is->anchor < fn->first || is->anchor >= fn->end || !emit_matches_analyze(ast, is, &m)) continue;
        size_t N = ordinal++;
        size_t kw_off = emit_shared_tok_off(ast, m.kw), close_off = emit_shared_tok_off(ast, m.close);
        if (close_off < a && kw_off < a && !(m.close >= fn->first)) continue;

        size_t ind0 = emit_matches_line_start(ast, kw_off), ind_n = kw_off - ind0;
        const char *ind = src + ind0;
        char id[16];
        size_t idn = emit_matches_put_uint(id, 0, N);


        size_t ln_of_a = emit_shared_line_at(e, a);


        if (kw_off >= a && kw_off < b) {
            size_t width = 8;
            for (size_t i = 0; i < m.n; i++) {
                size_t w = 5 + m.set_len + 1 + emit_shared_tok(ast, m.label[i]).len + 1;
                if (w > width) width = w;
            }
            size_t need = 64 + m.n * (ind_n + width + 64 + 2 * (m.set_len + 16)) + 3 * ind_n + 128;
            char *w = emit_shared_scratch(e, need);
            if (!w) return;
            size_t q = 0;
            q = emit_matches_put(w, q, "switch (", sizeof "switch (" - 1);
            if (!m.column) q = emit_matches_put(w, q, m.disc, m.disc_len);
            q = emit_matches_put(w, q, ") {", 3);
            for (size_t i = 0; i < m.n; i++) {
                KToken tag = emit_shared_tok(ast, m.label[i]);
                q = emit_matches_put(w, q, "\n", sizeof "\n" - 1);
                q = emit_matches_put(w, q, ind, ind_n);
                q = emit_matches_put(w, q, "case ", sizeof "case " - 1);
                q = emit_matches_put(w, q, m.set, m.set_len);
                q = emit_matches_put(w, q, "_", sizeof "_" - 1);
                q = emit_matches_put(w, q, tag.ptr, tag.len);
                q = emit_matches_put(w, q, ":", sizeof ":" - 1);
                size_t used = 5 + m.set_len + 1 + tag.len + 1;
                for (size_t sp = used; sp < width + 1; sp++) w[q++] = ' ';
                q = emit_matches_put(w, q, "goto keel__m", sizeof "goto keel__m" - 1);
                q = emit_matches_put(w, q, id, idn);
                q = emit_matches_put(w, q, "_", sizeof "_" - 1);
                q = emit_matches_put(w, q, tag.ptr, tag.len);
                q = emit_matches_put(w, q, ";", sizeof ";" - 1);
            }
            q = emit_matches_put(w, q, "\n", sizeof "\n" - 1);
            q = emit_matches_put(w, q, ind, ind_n);
            q = emit_matches_put(w, q, "default:", sizeof "default:" - 1);
            for (size_t sp = 8; sp < width + 1; sp++) w[q++] = ' ';
            q = emit_matches_put(w, q, "KEEL_CHECK(0, \"tag-out-of-range\"); goto keel__m", sizeof "KEEL_CHECK(0, \"tag-out-of-range\"); goto keel__m" - 1);
            q = emit_matches_put(w, q, id, idn);
            q = emit_matches_put(w, q, "_end;\n", sizeof "_end;\n" - 1);
            q = emit_matches_put(w, q, ind, ind_n);
            q = emit_matches_put(w, q, "}", sizeof "}" - 1);
            if (m.column) {

                emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = kw_off, .skip = emit_shared_tok_end(ast, m.kw + 1) - kw_off,
                    .text = w, .text_len = sizeof "switch (" - 1 });
                emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_off(ast, m.rp), .skip = emit_shared_tok_end(ast, m.open) - emit_shared_tok_off(ast, m.rp),
                    .text = w + sizeof "switch (" - 1, .text_len = q - (sizeof "switch (" - 1) });
            } else if (m.oneline) {


                KToken tag = emit_shared_tok(ast, m.label[0]);
                q = emit_matches_put(w, q, "\n", 1);
                q = emit_matches_put(w, q, ind, ind_n);
                q = emit_matches_put(w, q, "keel__m", sizeof "keel__m" - 1);
                q = emit_matches_put(w, q, id, idn);
                q = emit_matches_put(w, q, "_", 1);
                q = emit_matches_put(w, q, tag.ptr, tag.len);
                q = m.n > 1 && m.label[1] == m.colon[0] + 1 ? emit_matches_put(w, q, ":", 1) : emit_matches_put(w, q, ": {", 3);
                emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = kw_off, .skip = emit_shared_tok_end(ast, m.colon[0]) - kw_off,
                    .text = w, .text_len = q });
            } else {
                emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = kw_off, .skip = emit_shared_tok_end(ast, m.open) - kw_off,
                    .text = w, .text_len = q });
            }
        }


        size_t lab0 = emit_matches_line_start(ast, emit_shared_tok_off(ast, m.label[0]));
        size_t delta = 0;
        while (lab0 + delta < ast->source.len && src[lab0 + delta] == ' ') delta++;
        delta = delta > ind_n ? delta - ind_n : 0;
        if (delta && a > lab0 && a < close_off && ast->source.ptr[a] != '\n') {
            bool label_line = false;
            for (size_t i = 0; i < m.n; i++) label_line = label_line || emit_matches_line_start(ast, emit_shared_tok_off(ast, m.label[i])) == a;
            size_t lead = 0;
            while (a + lead < b && src[a + lead] == ' ') lead++;
            if (a == emit_matches_line_start(ast, close_off)) label_line = true;
            if (!label_line && lead >= delta && a + lead < b && src[a + lead] != '\n')
                emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_DROP, .at = a, .skip = delta });
        }


        for (size_t i = 0; i < m.n; i++) {
            size_t first_off = emit_shared_tok_off(ast, m.label[i]);
            if (first_off < a || first_off >= b) continue;
            if (m.oneline && i == 0) continue;
            bool stacked_after = i + 1 < m.n && m.label[i + 1] == m.colon[i] + 1;
            bool starts_group = i == 0 || m.label[i] != m.colon[i - 1] + 1;
            KToken tag = emit_shared_tok(ast, m.label[i]);
            size_t to = emit_shared_tok_end(ast, m.colon[i]);
            char *w = emit_shared_scratch(e, 3 * ind_n + 2 * tag.len + 128);
            if (!w) return;
            size_t q = 0;
            if (!emit_matches_starts_line(ast, first_off)) {


                size_t from = starts_group ? first_off : emit_shared_tok_end(ast, m.colon[i - 1]);
                if (starts_group) {
                    q = emit_matches_put(w, q, "} goto keel__m", sizeof "} goto keel__m" - 1);
                    q = emit_matches_put(w, q, id, idn);
                    q = emit_matches_put(w, q, "_end; ", sizeof "_end; " - 1);
                } else {
                    q = emit_matches_put(w, q, " ", 1);
                }
                q = emit_matches_put(w, q, "keel__m", sizeof "keel__m" - 1);
                q = emit_matches_put(w, q, id, idn);
                q = emit_matches_put(w, q, "_", sizeof "_" - 1);
                q = emit_matches_put(w, q, tag.ptr, tag.len);
                q = stacked_after ? emit_matches_put(w, q, ":", 1) : emit_matches_put(w, q, ": {", 3);
                emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = from, .skip = to - from, .text = w, .text_len = q });
            } else {
                size_t from = emit_matches_line_start(ast, first_off);
                if (starts_group && i > 0 && m.inl[i - 1]) {

                    q = emit_matches_put(w, q, "L", sizeof "L" - 1);
                    q = emit_matches_put_uint(w, q, ln_of_a);
                    q = emit_matches_put(w, q, "|", sizeof "|" - 1);
                    q = emit_matches_put(w, q, ind, ind_n);
                    q = emit_matches_put(w, q, "goto keel__m", sizeof "goto keel__m" - 1);
                    q = emit_matches_put(w, q, id, idn);
                    q = emit_matches_put(w, q, "_end;\nT|", sizeof "_end;\nT|" - 1);
                } else if (starts_group && i > 0) {

                    q = emit_matches_put(w, q, "L", sizeof "L" - 1);
                    q = emit_matches_put_uint(w, q, ln_of_a);
                    q = emit_matches_put(w, q, "|", sizeof "|" - 1);
                    q = emit_matches_put(w, q, ind, ind_n);
                    q = emit_matches_put(w, q, "}\nL", sizeof "}\nL" - 1);
                    q = emit_matches_put_uint(w, q, ln_of_a + 1);
                    q = emit_matches_put(w, q, "|", sizeof "|" - 1);
                    q = emit_matches_put(w, q, ind, ind_n);
                    q = emit_matches_put(w, q, "goto keel__m", sizeof "goto keel__m" - 1);
                    q = emit_matches_put(w, q, id, idn);
                    q = emit_matches_put(w, q, "_end;\nT|", sizeof "_end;\nT|" - 1);
                }
                q = emit_matches_put(w, q, ind, ind_n);
                q = emit_matches_put(w, q, "keel__m", sizeof "keel__m" - 1);
                q = emit_matches_put(w, q, id, idn);
                q = emit_matches_put(w, q, "_", sizeof "_" - 1);
                q = emit_matches_put(w, q, tag.ptr, tag.len);
                q = stacked_after ? emit_matches_put(w, q, ":", 1) : emit_matches_put(w, q, ": {", 3);
                if (starts_group && i > 0)
                    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = from, .skip = to - from, .text = w, .text_len = q });
                else
                    emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = from, .skip = to - from, .text = w, .text_len = q });
            }



            if (!m.oneline && m.inl[i]) {
                size_t lim = i + 1 < m.n ? m.label[i + 1] : m.close;
                emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit_shared_tok_end(ast, lim - 1), .skip = 0, .text = " }", .text_len = 2 });
            }
        }


        for (size_t j = m.open + 1; j < m.close; j++) {
            if (!emit_matches_word(ast, j, "break")) continue;
            size_t off = emit_shared_tok_off(ast, j);
            if (off < a || off >= b) continue;
            KEmJump jump = emit_matches_jump_target(ast, fn, j);
            if (jump.kind != K_EM_JUMP_MATCH || jump.target != m.open) continue;
            char *w = emit_shared_scratch(e, 32);
            if (!w) return;
            size_t q = emit_matches_put(w, 0, "goto keel__m", sizeof "goto keel__m" - 1);
            q = emit_matches_put(w, q, id, idn);
            q = emit_matches_put(w, q, "_end", sizeof "_end" - 1);
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = off, .skip = 5, .text = w, .text_len = q,
                .flow_exit = true, .flow_target = jump.target });
        }


        if (close_off >= a && close_off < b) {
            char *w = emit_shared_scratch(e, 2 * ind_n + 48);
            if (!w) return;
            size_t q = 0;
            if (m.oneline) {

                q = emit_matches_put(w, q, "} ", 2);
            } else if (!m.inl[m.n - 1]) {

                q = emit_matches_put(w, q, "}\n", sizeof "}\n" - 1);
                q = emit_matches_put(w, q, ind, ind_n);
            }
            q = emit_matches_put(w, q, "keel__m", sizeof "keel__m" - 1);
            q = emit_matches_put(w, q, id, idn);
            q = emit_matches_put(w, q, "_end: ;", sizeof "_end: ;" - 1);
            emit_shared_push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close_off, .skip = 1, .text = w, .text_len = q });
        }
    }
}
