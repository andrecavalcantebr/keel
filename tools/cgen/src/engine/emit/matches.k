/*
   FILE: matches.k
   DESC: The `match` of a tagged label
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/matches.k — the `match` of a tagged label (emit_types.h; codegen design E5:
 * one file per construction; spec §4.9, backend §5.6). Lowered here: the operand is a
 * variable of type `tagged <Set> <T>`, read through the label field (`x->tag`, or `x.tag`
 * for a value); the body is a list of arms, each a label on a line of its own, and the
 * match's `{` and `}` end their lines. The dispatch is a `switch` of jumps; each arm is a
 * block behind its label, every one but the last followed by a jump to the end:
 *
 *   match (st) {            switch (st->tag) {
 *       ST1:                case ag_Cycle_ST1: goto keel__m0_ST1;
 *           ...             ...
 *           break;          default: KEEL_CHECK(0, "tag-out-of-range"); goto keel__m0_end;
 *       ST2:                }
 *           ...             keel__m0_ST1: {
 *   }                           ...  goto keel__m0_end;
 *                           }
 *                           goto keel__m0_end;
 *                           keel__m0_ST2: {  ...  }
 *                           keel__m0_end: ;
 *
 * Consecutive labels stack before one brace. A `break` of the arm is a jump to the end;
 * a `break` inside a loop, `switch` or `match` of the arm belongs to that construct and
 * stays. An arm whose instruction shares the label's line is closed at the end of that
 * line (`A: { r = 1; }`), and its own line is the whole arm; a comment after the instruction
 * is left out. Labels stacked on one line (`A: B:`) take one brace. A match whose `{` and `}`
 * share the line of its arms (`match (s) { A: r = 1; B: r = 2; }`) gets the dispatch, then
 * the arms on one output line, each closed before the next label.
 * The edits are text on the lines of the source: the `match` line becomes the dispatch
 * (several output lines, mapped on from the line), a label line becomes the close of the
 * previous arm and its own label (EDIT_LINES, so that the label gets its own `#line`),
 * and the closing `}` becomes the last arm's `}` and the end label.
 *
 * Refused (handles_match answers false, and the module is refused with
 * implementation-limit): an operand that is not a variable of a `tagged` type declared in
 * the function, or a field `x->f` / `x.f` whose struct and field this module does not
 * declare as `tagged <Set> <T>` (a struct of this module or of an import); a label whose
 * instruction goes on to the next line; labels sharing a line with other text, unless
 * stacked or on a one-line match; a one-line match whose operand is a column. */
module emit.matches;
import emit.common;
import emit.defer_scope;
import emit.extents;
import emit.mangle;
import emit.shared;
import_c <string.h>;
import_c "engine/names.h";
import_c "engine/symtab.h";
import_c "engine/emit/emit_types.h";

#define NO_TOKEN ((size_t)-1)
#define MAX_LABELS 32

typedef struct {
    size_t kw, open, close;         /* `match`, the match's `{` and `}` */
    size_t operand;                 /* the variable's token, or the first of a column access */
    size_t rp;                      /* the `)` after the operand */
    bool column;                    /* the operand is `P->col[i]` of an extent: its text stays, lowered by extents.k */
    bool ptr;                       /* declared with a `*` */
    char set[NAME_CAP];             /* the mangled set: `ag_Cycle` */
    size_t set_len;
    char disc[NAME_CAP];            /* what `switch` reads: `st->tag`, `s`, `keel_corot_tag(r)` */
    size_t disc_len;
    bool field;                     /* the operand is `x->f` or `x.f`: the field of a struct of this module or of an imported one */
    bool oneline;                   /* the match's `{` and `}` are on one line, with its arms */
    size_t label[MAX_LABELS], colon[MAX_LABELS];
    bool inl[MAX_LABELS];           /* the group's last label is followed by its instruction on the same line */
    size_t n;
} Match;

/* the walk of break_owner: the open braces of the arm, the constructs among them */
#define BLOCK_CAP 32
#define BREAK_OWN 0
#define BREAK_ARM 1
#define BREAK_DEEP 2

priv bool word(const KAst *ast, size_t i, const char *s) {
    return i < ast->tokens.len && emit.shared.text_is(emit.shared.tok(ast, i), s);
}

priv bool ident(const KAst *ast, size_t i) {
    return i < ast->tokens.len && token_is_ident(emit.shared.tok(ast, i));
}

/* the start of the source line holding `off` */
priv size_t line_start(const KAst *ast, size_t off) {
    while (off > 0 && ast->source.ptr[off - 1] != '\n') off--;
    return off;
}

/* only blanks between the start of the line and `off` */
priv bool starts_line(const KAst *ast, size_t off) {
    for (size_t p = line_start(ast, off); p < off; p++)
        if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}

/* only blanks from `off` to the end of the line */
priv bool ends_line(const KAst *ast, size_t off) {
    for (size_t p = off; p < ast->source.len && ast->source.ptr[p] != '\n'; p++)
        if (ast->source.ptr[p] != ' ' && ast->source.ptr[p] != '\t') return false;
    return true;
}

/* whether the source bytes [a, b) hold a line break */
priv bool has_newline(const KAst *ast, size_t a, size_t b) {
    for (size_t p = a; p < b && p < ast->source.len; p++)
        if (ast->source.ptr[p] == '\n') return true;
    return false;
}

/* the offset of the '\n' that ends the line holding `off` (the source's end if none) */
priv size_t line_end(const KAst *ast, size_t off) {
    while (off < ast->source.len && ast->source.ptr[off] != '\n') off++;
    return off;
}

/* a word of the keel text, keywords included (`void` is one): a letter or `_` first */
priv bool word_like(const KAst *ast, size_t i) {
    KToken t = emit.shared.tok(ast, i);
    return t.len && ((t.ptr[0] >= 'a' && t.ptr[0] <= 'z') || (t.ptr[0] >= 'A' && t.ptr[0] <= 'Z') || t.ptr[0] == '_');
}

priv bool same_text(KToken a, KToken b) {
    return a.len == b.len && memcmp(a.ptr, b.ptr, a.len) == 0;
}

/* the name token of the declaration of `name` in the function that holds the match at kw: the
 * first earlier use of the name that follows a type or a `*` (`Holder *h`) */
priv bool decl_of(const KAst *ast, size_t kw, KToken name, size_t *out) {
    size_t from = 0;
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *fn = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (fn->kind == K_AST_FUNCTION && kw >= fn->first && kw < fn->end) from = fn->first;
    }
    for (size_t j = from ? from : 1; j < kw; j++) {
        KToken x = emit.shared.tok(ast, j);
        if (x.len != name.len || memcmp(x.ptr, name.ptr, x.len) != 0 || j == 0) continue;
        bool star = word(ast, j - 1, "*");
        /* a type word before the name: an identifier, or a C keyword such as `void` */
        if (!star && !word_like(ast, j - 1)) continue;
        *out = j;
        return true;
    }
    return false;
}

/* The struct type named `name` that the module `own` declares (`typedef struct {...} Name;`), or NULL. */
priv const KAstNode *struct_type(const KAst *own, keel_slice_char name) {
    for (size_t k = 0; k < own->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&own->nodes, k);
        if (n->kind != K_AST_TYPE || n->name_end != n->name_first + 1) continue;
        KToken t = emit.shared.tok(own, n->name_first);
        if (t.len == name.len && memcmp(t.ptr, name.ptr, name.len) == 0) return n;
    }
    return NULL;
}

/* The set a field's `tagged <Set> <T>` names, as the module that declares the struct resolves it:
 * `owner` NULL is this module (its table), else the module of an imported struct (its exported
 * symbols, where the set is declared). */
priv const KSymbol *field_set(const KAst *ast, const KModule *owner, KToken setk) {
    keel_slice_char name = { setk.len, (char *)setk.ptr };
    if (!owner) {
        const KSymbol *s = ast->symbols ? names_resolve(ast->symbols, name) : NULL;
        return s && s->kind == K_SYM_TAGS ? s : NULL;
    }
    for (size_t i = 0; i < owner->symbol_count; i++)
        if (owner->symbols[i].kind == K_SYM_TAGS && k_symtab_same_name(owner->symbols[i].name, name)) return &owner->symbols[i];
    return NULL;
}

/* The field operand `h->state` (or `h.state`), backend §5.6 rule 3: the type of `h` is a struct
 * that this module declares (`struct Holder` or `typedef struct {...} Holder`), or the one an
 * import brings unqualified (`Gate` of `import app.lib.other as other types;`), and its field
 * `state` is `tagged <Set> <T>`, by value or by pointer. The struct is read in the module that
 * declares it, and the set through field_set. What switch reads is the operand as written, with
 * the field's label: `h->state.tag`, or `->tag` for a pointer field. */
priv bool field_operand(const KAst *ast, Match *m) {
    KToken var = emit.shared.tok(ast, m->operand), op = emit.shared.tok(ast, m->kw + 3), fld = emit.shared.tok(ast, m->kw + 4);
    size_t dj;
    if (!decl_of(ast, m->kw, var, &dj) || dj < 2) return false;
    size_t tt = word(ast, dj - 1, "*") ? dj - 2 : dj - 1;
    /* a qualified name (`other.Holder`) is written with its module: refused */
    if (tt == 0 || !word_like(ast, tt) || word(ast, tt - 1, ".")) return false;
    KToken tname = emit.shared.tok(ast, tt);
    const KAst *own = ast;
    const KModule *owner = NULL;
    const KAstNode *n = struct_type(ast, (keel_slice_char){ tname.len, (char *)tname.ptr });
    if (!n) {
        const KSymbol *ts = ast->symbols ? names_resolve(ast->symbols, (keel_slice_char){ tname.len, (char *)tname.ptr }) : NULL;
        if (!ts || ts->kind != K_SYM_TYPE || !ts->origin || !ts->origin->ast || ts->origin->ast == ast) return false;
        own = ts->origin->ast;
        owner = ts->origin;
        n = struct_type(own, ts->name);
        if (!n) return false;
    }
    size_t o = NO_TOKEN, c = NO_TOKEN, depth = 0, s = NO_TOKEN;
    for (size_t j = n->first; j < n->end && o == NO_TOKEN; j++) {
        if (word(own, j, "struct")) s = j;
        if (word(own, j, "{")) o = j;
    }
    if (o == NO_TOKEN || s == NO_TOKEN) return false;
    for (size_t j = o; j < n->end && c == NO_TOKEN; j++) {
        if (word(own, j, "{")) depth++;
        else if (word(own, j, "}") && --depth == 0) c = j;
    }
    if (c == NO_TOKEN) return false;
    /* the fields at the struct's own level: `tagged <Set> <T> [*]name;` */
    depth = 0;
    for (size_t j = o + 1; j < c; j++) {
        if (word(own, j, "{") || word(own, j, "(") || word(own, j, "[")) depth++;
        else if (word(own, j, "}") || word(own, j, ")") || word(own, j, "]")) depth--;
        else if (!depth && word(own, j, "tagged") && (word(own, j - 1, "{") || word(own, j - 1, ";"))) {
            size_t semi = j;
            while (semi < c && !word(own, semi, ";")) semi++;
            if (semi >= c || semi < j + 4 || !same_text(emit.shared.tok(own, semi - 1), fld)) continue;
            size_t name = semi - 1;
            if (!ident(own, j + 1) || !(word_like(own, name - 1) || word(own, name - 1, "*"))) return false;
            const KSymbol *sym = field_set(own, owner, emit.shared.tok(own, j + 1));
            if (!sym) return false;
            m->set_len = names_mangle(sym, (keel_slice_char){ sizeof m->set, m->set });
            if (m->set_len == 0 || m->set_len > sizeof m->set) return false;
            bool fptr = word(own, name - 1, "*");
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

/* Whether the `break` at token `target` of the arm (between open and close) is the arm's own:
 * BREAK_ARM when no loop, `switch`, `foreach` or `match` of the arm encloses it, BREAK_OWN when
 * one does, BREAK_DEEP when the nesting is past BLOCK_CAP. The walk keeps the open braces of
 * the arm, and for each one whether it is a construct's body; a construct without braces
 * (`for (...) r += i;`) owns the statement up to its `;`, an `else` included. */
priv int break_owner(const KAst *ast, size_t open, size_t close, size_t target) {
    bool owned[BLOCK_CAP];
    size_t nb = 0, paren = 0;
    int hdr = 0;                    /* 1: a construct's header is open; 2: its body starts next */
    size_t hdr_paren = 0;
    bool unb = false;               /* inside an unbraced body */
    size_t unb_depth = 0, unb_paren = 0;
    for (size_t j = open + 1; j < close; j++) {
        if (j == target) {
            if (hdr == 2 || unb) return BREAK_OWN;
            for (size_t b = 0; b < nb; b++)
                if (owned[b]) return BREAK_OWN;
            return BREAK_ARM;
        }
        if (hdr == 1) {
            if (word(ast, j, "(")) paren++;
            else if (word(ast, j, ")") && --paren == hdr_paren) hdr = 2;
            continue;
        }
        if (hdr == 2) {
            hdr = 0;
            if (word(ast, j, "{")) {
                if (nb == BLOCK_CAP) return BREAK_DEEP;
                owned[nb++] = true;
                continue;
            }
            unb = true;                 /* the body is one statement */
            unb_depth = nb;
            unb_paren = paren;
        }
        if (word(ast, j, "for") || word(ast, j, "while") || word(ast, j, "switch") ||
            word(ast, j, "foreach") || word(ast, j, "match") || word(ast, j, "do")) {
            if (word(ast, j + 1, "(")) {
                hdr = 1;
                hdr_paren = paren;
            } else {
                hdr = 2;
            }
            continue;
        }
        if (word(ast, j, "{")) {
            if (nb == BLOCK_CAP) return BREAK_DEEP;
            owned[nb++] = false;
        } else if (word(ast, j, "}")) {
            if (nb == 0) return BREAK_DEEP;
            nb--;
            if (unb && nb == unb_depth && !word(ast, j + 1, "else")) unb = false;
        } else if (word(ast, j, "(")) {
            paren++;
        } else if (word(ast, j, ")")) {
            if (paren == 0) return BREAK_DEEP;
            paren--;
        } else if (word(ast, j, ";") && unb && nb == unb_depth && paren == unb_paren && !word(ast, j + 1, "else")) {
            unb = false;
        }
    }
    return BREAK_DEEP;
}

/* The set the labels come from and what `switch` reads (backend §5.6, rule 3), by the type in
 * the island, `st (tagged Cycle void): ST1 ST2`:
 *   - `tagged <Set> <T>`: the label field, `x.tag` or `x->tag`;
 *   - a type that is itself a set (`corot.Status`): the value, `x` or `*x`;
 *   - a type whose module declares `tag` (`corot`): the call of the verb, `keel_corot_tag(x)`,
 *     its set the one `tag` returns. */
priv bool resolve_operand(const KAst *ast, const KIsland *is, Match *m, KToken name) {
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
    if (!ast->symbols || !emit.common.type_symbol(ast, t + ts, te - ts, &sym, &sym_len)) return false;
    /* the written name (`corot.Status`) may be a set the table knows only by its qualified name */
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
            if (fn->kind != K_AST_FUNCTION || fn->name_first >= fn->name_end || !emit.shared.text_is(emit.shared.tok(own, fn->name_first), "tag")) continue;
            /* the return type: the word before the name; the parameter: by pointer or by value */
            size_t r = fn->first;
            while (r < fn->name_first && (emit.shared.is_visibility(emit.shared.tok(own, r)) || emit.shared.text_is(emit.shared.tok(own, r), "inline"))) r++;
            if (r + 1 != fn->name_first) return false;
            KToken ret = emit.shared.tok(own, r);
            bool vptr = false;
            for (size_t j = fn->name_first + 1; j < fn->body_first && !emit.shared.text_is(emit.shared.tok(own, j), ")"); j++)
                if (emit.shared.text_is(emit.shared.tok(own, j), "*")) vptr = true;
            size_t sl = emit.mangle.decl(s->origin->name, (keel_slice_char){ ret.len, (char *)ret.ptr }, true, (keel_slice_char){ sizeof m->set, m->set });
            if (sl == 0 || sl > sizeof m->set) return false;
            m->set_len = sl;
            char verb[NAME_CAP];
            size_t vl = emit.mangle.decl(s->origin->name, (keel_slice_char){ 3, (char *)"tag" }, false, (keel_slice_char){ sizeof verb, verb });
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

priv bool analyze(const KAst *ast, const KIsland *is, Match *m) {
    if (is->kind != K_ISLAND_MATCH) return false;
    m->kw = is->anchor;
    if (!word(ast, m->kw, "match") || !word(ast, m->kw + 1, "(")) return false;
    m->operand = m->kw + 2;
    m->column = false;
    m->field = false;
    if (ident(ast, m->kw + 2) && word(ast, m->kw + 3, ")")) {
        m->rp = m->kw + 3;
    } else if (ident(ast, m->kw + 2) && (word(ast, m->kw + 3, "->") || word(ast, m->kw + 3, ".")) &&
               ident(ast, m->kw + 4) && word(ast, m->kw + 5, ")")) {
        m->rp = m->kw + 5;
        m->field = true;
    } else {
        /* a column of an extent holding a set (backend §5.6, rule 3) */
        size_t depth = 0, j = m->kw + 1;
        for (; j < ast->tokens.len; j++) {
            if (word(ast, j, "(")) depth++;
            else if (word(ast, j, ")") && --depth == 0) break;
        }
        if (j >= ast->tokens.len) return false;
        m->rp = j;
        for (size_t k = 0; k < ast->islands.len && !m->column; k++) {
            const KIsland *c = keel_buffer_KIsland_ptr(&ast->islands, k);
            size_t close;
            if (c->kind != K_ISLAND_COLUMN || c->anchor != m->operand) continue;
            if (!emit.extents.column_set(ast, c, m->set, sizeof m->set, &m->set_len, &close) || close + 1 != m->rp) return false;
            m->column = true;
        }
        if (!m->column) return false;
    }
    if (!word(ast, m->rp + 1, "{")) return false;
    m->open = m->rp + 1;
    m->close = emit.defer_scope.block_close(ast, m->open);
    if (m->close == NO_TOKEN) return false;
    /* the whole match on one line (`match (s) { A: r = 1; B: r = 2; }`), its arms on that line too */
    m->oneline = !has_newline(ast, emit.shared.tok_off(ast, m->open), emit.shared.tok_off(ast, m->close));
    if (m->oneline) {
        if (m->column || !ends_line(ast, emit.shared.tok_end(ast, m->close))) return false;
    } else if (!ends_line(ast, emit.shared.tok_end(ast, m->open)) || !starts_line(ast, emit.shared.tok_off(ast, m->close)) ||
               !ends_line(ast, emit.shared.tok_end(ast, m->close))) {
        return false;
    }

    /* declared with a `*` or not: the first earlier use of the name that follows a type */
    KToken name = emit.shared.tok(ast, m->operand);
    if (m->column) goto labels;
    if (m->field) {
        if (!field_operand(ast, m)) return false;
        goto labels;
    }
    size_t dj;
    if (!decl_of(ast, m->kw, name, &dj)) return false;
    m->ptr = word(ast, dj - 1, "*");
    if (!resolve_operand(ast, is, m, name)) return false;

labels:
    /* the labels of the arms, at depth 1 of the match's braces */
    m->n = 0;
    size_t depth = 0;
    for (size_t j = m->open + 1; j < m->close; j++) {
        if (word(ast, j, "{") || word(ast, j, "(") || word(ast, j, "[")) depth++;
        else if (word(ast, j, "}") || word(ast, j, ")") || word(ast, j, "]")) depth--;
        else if (!depth && ident(ast, j) && word(ast, j + 1, ":") &&
                 (word(ast, j - 1, "{") || word(ast, j - 1, ";") || word(ast, j - 1, "}") || word(ast, j - 1, ":"))) {
            if (m->n == MAX_LABELS) return false;
            /* a label has its line to itself, or it follows the previous label's colon on that line
             * (`A: B:`), or the whole match is on one line */
            size_t off = emit.shared.tok_off(ast, j);
            bool stacked = m->n > 0 && j == m->colon[m->n - 1] + 1 &&
                           !has_newline(ast, emit.shared.tok_end(ast, m->colon[m->n - 1]), off);
            if (!m->oneline && !stacked && !starts_line(ast, off)) return false;
            m->label[m->n] = j;
            m->colon[m->n++] = j + 1;
        }
    }
    if (m->n == 0) return false;

    /* the group's last label (the next one is not stacked on it) is followed by its instruction
     * on the same line when it has one: that instruction is the whole arm (backend §5.6, rule 12).
     * Its last token is the `;` or `}` before the next group's label, or the match's `}`, and on
     * a multi-line match that token is on the label's line. A comment after it is left out. */
    for (size_t i = 0; i < m->n; i++) {
        bool stacked_after = i + 1 < m->n && m->label[i + 1] == m->colon[i] + 1;
        m->inl[i] = !stacked_after && !ends_line(ast, emit.shared.tok_end(ast, m->colon[i]));
    }
    for (size_t i = 0; i < m->n; i++) {
        if (!m->inl[i]) continue;
        size_t lim = i + 1 < m->n ? m->label[i + 1] : m->close;
        if (lim <= m->colon[i] + 1) return false;                  /* no instruction after the label */
        size_t last = lim - 1;
        if (!m->oneline && emit.shared.tok_off(ast, last) >= line_end(ast, emit.shared.tok_end(ast, m->colon[i]))) return false;
        if (!word(ast, last, ";") && !word(ast, last, "}")) return false;
    }

    /* a `break` of the arm is a jump to the end, unless a construct of the arm owns it */
    for (size_t j = m->open + 1; j < m->close; j++)
        if (word(ast, j, "break") && break_owner(ast, m->open, m->close, j) == BREAK_DEEP) return false;
    return true;
}

int match_break_owner(const KAst *ast, const KAstNode *fn, size_t token, size_t *open) {
    size_t best = 0;
    int owner = 0;
    for (size_t k = 0; k < ast->islands.len; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        Match m;
        if (is->kind != K_ISLAND_MATCH || is->anchor < fn->body_first || is->anchor >= fn->body_end ||
            !analyze(ast, is, &m) || token <= m.open || token >= m.close || m.open < best) continue;
        best = m.open;
        *open = m.open;
        int b = break_owner(ast, m.open, m.close, token);
        owner = b == BREAK_ARM ? 1 : b == BREAK_OWN ? 2 : -1;
    }
    return owner;
}

bool handles_match(const KAst *ast, const KIsland *is) {
    Match m;
    return is->kind == K_ISLAND_MATCH && analyze(ast, is, &m);
}

priv size_t put(char *w, size_t q, const char *s, size_t n) {
    memcpy(w + q, s, n);
    return q + n;
}

priv size_t put_uint(char *w, size_t q, size_t v) {
    char rev[24];
    size_t d = 0;
    do { rev[d++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (d) w[q++] = rev[--d];
    return q;
}

/* The exit a `break`, `continue`, `goto` or `return` takes at token (backend §5.5): the block it
 * leaves, or the match arm. Moved from defer_scope.k (L7): defer_scope no longer calls the match
 * analysis, which breaks the cycle defer_scope <-> matches. */

KEmJump jump_target(const KAst *ast, const KAstNode *fn, size_t token) {
    KEmJump out = { .kind = K_EM_JUMP_INVALID, .target = NO_TOKEN };
    if (!fn) return out;
    if (word(ast, token, "return")) {
        out.kind = K_EM_JUMP_BLOCK;
        out.target = fn->body_first - 1;
    } else if (word(ast, token, "goto")) {
        out.target = emit.defer_scope.goto_target(ast, fn, token);
        if (out.target != NO_TOKEN) out.kind = K_EM_JUMP_BLOCK;
    } else if (word(ast, token, "break")) {
        size_t open = NO_TOKEN;
        int owner = match_break_owner(ast, fn, token, &open);
        if (owner == 1) return (KEmJump){ .kind = K_EM_JUMP_MATCH, .target = open };
        out.target = emit.defer_scope.exit_target(ast, fn, token, true);
        if (out.target != NO_TOKEN) out.kind = K_EM_JUMP_BLOCK;
        else if (owner == 2) out.kind = K_EM_JUMP_LOCAL;
    } else if (word(ast, token, "continue")) {
        out.target = emit.defer_scope.exit_target(ast, fn, token, false);
        if (out.target != NO_TOKEN) out.kind = K_EM_JUMP_BLOCK;
    }
    return out;
}


void edits_match(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    const char *src = ast->source.ptr;
    size_t ordinal = 0;
    for (size_t k = 0; k < ast->islands.len && e->ok; k++) {
        const KIsland *is = keel_buffer_KIsland_ptr(&ast->islands, k);
        Match m;
        if (is->kind != K_ISLAND_MATCH || is->anchor < fn->first || is->anchor >= fn->end || !analyze(ast, is, &m)) continue;
        size_t N = ordinal++;
        size_t kw_off = emit.shared.tok_off(ast, m.kw), close_off = emit.shared.tok_off(ast, m.close);
        if (close_off < a && kw_off < a && !(m.close >= fn->first)) continue;
        /* the indentation of the match */
        size_t ind0 = line_start(ast, kw_off), ind_n = kw_off - ind0;
        const char *ind = src + ind0;
        char id[16];
        size_t idn = put_uint(id, 0, N);

        /* labels of the arm groups: [first, last] indices into m.label */
        size_t ln_of_a = emit.shared.line_at(e, a);

        /* the dispatch, in place of `match (x) {` */
        if (kw_off >= a && kw_off < b) {
            size_t width = 8;                                       /* `default:` */
            for (size_t i = 0; i < m.n; i++) {
                size_t w = 5 + m.set_len + 1 + emit.shared.tok(ast, m.label[i]).len + 1;
                if (w > width) width = w;
            }
            size_t need = 64 + m.n * (ind_n + width + 64 + 2 * (m.set_len + 16)) + 3 * ind_n + 128;
            char *w = emit.shared.scratch(e, need);
            if (!w) return;
            size_t q = 0;
            q = put(w, q, "switch (", sizeof "switch (" - 1);
            if (!m.column) q = put(w, q, m.disc, m.disc_len);
            q = put(w, q, ") {", 3);
            for (size_t i = 0; i < m.n; i++) {
                KToken tag = emit.shared.tok(ast, m.label[i]);
                q = put(w, q, "\n", sizeof "\n" - 1);
                q = put(w, q, ind, ind_n);
                q = put(w, q, "case ", sizeof "case " - 1);
                q = put(w, q, m.set, m.set_len);
                q = put(w, q, "_", sizeof "_" - 1);
                q = put(w, q, tag.ptr, tag.len);
                q = put(w, q, ":", sizeof ":" - 1);
                size_t used = 5 + m.set_len + 1 + tag.len + 1;
                for (size_t sp = used; sp < width + 1; sp++) w[q++] = ' ';
                q = put(w, q, "goto keel__m", sizeof "goto keel__m" - 1);
                q = put(w, q, id, idn);
                q = put(w, q, "_", sizeof "_" - 1);
                q = put(w, q, tag.ptr, tag.len);
                q = put(w, q, ";", sizeof ";" - 1);
            }
            q = put(w, q, "\n", sizeof "\n" - 1);
            q = put(w, q, ind, ind_n);
            q = put(w, q, "default:", sizeof "default:" - 1);
            for (size_t sp = 8; sp < width + 1; sp++) w[q++] = ' ';
            q = put(w, q, "KEEL_CHECK(0, \"tag-out-of-range\"); goto keel__m", sizeof "KEEL_CHECK(0, \"tag-out-of-range\"); goto keel__m" - 1);
            q = put(w, q, id, idn);
            q = put(w, q, "_end;\n", sizeof "_end;\n" - 1);
            q = put(w, q, ind, ind_n);
            q = put(w, q, "}", sizeof "}" - 1);
            if (m.column) {
                /* the operand stays where it is, for extents.k to lower: only `match (` and `) {` change */
                emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = kw_off, .skip = emit.shared.tok_end(ast, m.kw + 1) - kw_off,
                    .text = w, .text_len = sizeof "switch (" - 1 });
                emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_off(ast, m.rp), .skip = emit.shared.tok_end(ast, m.open) - emit.shared.tok_off(ast, m.rp),
                    .text = w + sizeof "switch (" - 1, .text_len = q - (sizeof "switch (" - 1) });
            } else if (m.oneline) {
                /* the first arm's label starts the arms' line, which follows the dispatch: the match's
                 * `{` and that label (`A:`) are replaced at once, and the arms go on from there */
                KToken tag = emit.shared.tok(ast, m.label[0]);
                q = put(w, q, "\n", 1);
                q = put(w, q, ind, ind_n);
                q = put(w, q, "keel__m", sizeof "keel__m" - 1);
                q = put(w, q, id, idn);
                q = put(w, q, "_", 1);
                q = put(w, q, tag.ptr, tag.len);
                q = m.n > 1 && m.label[1] == m.colon[0] + 1 ? put(w, q, ":", 1) : put(w, q, ": {", 3);
                emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = kw_off, .skip = emit.shared.tok_end(ast, m.colon[0]) - kw_off,
                    .text = w, .text_len = q });
            } else {
                emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = kw_off, .skip = emit.shared.tok_end(ast, m.open) - kw_off,
                    .text = w, .text_len = q });
            }
        }

        /* the arms are one level out: the body loses what the label has over the `match` */
        size_t lab0 = line_start(ast, emit.shared.tok_off(ast, m.label[0]));
        size_t delta = 0;
        while (lab0 + delta < ast->source.len && src[lab0 + delta] == ' ') delta++;
        delta = delta > ind_n ? delta - ind_n : 0;
        if (delta && a > lab0 && a < close_off && ast->source.ptr[a] != '\n') {
            bool label_line = false;
            for (size_t i = 0; i < m.n; i++) label_line = label_line || line_start(ast, emit.shared.tok_off(ast, m.label[i])) == a;
            size_t lead = 0;
            while (a + lead < b && src[a + lead] == ' ') lead++;
            if (a == line_start(ast, close_off)) label_line = true;
            if (!label_line && lead >= delta && a + lead < b && src[a + lead] != '\n')
                emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_DROP, .at = a, .skip = delta });
        }

        /* the labels: an arm's label at the start of its line, or on the line of the previous label */
        for (size_t i = 0; i < m.n; i++) {
            size_t first_off = emit.shared.tok_off(ast, m.label[i]);
            if (first_off < a || first_off >= b) continue;
            if (m.oneline && i == 0) continue;                          /* written with the dispatch */
            bool stacked_after = i + 1 < m.n && m.label[i + 1] == m.colon[i] + 1;   /* the next label follows at once */
            bool starts_group = i == 0 || m.label[i] != m.colon[i - 1] + 1;
            KToken tag = emit.shared.tok(ast, m.label[i]);
            size_t to = emit.shared.tok_end(ast, m.colon[i]);
            char *w = emit.shared.scratch(e, 3 * ind_n + 2 * tag.len + 128);
            if (!w) return;
            size_t q = 0;
            if (!starts_line(ast, first_off)) {
                /* on the line of the previous label: a stacked one (`A: B:`) takes the blank before it;
                 * on a one-line match, a new group also closes the previous arm (`} goto keel__m0_end;`) */
                size_t from = starts_group ? first_off : emit.shared.tok_end(ast, m.colon[i - 1]);
                if (starts_group) {
                    q = put(w, q, "} goto keel__m", sizeof "} goto keel__m" - 1);
                    q = put(w, q, id, idn);
                    q = put(w, q, "_end; ", sizeof "_end; " - 1);
                } else {
                    q = put(w, q, " ", 1);
                }
                q = put(w, q, "keel__m", sizeof "keel__m" - 1);
                q = put(w, q, id, idn);
                q = put(w, q, "_", sizeof "_" - 1);
                q = put(w, q, tag.ptr, tag.len);
                q = stacked_after ? put(w, q, ":", 1) : put(w, q, ": {", 3);
                emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = from, .skip = to - from, .text = w, .text_len = q });
            } else {
                size_t from = line_start(ast, first_off);
                if (starts_group && i > 0 && m.inl[i - 1]) {
                    /* the previous arm closed on its own line: only its jump to the end comes here */
                    q = put(w, q, "L", sizeof "L" - 1);
                    q = put_uint(w, q, ln_of_a);
                    q = put(w, q, "|", sizeof "|" - 1);
                    q = put(w, q, ind, ind_n);
                    q = put(w, q, "goto keel__m", sizeof "goto keel__m" - 1);
                    q = put(w, q, id, idn);
                    q = put(w, q, "_end;\nT|", sizeof "_end;\nT|" - 1);
                } else if (starts_group && i > 0) {
                    /* the close of the previous arm, as lines of their own; the label then gets its `#line` */
                    q = put(w, q, "L", sizeof "L" - 1);
                    q = put_uint(w, q, ln_of_a);
                    q = put(w, q, "|", sizeof "|" - 1);
                    q = put(w, q, ind, ind_n);
                    q = put(w, q, "}\nL", sizeof "}\nL" - 1);
                    q = put_uint(w, q, ln_of_a + 1);
                    q = put(w, q, "|", sizeof "|" - 1);
                    q = put(w, q, ind, ind_n);
                    q = put(w, q, "goto keel__m", sizeof "goto keel__m" - 1);
                    q = put(w, q, id, idn);
                    q = put(w, q, "_end;\nT|", sizeof "_end;\nT|" - 1);
                }
                q = put(w, q, ind, ind_n);
                q = put(w, q, "keel__m", sizeof "keel__m" - 1);
                q = put(w, q, id, idn);
                q = put(w, q, "_", sizeof "_" - 1);
                q = put(w, q, tag.ptr, tag.len);
                q = stacked_after ? put(w, q, ":", 1) : put(w, q, ": {", 3);
                if (starts_group && i > 0)
                    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_LINES, .at = from, .skip = to - from, .text = w, .text_len = q });
                else
                    emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = from, .skip = to - from, .text = w, .text_len = q });
            }
            /* a multi-line arm whose instruction shares the group's last label's line closes at the
             * end of that instruction; a comment after it is dropped by comment_edits (one-line: the next
             * label or the match's `}` closes it) */
            if (!m.oneline && m.inl[i]) {
                size_t lim = i + 1 < m.n ? m.label[i + 1] : m.close;
                emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = emit.shared.tok_end(ast, lim - 1), .skip = 0, .text = " }", .text_len = 2 });
            }
        }

        /* the arm's `break` is the jump to the end, unless a construct of the arm owns it */
        for (size_t j = m.open + 1; j < m.close; j++) {
            if (!word(ast, j, "break")) continue;
            size_t off = emit.shared.tok_off(ast, j);
            if (off < a || off >= b) continue;
            KEmJump jump = jump_target(ast, fn, j);
            if (jump.kind != K_EM_JUMP_MATCH || jump.target != m.open) continue;
            char *w = emit.shared.scratch(e, 32);
            if (!w) return;
            size_t q = put(w, 0, "goto keel__m", sizeof "goto keel__m" - 1);
            q = put(w, q, id, idn);
            q = put(w, q, "_end", sizeof "_end" - 1);
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = off, .skip = 5, .text = w, .text_len = q,
                .flow_exit = true, .flow_target = jump.target });
        }

        /* the closing `}`: the last arm's, and the end label */
        if (close_off >= a && close_off < b) {
            char *w = emit.shared.scratch(e, 2 * ind_n + 48);
            if (!w) return;
            size_t q = 0;
            if (m.oneline) {
                /* the last arm closes here, on the line of the arms */
                q = put(w, q, "} ", 2);
            } else if (!m.inl[m.n - 1]) {
                /* the last arm closed on its own line already: only the end label is left */
                q = put(w, q, "}\n", sizeof "}\n" - 1);
                q = put(w, q, ind, ind_n);
            }
            q = put(w, q, "keel__m", sizeof "keel__m" - 1);
            q = put(w, q, id, idn);
            q = put(w, q, "_end: ;", sizeof "_end: ;" - 1);
            emit.shared.push_in_line(e, ed, cnt, a, b, (Edit){ .kind = EDIT_TEXT, .at = close_off, .skip = 1, .text = w, .text_len = q });
        }
    }
}
