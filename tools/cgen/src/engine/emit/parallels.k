/*
   FILE: parallels.k
   DESC: The `parallel` block and the exits of its worker
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/parallels.k — the `parallel` block and the exits of its worker (emit_types.h;
 * codegen design E5: one file per construction; spec §4.8, backend §5.9). The header line
 *
 *   parallel NAME POLICY (size_t w : 0..K; T part : C [; (captures)]) {
 *
 * becomes the control symbol, the container's temporary and the worker loop, on the lines
 * the header and the block's closing `}` held; the body keeps its lines, one level deeper:
 *
 *   keel_parallel_control NAME = { .workers = K, .target = T };
 *   {   S *keel__c<N> = C;
 *
 *       #pragma omp parallel for num_threads(K) default(none) \
 *               shared(keel__c<N>, NAME, ...) firstprivate(...)
 *       for (size_t w = 0; w < K; w++) {
 *           T part = S_partition(keel__c<N>, K, w);
 *           body
 *           keel__end<M>: ;
 *       }
 *   }
 *
 * `win;` and `fail;` write the control symbol and jump to the label; `parallel.interrupted(NAME)`
 * reads the flag where it stands (rules 8 to 11). The directive is always written: without
 * `-fopenmp` the C compiler ignores it (rule 5.9.1.2).
 *
 * The header may run over several lines (its edit covers them: emit/core.k leaves them out) and the
 * `{` may stand on a line of its own; the workers are `0..K` with K a decimal or a constexpr of
 * a decimal (the literal is written, backend §5.9 r4). The policy is ALL, ANY, a decimal or a
 * constexpr of a decimal (its literal is written). A block may also stand on one line with its
 * header and its `}` (`parallel v ALL (…) { foreach (…) { … } }`): the body then starts a line of
 * its own, one level deeper, and emit_range writes the header's line and the body's as two parts,
 * so the body gets its own #line. Refused (handles_parallel answers false): a `{` that does
 * not end its line when the block spans lines, a one-line block with no blank after its `{`,
 * workers other than `0..K`, any other policy, a partition binder with more than one name, a
 * capture not declared in the function. */
module emit.parallels;
import emit.common;
import emit.defer_scope;
import emit.indexing;
import emit.shared;
import_c <string.h>;
import_c "engine/emit/emit_types.h";

#define NO_TOKEN ((size_t)-1)
#define MAX_CAPS 16

typedef struct {
    size_t kw, name, policy;
    size_t open;                    /* the header's `(` */
    size_t wtype_a, wtype_b, wname; /* `size_t w` */
    size_t zero, dots, count;       /* `0 .. K` */
    size_t workers;                 /* K, as a number: the literal or the constexpr's value */
    size_t ptype_a, ptype_b, pname; /* `T part` */
    size_t cont;                    /* the container variable */
    size_t caps[MAX_CAPS], ncaps;
    size_t brace, close;            /* the body's `{` and `}` */
    const char *sym; size_t sym_len;        /* the container's instance */
    const char *part; size_t part_len;      /* the partition verb's symbol */
    bool part_wants_pointer;                /* its own first parameter: byref or not (§4.8 regra 5) */
    bool is_const;              /* the container's declaration is `const` */
    bool by_pointer;
    bool one_line;                  /* the header, the body and the `}` stand on one line */
    size_t target;
} Par;

priv bool word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit.shared.text_is(emit.shared.tok(ast, i), s);
}

priv bool ident(const KAst *ast, size_t i) {
    return i < ast->tokens.len && token_is_ident(emit.shared.tok(ast, i));
}

priv size_t line_start(const KAst *ast, size_t off) {
    while (off > 0 && ast->source.ptr[off - 1] != '\n') off--;
    return off;
}

priv bool ends_line(const KAst *ast, size_t off) {
    for (size_t p = off; p < ast->source.len && ast->source.ptr[p] != '\n'; p++)
        if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}

priv bool starts_line(const KAst *ast, size_t off) {
    for (size_t p = line_start(ast, off); p < off; p++)
        if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}

/* whether a line break lies in [a, b) */
priv bool newline_between(const KAst *ast, size_t a, size_t b) {
    for (size_t p = a; p < b; p++) if (ast->source.ptr[p] == '\n') return true;
    return false;
}

/* whether [a, b) holds only blanks (none is fine) */
priv bool blanks(const KAst *ast, size_t a, size_t b) {
    for (size_t p = a; p < b; p++) if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}

priv bool decimal(KToken t) {
    if (!t.len) return false;
    for (size_t i = 0; i < t.len; i++) if (t.ptr[i] < '0' || t.ptr[i] > '9') return false;
    return true;
}

priv bool analyze(Emit *e, const KAst *ast, const KIsland *is, const KAstNode *fn, Par *p) {
    if (is->kind != K_ISLAND_PARALLEL) return false;
    p->kw = is->anchor;
    if (!word(ast, p->kw, "parallel") || !ident(ast, p->kw + 1) || !word(ast, p->kw + 3, "(")) return false;
    p->name = p->kw + 1;
    p->policy = p->kw + 2;
    p->open = p->kw + 3;
    /* the policy is the target: ALL is 0 (nobody fails), ANY is 1, a decimal N is N wins, and a
     * constexpr of a decimal is its value, written as the literal (backend §5.9, rule 10) */
    KToken pol = emit.shared.tok(ast, p->policy);
    p->target = 0;
    if (emit.shared.text_is(pol, "ALL")) p->target = 0;
    else if (emit.shared.text_is(pol, "ANY")) p->target = 1;
    else if (decimal(pol)) for (size_t i = 0; i < pol.len; i++) p->target = p->target * 10 + (size_t)(pol.ptr[i] - '0');
    else {
        long v = 0;
        if (!token_is_ident(pol) || !emit.indexing.constexpr_value(ast, fn, p->kw, p->policy, &v) || v < 0) return false;
        p->target = (size_t)v;
    }

    /* `size_t w : 0 .. K ;` */
    size_t c1 = NO_TOKEN;
    for (size_t i = p->open + 1; i < ast->tokens.len && c1 == NO_TOKEN; i++) {
        if (word(ast, i, ":")) c1 = i;
        else if (word(ast, i, ";") || word(ast, i, "{")) return false;
    }
    if (c1 == NO_TOKEN || c1 < p->open + 3 || !ident(ast, c1 - 1)) return false;
    p->wtype_a = p->open + 1; p->wtype_b = c1 - 1; p->wname = c1 - 1;
    p->zero = c1 + 1; p->dots = c1 + 2; p->count = c1 + 3;
    if (!word(ast, p->zero, "0") || !word(ast, p->dots, "..") || !word(ast, p->count + 1, ";")) return false;
    long k = 0;
    if (decimal(emit.shared.tok(ast, p->count))) {
        for (size_t i = 0; i < emit.shared.tok(ast, p->count).len; i++) k = k * 10 + (emit.shared.tok(ast, p->count).ptr[i] - '0');
    } else if (!ident(ast, p->count) || !emit.indexing.constexpr_value(ast, fn, p->kw, p->count, &k) || k < 0) {
        return false;   /* the workers are a decimal, or a constexpr whose initializer is one */
    }
    if (token_is_inclusive_dots(emit.shared.tok(ast, p->dots))) k++;   /* `0..=3` is four workers (spec §4.5) */
    p->workers = (size_t)k;

    /* `T part : C` */
    size_t c2 = NO_TOKEN;
    for (size_t i = p->count + 2; i < ast->tokens.len && c2 == NO_TOKEN; i++) {
        if (word(ast, i, ":")) c2 = i;
        else if (word(ast, i, ";") || word(ast, i, "{") || word(ast, i, ")")) return false;
    }
    if (c2 == NO_TOKEN || c2 < p->count + 4 || !ident(ast, c2 - 1) || !ident(ast, c2 + 1)) return false;
    p->ptype_a = p->count + 2; p->ptype_b = c2 - 1; p->pname = c2 - 1;
    p->cont = c2 + 1;

    /* `)` or `; ( a , b ) )` */
    size_t j = p->cont + 1;
    p->ncaps = 0;
    if (word(ast, j, ";")) {
        if (!word(ast, j + 1, "(")) return false;
        j += 2;
        while (!word(ast, j, ")")) {
            if (p->ncaps == MAX_CAPS) { emit.shared.note_cap(e, "!a `parallel` capture list with more than 16 names: the emitter holds 16 (MAX_CAPS in engine/emit/parallels.k); capture fewer names, or one struct"); return false; }
            if (!ident(ast, j)) return false;
            p->caps[p->ncaps++] = j++;
            if (word(ast, j, ",")) j++;
            else if (!word(ast, j, ")")) return false;
        }
        j++;
    }
    if (!word(ast, j, ")") || !word(ast, j + 1, "{")) return false;
    p->brace = j + 1;
    if (!starts_line(ast, emit.shared.tok_off(ast, p->kw))) return false;
    p->close = emit.defer_scope.block_close(ast, p->brace);
    if (p->close == NO_TOKEN || !ends_line(ast, emit.shared.tok_end(ast, p->close))) return false;
    /* one line: the header, the body and the block's `}` on the header's line, with blanks between them;
     * otherwise the `{` ends its line and the `}` starts one */
    p->one_line = !newline_between(ast, emit.shared.tok_off(ast, p->kw), emit.shared.tok_end(ast, p->close));
    if (p->one_line) {
        /* the body keeps a blank after its `{` (the cut of emit_range is there) */
        if (p->close == p->brace + 1 || emit.shared.tok_off(ast, p->brace + 1) == emit.shared.tok_end(ast, p->brace) ||
                !blanks(ast, emit.shared.tok_end(ast, p->brace), emit.shared.tok_off(ast, p->brace + 1)) ||
                !blanks(ast, emit.shared.tok_end(ast, p->close - 1), emit.shared.tok_off(ast, p->close))) return false;
    } else if (!ends_line(ast, emit.shared.tok_end(ast, p->brace)) || !starts_line(ast, emit.shared.tok_off(ast, p->close))) return false;

    /* the island: `NAME POLICY (w : 0..K; part : C (<type>)[; (caps)]) → <partition symbol>` */
    const char *t = k_text_at(&ast->island_text, is->text);
    size_t len = is->text_len, arrow = len;
    static const char ARROW[] = "\xE2\x86\x92";
    for (size_t q = 0; q + 3 <= len; q++) if (memcmp(t + q, ARROW, 3) == 0) { arrow = q; break; }
    if (arrow == len) return false;
    size_t s = arrow + 3;
    while (s < len && t[s] == ' ') s++;
    p->part = t + s; p->part_len = len - s;
    if (!p->part_len) return false;
    /* parser/islands.k always ends this island's text with " &1" or
       " &0": whether `partition`'s own first parameter is a pointer
       (byref) or a value — independent of how the container ended up in
       `keel__c<N>`, which edits_parallel always holds as a pointer. */
    if (p->part_len < 3 || p->part[p->part_len - 3] != ' ' || p->part[p->part_len - 2] != '&' ||
        (p->part[p->part_len - 1] != '0' && p->part[p->part_len - 1] != '1'))
        return false;
    p->part_wants_pointer = p->part[p->part_len - 1] == '1';
    p->part_len -= 3;
    if (!p->part_len) return false;
    KToken cont = emit.shared.tok(ast, p->cont);
    size_t q = 0;
    for (; q + cont.len + 2 < arrow; q++)
        if (memcmp(t + q, cont.ptr, cont.len) == 0 && t[q + cont.len] == ' ' && t[q + cont.len + 1] == '(') break;
    if (q + cont.len + 2 >= arrow) return false;
    size_t ts = q + cont.len + 2, te = ts, depth2 = 1;
    while (te < arrow && depth2) { if (t[te] == '(') depth2++; else if (t[te] == ')') depth2--; te++; }
    if (depth2) return false;
    if (!emit.common.type_symbol(ast, t + ts, te - 1 - ts, &p->sym, &p->sym_len)) return false;

    /* by value or by pointer: the declaration of the container in the function */
    KToken c = emit.shared.tok(ast, p->cont);
    bool found = false;
    for (size_t i = fn->first + 1; i < p->kw && !found; i++) {
        KToken x = emit.shared.tok(ast, i);
        if (x.len != c.len || memcmp(x.ptr, c.ptr, c.len) != 0) continue;
        p->is_const = emit.common.const_declared(ast, fn->first, i);
        if (word(ast, i - 1, "*")) { p->by_pointer = true; found = true; }
        else if (ident(ast, i - 1)) { p->by_pointer = false; found = true; }
    }
    if (!found) return false;
    /* each capture must be declared too */
    for (size_t ci = 0; ci < p->ncaps; ci++) {
        KToken x = emit.shared.tok(ast, p->caps[ci]);
        bool d = false;
        for (size_t i = fn->first + 1; i < p->kw && !d; i++) {
            KToken y = emit.shared.tok(ast, i);
            d = y.len == x.len && memcmp(y.ptr, x.ptr, y.len) == 0 && (word(ast, i - 1, "*") || ident(ast, i - 1));
        }
        if (!d) return false;
    }
    return true;
}

priv const KAstNode *fn_of(const KAst *ast, size_t tok) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind == K_AST_FUNCTION && n->body_first != NO_TOKEN && n->body_end != NO_TOKEN && tok >= n->body_first && tok < n->body_end)
            return n;
    }
    return NULL;
}

bool handles_parallel(Emit *e, const KIsland *is) {
    const KAst *ast = e->ast;
    Par p;
    const KAstNode *fn = is->kind == K_ISLAND_PARALLEL ? fn_of(ast, is->anchor) : NULL;
    return fn && analyze(e, ast, is, fn, &p);
}

/* the parallel block whose body holds token `tok`, or false; `n` is its ordinal in the function */
priv bool block_of(const KAst *ast, size_t tok, Par *out, size_t *ordinal) {
    const KAstNode *fn = fn_of(ast, tok);
    if (!fn) return false;
    size_t n = 0;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        Par p;
        if (is->kind != K_ISLAND_PARALLEL || is->anchor < fn->body_first || is->anchor >= tok ||
            !analyze(NULL, ast, is, fn, &p)) continue;
        if (tok > p.brace && tok < p.close) { *out = p; *ordinal = n; return true; }
        n++;
    }
    return false;
}

/* A worker exit targets the end of its innermost parallel block. The same
 * destination record used by defer and match carries the block's ordinal for
 * the generated label; Par keeps the data needed to emit the worker body. */
bool parallel_worker_target(const KAst *ast, size_t token, KEmJump *out) {
    Par p;
    size_t ordinal;
    if (!block_of(ast, token, &p, &ordinal)) return false;
    *out = (KEmJump){ .kind = K_EM_JUMP_WORKER, .target = p.brace, .ordinal = ordinal,
                      .worker_name = p.name, .worker_threshold = p.target };
    return true;
}

priv size_t put(char *w, size_t q, const char *s, size_t n) {
    memcpy(w + q, s, n);
    return q + n;
}
#define LIT(w, q, s) emit_parallels_put(w, q, s, sizeof s - 1)

priv size_t put_uint(char *w, size_t q, size_t v) {
    char rev[24];
    size_t d = 0;
    do { rev[d++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (d) w[q++] = rev[--d];
    return q;
}

priv size_t spaces(char *w, size_t q, size_t n) {
    while (n--) w[q++] = ' ';
    return q;
}

/* the declared type of a captured variable is a pointer: it is shared, else copied */
priv bool captured_pointer(const KAst *ast, const KAstNode *fn, size_t before, KToken x) {
    for (size_t i = fn->first + 1; i < before; i++) {
        KToken y = emit.shared.tok(ast, i);
        if (y.len == x.len && memcmp(y.ptr, x.ptr, y.len) == 0 && word(ast, i - 1, "*")) return true;
    }
    return false;
}

void edits_parallel(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const char *src = ast->source.ptr;
    size_t ordinal = 0;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        Par p;
        if (is->kind != K_ISLAND_PARALLEL || is->anchor < fn->body_first || is->anchor >= fn->body_end ||
            emit.shared.tok_off(ast, is->anchor) >= b || !analyze(e, ast, is, fn, &p)) continue;
        size_t M = ordinal++;
        size_t N = emit.shared.capture_ordinal(ast, fn, p.kw);
        size_t kw_off = emit.shared.tok_off(ast, p.kw), close_off = emit.shared.tok_off(ast, p.close);
        size_t ind_n = kw_off - line_start(ast, kw_off);
        size_t W = p.workers;
        KToken name = emit.shared.tok(ast, p.name);

        if (kw_off >= a && kw_off < b) {
            e->n = 0;
            char *w = emit.shared.scratch(e, PAR_HEADER_CAP);
            if (!w) return;
            size_t q = 0;
            q = LIT(w, q, "keel_parallel_control ");
            q = put(w, q, name.ptr, name.len);
            q = LIT(w, q, " = { .workers = ");
            q = put_uint(w, q, W);
            q = LIT(w, q, ", .target = ");
            q = put_uint(w, q, p.target);
            q = LIT(w, q, " };\n");
            q = spaces(w, q, ind_n);
            q = LIT(w, q, "{   ");
            if (p.is_const) q = LIT(w, q, "const ");
            q = put(w, q, p.sym, p.sym_len);
            q = LIT(w, q, " *keel__c");
            q = put_uint(w, q, N);
            q = LIT(w, q, " = ");
            if (!p.by_pointer) q = LIT(w, q, "&");
            KToken cont = emit.shared.tok(ast, p.cont);
            q = put(w, q, cont.ptr, cont.len);
            q = LIT(w, q, ";\n\n");
            size_t directive = q;   /* where the directive starts: --parallel-lowering=serie drops it */
            q = spaces(w, q, ind_n + 4);
            q = LIT(w, q, "#pragma omp parallel for num_threads(");
            q = put_uint(w, q, W);
            q = LIT(w, q, ") default(none) \\\n");
            q = spaces(w, q, ind_n + 12);
            q = LIT(w, q, "shared(keel__c");
            q = put_uint(w, q, N);
            q = LIT(w, q, ", ");
            q = put(w, q, name.ptr, name.len);
            for (size_t c = 0; c < p.ncaps; c++)
                if (captured_pointer(ast, fn, p.kw, emit.shared.tok(ast, p.caps[c]))) {
                    q = LIT(w, q, ", ");
                    q = put(w, q, emit.shared.tok(ast, p.caps[c]).ptr, emit.shared.tok(ast, p.caps[c]).len);
                }
            q = LIT(w, q, ")");
            bool first = true;
            for (size_t c = 0; c < p.ncaps; c++)
                if (!captured_pointer(ast, fn, p.kw, emit.shared.tok(ast, p.caps[c]))) {
                    q = first ? LIT(w, q, " firstprivate(") : LIT(w, q, ", ");
                    first = false;
                    q = put(w, q, emit.shared.tok(ast, p.caps[c]).ptr, emit.shared.tok(ast, p.caps[c]).len);
                }
            if (!first) q = LIT(w, q, ")");
            q = LIT(w, q, "\n");
            if (!e->opt.omp) q = directive;
            q = spaces(w, q, ind_n + 4);
            q = LIT(w, q, "for (");
            /* the worker's binder is written as the source has it */
            e->n = 0;
            emit.shared.put_range(e, p.wtype_a, p.wtype_b);
            if (!e->ok) return;
            if (q + e->n + 200 > PAR_HEADER_CAP) { emit.shared.limit(e, K_EMIT_LIMIT_HEADER); return; }
            q = put(w, q, e->buf, e->n);
            e->n = 0;
            KToken wn = emit.shared.tok(ast, p.wname);
            q = LIT(w, q, " ");
            q = put(w, q, wn.ptr, wn.len);
            q = LIT(w, q, " = 0; ");
            q = put(w, q, wn.ptr, wn.len);
            q = LIT(w, q, " < ");
            q = put_uint(w, q, W);
            q = LIT(w, q, "; ");
            q = put(w, q, wn.ptr, wn.len);
            q = LIT(w, q, "++) {\n");
            q = spaces(w, q, ind_n + 8);
            emit.shared.put_range(e, p.ptype_a, p.ptype_b);
            if (!e->ok) return;
            if (q + e->n + 300 > PAR_HEADER_CAP) { emit.shared.limit(e, K_EMIT_LIMIT_HEADER); return; }
            q = put(w, q, e->buf, e->n);
            e->n = 0;
            KToken pn = emit.shared.tok(ast, p.pname);
            q = LIT(w, q, " ");
            q = put(w, q, pn.ptr, pn.len);
            q = LIT(w, q, " = ");
            q = put(w, q, p.part, p.part_len);
            q = LIT(w, q, "(");
            if (!p.part_wants_pointer) q = LIT(w, q, "*");
            q = LIT(w, q, "keel__c");
            q = put_uint(w, q, N);
            q = LIT(w, q, ", ");
            q = put_uint(w, q, W);
            q = LIT(w, q, ", ");
            q = put(w, q, wn.ptr, wn.len);
            q = LIT(w, q, ");");
            if (p.one_line) q = LIT(w, q, "\n");   /* the body starts on the next line (emit_range cuts it) */
            if (q > PAR_HEADER_CAP) { emit.shared.limit(e, K_EMIT_LIMIT_HEADER); return; }
            /* the header's tokens were renamed by the module's rules: they are all replaced */
            size_t end = emit.shared.tok_end(ast, p.brace), j = 0;
            for (size_t c = 0; c < *cnt; c++)
                if (ed[c].at < kw_off || ed[c].at >= end) ed[j++] = ed[c];
            *cnt = j;
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = kw_off, .skip = end - kw_off, .text = w, .text_len = q });
        }

        /* the body is one level deeper */
        size_t head_line = line_start(ast, kw_off), close_line = line_start(ast, close_off);
        if (a > head_line && a < close_line && a < b && src[a] != '\n') {
            size_t lead = 0;
            while (a + lead < b && (src[a + lead] == ' ' || src[a + lead] == '\t')) lead++;
            if (a + lead < b && src[a + lead] != '\n')
                emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = a, .skip = 0, .text = "    ", .text_len = 4 });
        }
        /* a one-line block: its body is the line after the header, one level deeper than the header
         * (the blank after the `{` becomes the indent; emit_range wrote the header's line before it) */
        if (p.one_line && emit.shared.tok_end(ast, p.brace) >= a && emit.shared.tok_end(ast, p.brace) < b) {
            size_t cut = emit.shared.tok_end(ast, p.brace);
            char *w = emit.shared.scratch(e, ind_n + 8);
            if (!w) return;
            size_t q = spaces(w, 0, ind_n + 8);
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = cut, .skip = emit.shared.tok_off(ast, p.brace + 1) - cut, .text = w, .text_len = q });
        }

        /* the block's `}`: the label that ends a worker, and the closes of the loop and of the block.
         * One line: the blank before it goes, and the label stands on a line of its own */
        if (close_off >= a && close_off < b) {
            char *w = emit.shared.scratch(e, 3 * ind_n + 64);
            if (!w) return;
            size_t q = 0, at = close_off, skip = 1;
            if (p.one_line) {
                at = emit.shared.tok_end(ast, p.close - 1);
                skip = close_off + 1 - at;
                w[q++] = '\n';
                q = spaces(w, q, ind_n);
            }
            q = spaces(w, q, 8);
            q = LIT(w, q, "keel__end");
            q = put_uint(w, q, M);
            q = LIT(w, q, ": ;\n");
            q = spaces(w, q, ind_n + 4);
            q = LIT(w, q, "}\n");
            q = spaces(w, q, ind_n);
            q = LIT(w, q, "}");
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = skip, .text = w, .text_len = q });
        }
    }
}

size_t parallel_cut(const KAst *ast, size_t a, size_t b) {
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->kind != K_ISLAND_PARALLEL || emit.shared.tok_off(ast, is->anchor) < a || emit.shared.tok_off(ast, is->anchor) >= b) continue;
        const KAstNode *fn = fn_of(ast, is->anchor);
        Par p;
        if (fn && analyze(NULL, ast, is, fn, &p) && p.one_line) return emit.shared.tok_end(ast, p.brace);
    }
    return 0;
}

bool handles_worker_exit(const KAst *ast, const KIsland *is) {
    KEmJump jump;
    return is->kind == K_ISLAND_WORKER_EXIT && word(ast, is->anchor + 1, ";") &&
           parallel_worker_target(ast, is->anchor, &jump);
}

/* `win;` and `fail;` of a worker (rule 8), and `parallel.interrupted(NAME)` (rule 11) */
void edits_worker_exit(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        if (is->kind != K_ISLAND_WORKER_EXIT || is->anchor < fn->body_first || is->anchor >= fn->body_end) continue;
        size_t kw = is->anchor;
        if (!word(ast, kw + 1, ";") || emit.shared.tok_off(ast, kw) < a || emit.shared.tok_off(ast, kw) >= b) continue;
        KEmJump jump;
        if (!parallel_worker_target(ast, kw, &jump)) { e->ok = false; return; }
        KToken name = emit.shared.tok(ast, jump.worker_name);
        bool is_win = word(ast, kw, "win");
        bool brace = word(ast, kw - 1, ")") || word(ast, kw - 1, "else");
        char *w = emit.shared.scratch(e, 400);
        if (!w) return;
        size_t q = 0;
        if (brace) q = LIT(w, q, "{ ");
        if (!is_win) {
            q = LIT(w, q, "atomic_fetch_add_explicit(&");
            q = put(w, q, name.ptr, name.len);
            q = LIT(w, q, ".fails, 1, memory_order_relaxed);");
        } else if (jump.worker_threshold == 0) {
            q = LIT(w, q, "atomic_fetch_add_explicit(&");
            q = put(w, q, name.ptr, name.len);
            q = LIT(w, q, ".wins, 1, memory_order_relaxed);");
        } else {
            q = LIT(w, q, "if (atomic_fetch_add_explicit(&");
            q = put(w, q, name.ptr, name.len);
            q = LIT(w, q, ".wins, 1, memory_order_relaxed) + 1 >= ");
            q = put_uint(w, q, jump.worker_threshold);
            q = LIT(w, q, ") atomic_store_explicit(&");
            q = put(w, q, name.ptr, name.len);
            q = LIT(w, q, ".flag, true, memory_order_relaxed);");
        }
        q = LIT(w, q, " goto keel__end");
        q = put_uint(w, q, jump.ordinal);
        q = LIT(w, q, ";");
        if (brace) q = LIT(w, q, " }");
        emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, kw),
            .skip = emit.shared.tok_end(ast, kw + 1) - emit.shared.tok_off(ast, kw), .text = w, .text_len = q,
            .flow_exit = true, .flow_target = jump.target });
    }
}

/* `parallel.interrupted(NAME)` in a worker: the flag read where it stands. True when the
 * call island `is` was written (uses.k then leaves it alone). */
bool parallel_interrupted(Emit *e, const KIsland *is, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (is->kind != K_ISLAND_CALL) return false;
    const char *t = k_text_at(&ast->island_text, is->text);
    if (is->text_len < 20 || memcmp(t, "parallel.interrupted", 20) != 0) return false;
    Par p;
    size_t M;
    if (!block_of(ast, is->anchor, &p, &M)) return false;
    size_t open = is->anchor;
    while (open < ast->tokens.len && !word(ast, open, "(")) open++;
    if (!ident(ast, open + 1) || !word(ast, open + 2, ")")) return false;
    KToken name = emit.shared.tok(ast, open + 1);
    size_t at = emit.shared.tok_off(ast, is->anchor);
    if (at < a || at >= b) return true;
    char *w = emit.shared.scratch(e, name.len + 64);
    if (!w) return true;
    size_t q = LIT(w, 0, "atomic_load_explicit(&");
    q = put(w, q, name.ptr, name.len);
    q = LIT(w, q, ".flag, memory_order_relaxed)");
    emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_TEXT, .at = at, .skip = emit.shared.tok_end(ast, open + 2) - at, .text = w, .text_len = q });
    return true;
}
