/* Pass 3, the container types, the names and the declarations of the file: the pool of `KType`, and the declarations read before the islands are printed. Split from parser_islands.c by T3; the code is unchanged. */

#include "engine/parser/parser_islands_internal.h"

/* ---- container types ---------------------------------------------------- */

KType *isl_kt(Ctx *c, int t) { return &c->types[t]; }

/* the symbol of a type in the pool; empty for one that could not be made */
const char *isl_kt_symbol(const Ctx *c, int t) { return t >= 0 ? c->types[t].symbol : ""; }

int isl_kt_new(Ctx *c) {
    if (c->type_count == K_TYPES_MAX) return -1;
    c->types[c->type_count] = (KType){ .elem = -1 };
    return c->type_count++;
}

static int kt_copy(Ctx *c, int t) {
    if (t < 0) return -1;
    int n = isl_kt_new(c);
    if (n >= 0) c->types[n] = c->types[t];
    return n;
}

void isl_kt_set_symbol(KType *k, const char *s, size_t n) {
    if (n < K_SYMBOL_MAX) { memcpy(k->symbol, s, n); k->symbol[n] = 0; }
}

/* A primitive argument may come from a synthetic specifier. Keep its spelling
 * inside the type so ordinary copies into closure seeds retain it. */
static void kt_own_spell(KType *type) {
    if (!type->spell.len || type->spell.len > sizeof type->qspell) return;
    memcpy(type->qspell, type->spell.ptr, type->spell.len);
    type->spell.ptr = NULL;
}

/* the module's own AST; the file being read has no KModule yet */
const KAst *isl_ast_of(const Ctx *c, const KModule *m) { return m && m->ast ? m->ast : c->ast; }

/* the module whose retained tree is `home`, through the file's table */
static const KModule *ast_module(const Ctx *c, const KAst *home) {
    for (size_t i = 0; i < c->ast->symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(c->ast->symbols, i);
        if (s->kind == K_SYM_MODULE && s->origin && s->origin->ast == home) return s->origin;
    }
    return NULL;
}

/* the C symbol of a modifier's instance: the modifier's name and its arguments' */
static void kt_compose(Ctx *c, int t, const KSymbol *modifier) {
    KType *k = isl_kt(c, t);
    char buf[K_SYMBOL_MAX];
    size_t n = k_mangle_symbol(modifier, (keel_slice_char){ sizeof buf, buf });
    if (n > sizeof buf) return;
    for (int i = 0; i < k->argc; i++) {
        const char *s = isl_kt_symbol(c, k->arg[i]);
        size_t len = strlen(s);
        if (!len || n + 1 + len >= sizeof buf) return;
        buf[n++] = '_';
        memcpy(buf + n, s, len);
        n += len;
    }
    isl_kt_set_symbol(k, buf, n);
}

/* A type written in `symbols`' scope. */
/* A target written as a `typedef` of an instance (`typedef buffer u8 text;`, then `text t = buffer.of(...)`)
 * is that instance: the table keeps the aliased specifier (spec §4.2, `known-type`). The instance stays the
 * original one (`keel_buffer_u8`); the alias only names it. */
static bool target_is_instance(const KAst *a, const KSpecifier *spec) {
    if (spec->kind == K_SPEC_MODIFIER) return true;
    if (spec->kind != K_SPEC_NAMED_TYPE) return false;
    const KSymbol *s = k_symbol_resolve(a->symbols, spec->type_name);
    return s && s->kind == K_SYM_TYPE && s->alias.len;
}

static int isl_kt_from_text_depth(Ctx *c, const KSymbolTable *symbols, keel_slice_char text, int depth) {
    int t = isl_kt_new(c);
    if (t < 0) return -1;
    char sym[K_SYMBOL_MAX];
    size_t n = k_spec_symbol(text, symbols, sym, sizeof sym);
    if (n != SIZE_MAX) isl_kt_set_symbol(isl_kt(c, t), sym, n);
    isl_kt(c, t)->spell = text;
    KLexer lexer;
    TKPpKind pp;
    KToken first = isl_enter_text(text, &lexer, &pp);
    while (first.len && (k_token_spelled(first, "const") || k_token_spelled(first, "volatile") ||
                         k_token_spelled(first, "_Atomic")))
        first = k_lexer_next(&lexer, &pp);
    KSpecifier spec;
    KToken next = {0};
    /* `unsigned char` is the keel type `u8` (spec §4.2, rule 3): C writes it as the symbol says, not as written */
    if (n != SIZE_MAX && first.len) {
        KLexer peek = lexer;
        TKPpKind peek_pp = pp;
        KToken after = k_lexer_next(&peek, &peek_pp);
        if (k_c_arith_word(first) || (k_token_is_c_word_named(first, "char") && k_c_arith_word(after)))
            isl_kt(c, t)->spell = (keel_slice_char){0};
        /* a `struct` the module declares has its tag renamed (`struct recs_Person`): the instance spells it by its symbol */
        const char *kw = k_token_is_c_word_named(first, "struct") ? "struct" : k_token_is_c_word_named(first, "union") ? "union"
                       : k_token_is_c_word_named(first, "enum") ? "enum" : NULL;
        if (kw) { isl_kt(c, t)->spell = (keel_slice_char){0}; isl_kt(c, t)->tag = kw; }
    }
    if (!first.len || !k_token_is_ident(first) ||
        !k_scan_known_type(&lexer, first, symbols, &spec, &next, &pp) || spec.kind == K_SPEC_NONE) {
        isl_kt(c, t)->kind = n != SIZE_MAX ? KT_PRIM : KT_NONE;       /* `char`, `struct S`, ... */
        if (n != SIZE_MAX) kt_own_spell(isl_kt(c, t));
        return t;
    }
    if (spec.kind == K_SPEC_NAMED_TYPE) {
        const KSymbol *s = k_symbol_resolve(symbols, spec.type_name);
        /* `typedef buffer u8 text;`: the name stands for that instance, written in the module that declares it.
         * A typedef is transparent all the way down (`typedef slice.cursor cursor;` over `pub typedef struct
         * {...} cursor;`, neither a modifier): any recognized kind the chase reaches is the real type, not just
         * a modifier instance — only an unresolved link (KT_NONE) falls back to this alias's own named identity. */
        if (s && s->kind == K_SYM_TYPE && s->alias.len && depth < K_SPEC_MAX_DEPTH) {
            const KSymbolTable *home = s->origin && s->origin->ast ? s->origin->ast->symbols : symbols;
            int al = isl_kt_from_text_depth(c, home, s->alias, depth + 1);
            if (al >= 0 && isl_kt(c, al)->kind != KT_NONE) {
                isl_kt(c, al)->via = s;
                if (n != SIZE_MAX) isl_kt_set_symbol(isl_kt(c, al), sym, n);
                return al;
            }
        }
        isl_kt(c, t)->kind = k_primitive_name(spec.type_name) ? KT_PRIM : KT_NAMED;
        if (isl_kt(c, t)->kind == KT_PRIM) kt_own_spell(isl_kt(c, t));
        if (s) { isl_kt(c, t)->module = s->origin; isl_kt(c, t)->name = s->name; }
        return t;
    }
    const KSymbol *m = k_symbol_resolve(symbols, spec.modifier_name);
    isl_kt(c, t)->kind = KT_MODIFIER;
    if (m) { isl_kt(c, t)->module = m->origin; isl_kt(c, t)->name = m->name; }
    for (size_t i = 0; i < spec.arg_count; i++) {
        int arg = isl_kt_from_text_depth(c, symbols, spec.args[i], 0);
        if (isl_kt(c, t)->argc < K_SPEC_MAX_ARGS) isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
    }
    return t;
}

int isl_kt_from_text(Ctx *c, const KSymbolTable *symbols, keel_slice_char text) {
    return isl_kt_from_text_depth(c, symbols, text, 0);
}

static int kt_of_local(Ctx *c, const Local *l) {
    int t;
    if (l->rank > 0) {
        t = isl_kt_new(c);
        if (t < 0) return -1;
        /* the element of the `array` a protocol function reads is the concrete type's
           argument, a C symbol (`keel_routine_slot_ag2_Ag`), not a type written in a module */
        int element = c->proto_mode && c->proto_array ? kt_copy(c, 1)
                    : c->inst_mode ? isl_kt_from_home(c, c->ast, l->element, 0)
                                   : isl_kt_from_text(c, c->ast->symbols, l->element);
        isl_kt(c, t)->kind = KT_ARRAY;
        isl_kt(c, t)->rank = l->rank;
        isl_kt(c, t)->dims = l->dims;
        isl_kt(c, t)->elem = element;
    } else if (l->proto_param) {
        t = c->proto_mode ? kt_copy(c, 0) : isl_kt_new(c);   /* the protocol parameter: the concrete type */
    } else if (l->spec.kind == K_SPEC_NONE) {
        t = isl_kt_new(c);
    } else if (c->proto_mode && !k_symbol_resolve(c->ast->symbols, l->spec.text)) {
        t = kt_copy(c, 0);                            /* the protocol parameter: the concrete type */
    } else if (c->inst_mode) {
        t = isl_kt_from_home(c, c->ast, l->spec.text, 0);
    } else {
        t = isl_kt_from_text(c, c->ast->symbols, l->spec.text);
    }
    if (t >= 0) {
        isl_kt(c, t)->pointers = l->rank > 0 ? 0 : l->pointers;
        isl_kt(c, t)->lvalue = true;
    }
    return t;
}

/* the type parameters of a generic module, in the order of its `module` line */
size_t isl_binders_of(const KAst *home, keel_slice_char out[8]) {
    const KAstNode *m = isl_module_node(home);
    size_t n = 0;
    for (size_t j = m->tags_first; j < m->tags_end; j++) if (isl_ident(home, j) && n < 8) out[n++] = isl_tok(home, j);
    for (size_t j = m->type_first; j < m->type_end; j++) if (isl_ident(home, j) && n < 8) out[n++] = isl_tok(home, j);
    return n;
}

/* The dimensions of a modifier written in a generic module (`mat(C,R)`), seen from
   an instance of it: a `dim` binder of `home` is the instance's value, a number is
   itself. The values are the `_<N>` groups of the instance's symbol that come before
   its type arguments. The symbol of `t` gains them between the modifier and the
   arguments (backend §2.1.1). False when a dimension is neither (an expression, a
   constant): the type then has no symbol, and is no concrete instance. */
static bool kt_apply_dims(Ctx *c, const KAst *home, int inst, int t, const KSymbol *modifier, const KSpecifier *spec) {
    keel_slice_char val[K_SPEC_MAX_DIMS];
    size_t nd = 0;
    const KAstNode *mod = isl_module_node(home);
    for (size_t j = mod->dim_first; j < mod->dim_end; j++) if (isl_ident(home, j)) nd++;
    if (nd > K_SPEC_MAX_DIMS) return false;
    if (inst >= 0 && nd) {
        const KType *it = isl_kt(c, inst);
        size_t end = strlen(it->symbol);
        for (int g = it->argc; g-- > 0; ) {
            size_t al = strlen(isl_kt_symbol(c, it->arg[g]));
            if (end < al + 1) return false;
            end -= al + 1;
        }
        for (size_t d = nd; d-- > 0; ) {
            size_t q = end;
            while (q > 0 && it->symbol[q - 1] >= '0' && it->symbol[q - 1] <= '9') q--;
            if (q == end || q == 0 || it->symbol[q - 1] != '_') return false;
            val[d] = (keel_slice_char){ end - q, (char *)it->symbol + q };
            end = q - 1;
        }
    }
    char buf[K_SYMBOL_MAX];
    size_t n = k_mangle_symbol(modifier, (keel_slice_char){ sizeof buf, buf });
    if (n >= sizeof buf) return false;
    for (size_t i = 0; i < spec->dim_count; i++) {
        keel_slice_char d = spec->dims[i];
        while (d.len && d.ptr[0] == ' ') { d.ptr++; d.len--; }
        while (d.len && d.ptr[d.len - 1] == ' ') d.len--;
        if (!d.len) return false;
        size_t p = 0;
        for (size_t j = mod->dim_first; j < mod->dim_end; j++) {
            if (!isl_ident(home, j)) continue;
            KToken b = isl_tok(home, j);
            if (b.len == d.len && !memcmp(b.ptr, d.ptr, d.len)) { d = val[p]; break; }
            p++;
        }
        for (size_t k = 0; k < d.len; k++) if (d.ptr[k] < '0' || d.ptr[k] > '9') return false;
        while (d.len > 1 && d.ptr[0] == '0') { d.ptr++; d.len--; }
        if (n + 1 + d.len >= sizeof buf) return false;
        buf[n++] = '_';
        memcpy(buf + n, d.ptr, d.len);
        n += d.len;
    }
    KType *k = isl_kt(c, t);
    for (int i = 0; i < k->argc; i++) {
        const char *s = isl_kt_symbol(c, k->arg[i]);
        size_t len = strlen(s);
        if (!len || n + 1 + len >= sizeof buf) return false;
        buf[n++] = '_';
        memcpy(buf + n, s, len);
        n += len;
    }
    isl_kt_set_symbol(k, buf, n);
    return true;
}

/* The instance of `module` for a `parent` receiver whose declared type writes
   the module's own `dim` binders in parens, in some order (`parent mat(C,R) T
   source`, same module or another's): the argument `arg` is a concrete
   instance of `module`, and its dimensions, read in the order the parameter
   writes them, are the binders they stand for. Inverting that correspondence
   gives the self instance's own dimensions, in the module's declared order —
   the one `call_core`'s `recv` must bind to, not `arg` itself (achados 2026-
   11-30, matrix/swapped_source). False when a written dimension is not one
   of the module's own binders, their count does not match its arity, or
   `arg` names no concrete instance. */
static int kt_invert_dims(Ctx *c, const KAst *home, const KModule *module, const KSymbol *modifier,
                           const KType *arg, size_t open, size_t close) {
    const KAstNode *mod = isl_module_node(home);
    keel_slice_char val[K_SPEC_MAX_DIMS];
    size_t nd = 0;
    for (size_t j = mod->dim_first; j < mod->dim_end; j++) if (isl_ident(home, j)) nd++;
    if (!nd || nd > K_SPEC_MAX_DIMS || arg->argc > K_SPEC_MAX_ARGS || !*arg->symbol) return -1;
    size_t end = strlen(arg->symbol);
    for (int g = arg->argc; g-- > 0; ) {
        size_t al = strlen(isl_kt_symbol(c, arg->arg[g]));
        if (end < al + 1) return -1;
        end -= al + 1;
    }
    keel_slice_char aval[K_SPEC_MAX_DIMS];
    for (size_t d = nd; d-- > 0; ) {
        size_t q = end;
        while (q > 0 && arg->symbol[q - 1] >= '0' && arg->symbol[q - 1] <= '9') q--;
        if (q == end || q == 0 || arg->symbol[q - 1] != '_') return -1;
        aval[d] = (keel_slice_char){ end - q, (char *)arg->symbol + q };
        end = q - 1;
    }
    size_t pos = 0;
    for (size_t j = open + 1; j < close; j++) {
        if (isl_punct(home, j, ",")) continue;
        if (pos >= nd || !isl_ident(home, j)) return -1;
        size_t p = 0, found = SIZE_MAX;
        for (size_t k = mod->dim_first; k < mod->dim_end; k++) {
            if (!isl_ident(home, k)) continue;
            if (k_symtab_same_name(isl_tok(home, k), isl_tok(home, j))) { found = p; break; }
            p++;
        }
        if (found == SIZE_MAX) return -1;    /* a fixed number, not a binder: not invertible here */
        val[found] = aval[pos++];
    }
    if (pos != nd) return -1;
    int t = isl_kt_new(c);
    if (t < 0) return -1;
    KType *k = isl_kt(c, t);
    k->kind = KT_MODIFIER;
    k->module = module;
    k->name = modifier->name;
    for (int i = 0; i < arg->argc; i++) k->arg[k->argc++] = kt_copy(c, arg->arg[i]);
    char buf[K_SYMBOL_MAX];
    size_t n = k_mangle_symbol(modifier, (keel_slice_char){ sizeof buf, buf });
    if (n >= sizeof buf) return -1;
    for (size_t d = 0; d < nd; d++) {
        if (n + 1 + val[d].len >= sizeof buf) return -1;
        buf[n++] = '_';
        memcpy(buf + n, val[d].ptr, val[d].len);
        n += val[d].len;
    }
    for (int i = 0; i < k->argc; i++) {
        const char *s = isl_kt_symbol(c, k->arg[i]);
        size_t len = strlen(s);
        if (!len || n + 1 + len >= sizeof buf) return -1;
        buf[n++] = '_';
        memcpy(buf + n, s, len);
        n += len;
    }
    isl_kt_set_symbol(k, buf, n);
    return t;
}

/* Whether `p`'s written type is its base identifier immediately followed by
   `(`: the parens of an explicit, possibly permuted, dimension list (as
   opposed to the bare modifier name). `*open` is the `(` token's index. */
static bool kt_param_dims_paren(const KAst *home, const Param *p, size_t *open) {
    for (size_t j = p->first; j < p->end; j++) {
        if (!isl_ident(home, j) || !k_symtab_same_name(isl_tok(home, j), p->base)) continue;
        if (j + 1 < p->end && isl_punct(home, j + 1, "(")) { *open = j + 1; return true; }
        return false;
    }
    return false;
}

/* The module's own modifier `name`, seen from instance `inst` of it: the same
   dimensions and type arguments, so a bare `index` written in `box` is
   `index` of the instance's arguments and not `box` itself (spec §4.3, a module
   may declare several modifiers). Only the modifier's part of the symbol differs. */
static int kt_sibling(Ctx *c, const KAst *home, int inst, KToken name) {
    int t = kt_copy(c, inst);
    if (t < 0) return -1;
    KType *k = isl_kt(c, t);
    if (inst < 0 || !k->name.len || k_symtab_same_name(k->name, name)) return t;
    const KSymbol *from = k_symbol_resolve(home->symbols, k->name), *to = k_symbol_resolve(home->symbols, name);
    if (!from || !to || from->kind != K_SYM_MODIFIER || to->kind != K_SYM_MODIFIER) return t;
    char old[K_SYMBOL_MAX], now[K_SYMBOL_MAX];
    size_t on = k_mangle_symbol(from, (keel_slice_char){ sizeof old, old });
    size_t nn = k_mangle_symbol(to, (keel_slice_char){ sizeof now, now });
    size_t len = strlen(k->symbol);
    if (on >= sizeof old || nn >= sizeof now || on > len || memcmp(k->symbol, old, on) != 0 || nn + (len - on) >= sizeof k->symbol)
        return t;
    char buf[K_SYMBOL_MAX];
    memcpy(buf, now, nn);
    memcpy(buf + nn, k->symbol + on, len - on);
    isl_kt_set_symbol(k, buf, nn + (len - on));
    k->name = name;
    return t;
}

/* A local typedef keeps its C name when emitted directly. As a type
 * argument it contributes the identity of the type it aliases. */
static int kt_argument_from_home(Ctx *c, const KAst *home, keel_slice_char text, int inst) {
    int arg = isl_kt_from_home(c, home, text, inst);
    if (arg >= 0 && isl_kt(c, arg)->kind == KT_NAMED) {
        const KSymbol *s = k_symbol_resolve(home->symbols, isl_kt(c, arg)->name);
        if (s && s->kind == K_SYM_TYPE && s->alias.len)
            return isl_kt_from_text(c, home->symbols, text);
    }
    return arg;
}

/* A type written in a generic module `home`, seen from an instance of it: the
   type parameters are the instance's arguments, and the module's own modifier,
   or an imported one written without arguments, takes them as they stand. */
static int isl_kt_from_home_inner(Ctx *c, const KAst *home, keel_slice_char text, int inst) {
    KLexer lexer;
    TKPpKind pp;
    KToken first = isl_enter_text(text, &lexer, &pp);
    while (first.len && (k_token_spelled(first, "const") || k_token_spelled(first, "volatile") ||
                         k_token_spelled(first, "_Atomic")))
        first = k_lexer_next(&lexer, &pp);
    if (!first.len) return -1;
    keel_slice_char body = { (size_t)(text.ptr + text.len - first.ptr), first.ptr };
    KToken after = k_lexer_next(&lexer, &pp);
    keel_slice_char binders[8];
    size_t nb = isl_binders_of(home, binders);

    /* `slice.slice`, an imported modifier written qualified and without
       arguments, takes them as they stand, like the bare `slice` (spec §4.3) */
    if (k_token_is_punct(after, ".")) {
        KLexer look;
        KToken rest;
        TKPpKind lpp;
        KToken head = isl_enter_text(body, &look, &lpp);
        keel_slice_char qualified = k_scan_qualified_name(&look, head, &rest, &lpp);
        const KSymbol *s = rest.len ? NULL : k_symbol_resolve(home->symbols, qualified);
        if (s && s->kind == K_SYM_MODIFIER && s->origin) {
            int t = isl_kt_new(c);
            if (t < 0) return -1;
            isl_kt(c, t)->kind = KT_MODIFIER;
            isl_kt(c, t)->module = s->origin;
            isl_kt(c, t)->name = s->name;
            for (int i = 0; i < s->arity - s->dim_arity && i < K_SPEC_MAX_ARGS; i++) {
                int arg = inst >= 0 && i < isl_kt(c, inst)->argc ? kt_copy(c, isl_kt(c, inst)->arg[i]) : -1;
                if (arg < 0) return -1;
                isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
            }
            kt_compose(c, t, s);
            return t;
        }
    }

    if (!after.len) {                                   /* one name */
        for (size_t p = 0; p < nb; p++)
            if (k_symtab_same_name(binders[p], first)) {
                if (inst < 0 || p >= (size_t)isl_kt(c, inst)->argc) return -1;
                return kt_copy(c, isl_kt(c, inst)->arg[p]);
            }
        if (isl_is_modifier(home, first)) return kt_sibling(c, home, inst, first);
        /* the module's own type wins over one `types` injected (spec §4.1):
           `cursor` in keel.buffer is keel.buffer's, not keel.slice's */
        for (size_t i = 0; i < home->nodes.len; i++) {
            const KAstNode *d = isl_node_at(home, i);
            if (d->kind != K_AST_TYPE || !k_symtab_same_name(isl_tok(home, d->name_first), first)) continue;
            int t = isl_kt_new(c);
            if (t < 0) return -1;
            isl_kt(c, t)->kind = KT_NAMED;
            isl_kt(c, t)->name = first;
            for (size_t k = 0; home->symbols && k < home->symbols->len; k++) {
                const KSymbol *q = keel_buffer_KSymbol_ptr(home->symbols, k);
                if (q->kind == K_SYM_TYPE && k_symtab_same_name(q->name, first) && q->origin &&
                    q->origin->ast == home) {
                    char buf[K_SYMBOL_MAX];
                    size_t n = k_mangle_symbol(q, (keel_slice_char){ sizeof buf, buf });
                    if (n < sizeof buf) isl_kt_set_symbol(isl_kt(c, t), buf, n);
                    isl_kt(c, t)->module = q->origin;
                }
            }
            return t;
        }
        const KSymbol *s = k_symbol_resolve(home->symbols, first);
        if (s && s->kind == K_SYM_MODIFIER && s->origin) {
            int t = isl_kt_new(c);
            if (t < 0) return -1;
            isl_kt(c, t)->kind = KT_MODIFIER;
            isl_kt(c, t)->module = s->origin;
            isl_kt(c, t)->name = s->name;
            for (int i = 0; i < s->arity - s->dim_arity && i < K_SPEC_MAX_ARGS; i++) {
                int arg = inst >= 0 && i < isl_kt(c, inst)->argc ? kt_copy(c, isl_kt(c, inst)->arg[i]) : -1;
                if (arg < 0) return -1;
                isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
            }
            kt_compose(c, t, s);
            return t;
        }
        return isl_kt_from_text(c, home->symbols, text);
    }

    KLexer again;
    KSpecifier spec;
    KToken next = {0};
    KToken head = isl_enter_text(body, &again, &pp);
    if (!k_token_is_ident(head) || !k_scan_known_type(&again, head, home->symbols, &spec, &next, &pp) ||
        spec.kind != K_SPEC_MODIFIER) {
        /* `outcome buffer` in keel.buffer: a one-argument modifier over the
           module's own modifier, written bare, which the scanner does not take */
        const KSymbol *m = k_token_is_ident(head) ? k_symbol_resolve(home->symbols, head) : NULL;
        if (m && m->kind == K_SYM_MODIFIER && m->origin && m->arity - m->dim_arity == 1) {
            keel_slice_char rest = { (size_t)(body.ptr + body.len - after.ptr), after.ptr };
            int arg = kt_argument_from_home(c, home, rest, inst);
            int t = arg >= 0 ? isl_kt_new(c) : -1;
            if (t >= 0 && *isl_kt(c, arg)->symbol) {
                isl_kt(c, t)->kind = KT_MODIFIER;
                isl_kt(c, t)->module = m->origin;
                isl_kt(c, t)->name = m->name;
                isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
                kt_compose(c, t, m);
                return t;
            }
        }
        return isl_kt_from_text(c, home->symbols, text);
    }
    const KSymbol *m = k_symbol_resolve(home->symbols, spec.modifier_name);
    if (!m || !m->origin) return -1;
    int t = isl_kt_new(c);
    if (t < 0) return -1;
    isl_kt(c, t)->kind = KT_MODIFIER;
    isl_kt(c, t)->module = m->origin;
    isl_kt(c, t)->name = m->name;
    for (size_t i = 0; i < spec.arg_count; i++) {
        int arg = kt_argument_from_home(c, home, spec.args[i], inst);
        if (arg < 0 || isl_kt(c, t)->argc == K_SPEC_MAX_ARGS) return -1;
        isl_kt(c, t)->arg[isl_kt(c, t)->argc++] = arg;
    }
    kt_compose(c, t, m);
    if (spec.dim_count && !kt_apply_dims(c, home, inst, t, m, &spec)) isl_kt(c, t)->symbol[0] = 0;
    return t;
}

/* isl_kt_from_home_inner strips a leading `const`/`volatile`/`_Atomic` to find
   the binder or modifier underneath (same as scan_known_type always does),
   but — unlike instances.c's type_name, on the direct/literal path — has
   nowhere to put the qualifier back: a generic module's own type parameter
   only becomes a name once the module is instantiated, so a copy of the
   instance's argument is all there is to return. This wrapper puts it back
   on the way out, on every return path at once, including the recursive
   ones (spec.args[i] above, and `rest` for a bare one-argument modifier):
   both call `isl_kt_from_home`, which is this wrapper, not the inner
   function, so qualifiers at any nesting depth are covered alike. */
int isl_kt_from_home(Ctx *c, const KAst *home, keel_slice_char text, int inst) {
    int quals = 0;
    KLexer lexer;
    TKPpKind pp;
    KToken first = isl_enter_text(text, &lexer, &pp);
    for (;;) {
        if (k_token_spelled(first, "const")) quals |= 1;
        else if (k_token_spelled(first, "volatile")) quals |= 2;
        else if (k_token_spelled(first, "_Atomic")) quals |= 4;
        else break;
        first = k_lexer_next(&lexer, &pp);
    }
    /* A qualifier belongs to this wrapper's restoration only when what
       follows is a BARE type-parameter name of `home` — spec §4.4 regra
       12, the same case the direct/literal path (instances.c) already
       covers for a module instantiated from outside. `const slot`,
       `home`'s own modifier named by itself (keel.routine, home ==
       the module that declares `slot`), is a const POINTER to the
       instance already in hand (an ordinary C `const struct *`), not a
       second, separately-mangled instance — restoring the qualifier
       there would invent a type the emitter never built (and the
       mangled name would come from a `kt_copy` of `inst`, whose slot the
       closure/availability checks of parser_islands_closure.c resolve
       and roll back around a scratch instance, so a stale copy could
       also be read back already prefixed; the point is moot once this
       stays off the self-reference entirely). */
    if (quals) {
        KToken after = k_lexer_next(&lexer, &pp);
        if (after.len) quals = 0;
        else {
            keel_slice_char binders[8];
            size_t nb = isl_binders_of(home, binders);
            bool is_binder = false;
            for (size_t p = 0; p < nb; p++) if (k_symtab_same_name(binders[p], first)) { is_binder = true; break; }
            if (!is_binder) quals = 0;
        }
    }
    int t = isl_kt_from_home_inner(c, home, text, inst);
    if (t < 0 || !quals) return t;
    KType *k = isl_kt(c, t);
    char buf[K_SYMBOL_MAX];
    size_t n = 0;
    if (quals & 1) { memcpy(buf + n, "const_", 6); n += 6; }
    if (quals & 2) { memcpy(buf + n, "volatile_", 9); n += 9; }
    if (quals & 4) { memcpy(buf + n, "atomic_", 7); n += 7; }
    size_t slen = strlen(k->symbol);
    /* Idempotent on purpose: `kt_copy(c, inst)` (the bare-modifier-name
       branch above) can return a slot that a prior, since-discarded
       resolution already qualified — the closure checks of
       parser_islands_closure.c resolve-and-roll-back `c->type_count`
       around a scratch instance, which un-counts a slot without clearing
       it, so the next fresh resolve of the same `const slot`-shaped text
       can inherit an already-prefixed symbol instead of the plain one.
       Without this guard the prefix piles up once per stale reuse. */
    if (slen < n || memcmp(k->symbol, buf, n) != 0) {
        if (slen && n + slen < sizeof buf) {
            memcpy(buf + n, k->symbol, slen);
            isl_kt_set_symbol(k, buf, n + slen);
        }
    }
    /* KT_PRIM alone is spelled from `spell`, not `symbol` (line ~842 of
       parser_islands.c): `const_i32` is a mangled identifier, not the C text
       `const i32`. Rebuild it into `qspell`, which — unlike a slice into
       source text — this KType owns for as long as it lives. */
    if (k->kind == KT_PRIM) {
        keel_slice_char base = k->spell.len ? isl_kt_spell(k) : (keel_slice_char){ strlen(k->symbol), k->symbol };
        char qb[K_SYMBOL_MAX];
        size_t qn = 0;
        if (quals & 1) { memcpy(qb + qn, "const ", 6); qn += 6; }
        if (quals & 2) { memcpy(qb + qn, "volatile ", 9); qn += 9; }
        if (quals & 4) { memcpy(qb + qn, "_Atomic ", 8); qn += 8; }
        if (base.len >= qn && memcmp(base.ptr, qb, qn) == 0) return t;
        if (base.len && qn + base.len < sizeof qb) {
            memcpy(qb + qn, base.ptr, base.len);
            qn += base.len;
            memcpy(k->qspell, qb, qn);
            k->spell = (keel_slice_char){ qn, NULL };
        }
    }
    return t;
}

/* the declared return type of `fn`, for an instance `inst` of the module that declares it */
int isl_ret_type(Ctx *c, const KAst *home, const KAstNode *fn, int inst) {
    size_t s = fn->first;
    while (s < fn->name_first && (isl_word(home, s, "pub") || isl_word(home, s, "priv") || isl_word(home, s, "inline") ||
                                  isl_word(home, s, "static") || isl_word(home, s, "extern") ||
                                  k_token_role(isl_tok(home, s)) == K_ROLE_CHILD))
        s++;
    size_t e = fn->name_first;
    int pointers = 0;
    while (e > s && isl_punct(home, e - 1, "*")) { pointers++; e--; }
    if (e <= s) return -1;
    int t = isl_kt_from_home(c, home, isl_range_text(home, (Range){ s, e }), inst);
    if (t >= 0) {
        isl_kt(c, t)->pointers = pointers;
        isl_kt(c, t)->lvalue = false;
    }
    return t;
}

/* the instance of module `m` inside a type, found where a parameter that is not
   the module's own modifier still mentions it (`slice slot s`) */
static int kt_find(Ctx *c, int t, const KModule *m, int depth) {
    if (t < 0 || depth > 8) return -1;
    KType *k = isl_kt(c, t);
    if (k->kind == KT_MODIFIER && k->module == m) return t;
    if (k->kind == KT_MODIFIER)
        for (int i = 0; i < k->argc; i++) {
            int found = kt_find(c, k->arg[i], m, depth + 1);
            if (found >= 0) return found;
        }
    if (k->kind == KT_ARRAY) return kt_find(c, k->elem, m, depth + 1);
    return -1;
}

/* The type argument of instance `inst` that a `get` returns, or a `set` stores, by
   value when that argument is an instance of a modifier; -1 when there is none
   (spec §5.3, `element-copy-in-get-set`). The value is the declared return type of
   `get` and the last parameter of `set`, and it counts only when it IS one of the
   instance's type arguments: `buffer T` and `slice T` return `T`, while `map K V`
   returns `outcome V` and takes `K` as a plain key, neither of which is copied as
   an element. */
static int isl_copied_modifier_arg(Ctx *c, const KAst *home, const Sig *sig, bool is_get, int inst) {
    int v = -1;
    if (is_get) {
        v = isl_ret_type(c, home, sig->fn, inst);
        if (v >= 0 && isl_kt(c, v)->pointers) return -1;
    } else if (sig->n) {
        v = isl_kt_from_home(c, home, isl_range_text(home, isl_param_type(home, &sig->p[sig->n - 1])), inst);
        if (v >= 0 && (sig->p[sig->n - 1].pointer || isl_kt(c, v)->pointers)) return -1;
    }
    if (v < 0 || isl_kt(c, v)->kind != KT_MODIFIER) return -1;
    const KType *ik = isl_kt(c, inst);
    for (int i = 0; i < ik->argc; i++) {
        int arg = ik->arg[i];
        if (arg >= 0 && isl_kt(c, arg)->kind == KT_MODIFIER && strcmp(isl_kt_symbol(c, arg), isl_kt_symbol(c, v)) == 0)
            return arg;
    }
    return -1;
}

/* A field of a struct the file or an import declares: the keel ones are
   registered with their types, the C ones are opaque (spec §4.2). */
static int scan_fields(Ctx *c, const KAst *ast, size_t first, size_t last, keel_slice_char field) {
    for (size_t j = first; j < last; ) {
        size_t e = j, depth = 0;
        while (e < last && !(depth == 0 && isl_punct(ast, e, ";"))) {
            if (isl_punct(ast, e, "(") || isl_punct(ast, e, "[") || isl_punct(ast, e, "{")) depth++;
            else if (isl_punct(ast, e, ")") || isl_punct(ast, e, "]") || isl_punct(ast, e, "}")) depth--;
            e++;
        }
        size_t k = j;
        if (isl_word(ast, k, "alignas") && isl_punct(ast, k + 1, "(")) {
            size_t cp = isl_close_paren(ast, k + 1, e);
            if (cp != SIZE_MAX) k = cp + 1;
        }
        KLexer lexer;
        TKPpKind pp;
        if (k < e && isl_word(ast, k, "array")) {
            KToken next = {0}, head = isl_enter(ast, k + 1, &lexer, &pp);
            keel_slice_char element;
            if (k_scan_argument(&lexer, head, ast->symbols, &element, &next, &pp))
                for (KToken d = next; d.len; ) {
                    KDeclarator decl;
                    KToken after;
                    if (!(k_token_is_punct(d, "*") || k_token_is_ident(d))) break;
                    if (!k_scan_declarator(&lexer, d, &decl, &after, &pp) || !decl.name.len || !decl.has_array_suffix) break;
                    if (k_symtab_same_name(decl.name, field)) {
                        const char *dims = decl.name.ptr + decl.name.len, *end = after.len ? after.ptr : dims;
                        int t = isl_kt_new(c);
                        if (t < 0) return -1;
                        isl_kt(c, t)->kind = KT_ARRAY;
                        isl_kt(c, t)->rank = isl_rank_of(dims, end);
                        isl_kt(c, t)->dims = (keel_slice_char){ (size_t)(end - dims), (char *)dims };
                        isl_kt(c, t)->elem = isl_kt_from_text(c, ast->symbols, element);
                        isl_kt(c, t)->lvalue = true;
                        return t;
                    }
                    if (!k_token_is_punct(after, ",")) break;
                    d = k_lexer_next(&lexer, &pp);
                }
        } else if (k < e && isl_ident(ast, k)) {
            KSpecifier spec;
            KToken next = {0}, head = isl_enter(ast, k, &lexer, &pp);
            if (k_scan_known_type(&lexer, head, ast->symbols, &spec, &next, &pp) && spec.kind != K_SPEC_NONE)
                for (KToken d = next; d.len; ) {
                    KDeclarator decl;
                    KToken after;
                    if (!(k_token_is_punct(d, "*") || k_token_is_ident(d))) break;
                    if (!k_scan_declarator(&lexer, d, &decl, &after, &pp) || !decl.name.len) break;
                    if (k_symtab_same_name(decl.name, field)) {
                        int t = isl_kt_from_text(c, ast->symbols, spec.text);
                        if (t >= 0) { isl_kt(c, t)->pointers = decl.pointer_depth; isl_kt(c, t)->lvalue = true; }
                        return t;
                    }
                    if (!k_token_is_punct(after, ",")) break;
                    d = k_lexer_next(&lexer, &pp);
                }
        }
        j = e + 1;
    }
    return -1;
}

static int field_type(Ctx *c, int t, keel_slice_char field) {
    if (t < 0) return -1;
    KType *k = isl_kt(c, t);
    if (k->kind != KT_NAMED || !k->name.len) return -1;
    const KAst *ast = isl_ast_of(c, k->module);
    if (!ast || !ast->symbols) return -1;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = isl_node_at(ast, i);
        if (n->kind != K_AST_TYPE || !k_symtab_same_name(isl_tok(ast, n->name_first), k->name)) continue;
        size_t open = n->first;
        while (open < n->end && !isl_punct(ast, open, "{")) open++;
        if (open == n->end) return -1;
        size_t depth = 0, close = open;
        for (; close < n->end; close++) {
            if (isl_punct(ast, close, "{")) depth++;
            else if (isl_punct(ast, close, "}") && --depth == 0) break;
        }
        return scan_fields(c, ast, open + 1, close, field);
    }
    return -1;
}

/* `x[i]` with `count` indices: the element of an array, or what `ptr` points to */
static int index_type(Ctx *c, int t, size_t count) {
    if (t < 0) return -1;
    KType *k = isl_kt(c, t);
    if (k->kind == KT_ARRAY) {
        if (count > (size_t)k->rank) return -1;
        if (count == (size_t)k->rank) {
            int e = kt_copy(c, k->elem);
            if (e >= 0) isl_kt(c, e)->lvalue = true;
            return e;
        }
        int rest = kt_copy(c, t);
        if (rest >= 0) isl_kt(c, rest)->rank -= (int)count;
        return rest;
    }
    if (k->kind == KT_MODIFIER && k->module) {
        const KAst *home = isl_ast_of(c, k->module);
        Sig sig = isl_find_verb(home, k_diag_text("ptr"), count + 1);
        if (!sig.found) return -1;
        int p = isl_ret_type(c, home, sig.fn, t);
        if (p < 0 || isl_kt(c, p)->pointers < 1) return -1;
        isl_kt(c, p)->pointers--;
        isl_kt(c, p)->lvalue = true;
        return p;
    }
    return -1;
}

static bool first_arg(const KAst *a, size_t open, Range *out) {
    size_t depth = 0, j = open + 1;
    for (; j < a->tokens.len; j++) {
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{")) depth++;
        else if (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}")) { if (depth == 0) break; depth--; }
        else if (depth == 0 && isl_punct(a, j, ",")) break;
    }
    if (j == open + 1) return false;
    *out = (Range){ open + 1, j };
    return true;
}

int isl_type_of(Ctx *c, Range r);
static const KModule *ast_module(const Ctx *c, const KAst *home);
bool isl_tag_of_some_set(const KAst *where, keel_slice_char name);
static int call_core(Ctx *c, size_t callee, size_t verb, size_t open, const KModule *module);

/* How a call written at token `i` is dispatched: `alias.verb(`; `verb(x, …)`
   as the verb of the type of the container `x` (spec §4.4, item 1); or a
   function of the file itself. */
typedef struct { size_t verb, open; const KModule *module; } Callee;

static bool callee_at(Ctx *c, size_t i, Callee *out) {
    const KAst *a = c->ast;
    KToken name = isl_tok(a, i);
    if (!isl_ident(a, i)) return false;
    /* `alias.verb(`, or `M.N...verb(` — the module's own dotted name written
       out in full, without `as` (spec §4.1 regra 5): a local of the same
       name does not hide the qualifier, which is read where it stands as
       one (spec §2.3) */
    if (isl_punct(a, i + 1, ".") && isl_ident(a, i + 2)) {
        size_t qlen = 0;
        bool indirect = false;
        const KModule *m = isl_module_alias_at_ex(a->symbols, a, i, &qlen, &indirect);
        if (m && isl_punct(a, i + qlen, ".") && isl_ident(a, i + qlen + 1) && isl_punct(a, i + qlen + 2, "(")) {
            if (indirect) {
                KToken last = isl_tok(a, i + qlen - 1);
                keel_slice_char full = { (size_t)((last.ptr + last.len) - name.ptr), name.ptr };
                isl_diag3(c, K_DIAG_INDIRECT_IMPORT, name, full, (keel_slice_char){0}, (keel_slice_char){0});
            }
            *out = (Callee){ i + qlen + 1, i + qlen + 2, m };
            return true;
        }
        if (isl_punct(a, i + 3, "(")) return false;   /* `X.Y(`, X not a module: handled elsewhere */
    }
    if (isl_find_local(c, name)) return false;
    if (!isl_punct(a, i + 1, "(")) return false;
    Range first;
    if (first_arg(a, i + 1, &first)) {
        int t = isl_type_of(c, first);
        if (t >= 0 && isl_kt(c, t)->kind == KT_MODIFIER && isl_kt(c, t)->module) {
            const KAst *home = isl_ast_of(c, isl_kt(c, t)->module);
            if (isl_find_verb(home, name, SIZE_MAX).found) {
                *out = (Callee){ i, i + 1, isl_kt(c, t)->module };
                return true;
            }
        }
    }
    for (size_t k = 0; k < a->nodes.len; k++)
        if (isl_node_at(a, k)->kind == K_AST_FUNCTION && k_symtab_same_name(isl_tok(a, isl_node_at(a, k)->name_first), name)) {
            /* read as an instance, a verb of the generic is the instance's (k_collect_instance_islands) */
            *out = (Callee){ i, i + 1, c->inst_mode ? c->inst_types[0].module : NULL };
            return true;
        }
    return false;
}

/* the type of a call's result, without printing or refusing anything */
static int call_result(Ctx *c, size_t callee, size_t verb, size_t open, const KModule *module) {
    bool quiet = c->quiet;
    CallProbe *probe = c->probe;
    c->quiet = true;
    c->probe = NULL;                    /* a type asked in passing is not the probed call */
    int t = call_core(c, callee, verb, open, module);
    c->quiet = quiet;
    c->probe = probe;
    return t;
}

/* An expression that is exactly one recognized call, read without effects: its
   roles at the call, for an outer call that takes it as an argument (spec §4.12,
   rule 18). False when `r` is anything else, or the call is not resolved. */
bool isl_call_probe(Ctx *c, Range r, CallProbe *out) {
    const KAst *a = c->ast;
    while (r.end > r.first + 1 && isl_punct(a, r.first, "(") && isl_close_paren(a, r.first, r.end) == r.end - 1) {
        r.first++;
        r.end--;
    }
    Callee ce;
    if (r.first >= r.end || !isl_ident(a, r.first) || !callee_at(c, r.first, &ce)) return false;
    size_t close = isl_close_paren(a, ce.open, r.end);
    if (close == SIZE_MAX || close + 1 != r.end) return false;
    CallProbe *saved = c->probe;
    bool quiet = c->quiet;
    *out = (CallProbe){0};
    c->probe = out;
    c->quiet = true;
    call_core(c, r.first, ce.verb, ce.open, ce.module);
    c->probe = saved;
    c->quiet = quiet;
    return out->seen;
}

/* The type of an expression in container position (spec §2.2, `container`):
   a name, `*x`, `&x`, `(x)`, `x[i]`, `x.f`, `x->f`, and a verb over a container.
   -1 when it is none of these, or names something this pass has not seen declared. */
int isl_type_of(Ctx *c, Range r) {
    const KAst *a = c->ast;
    while (r.end > r.first + 1 && isl_punct(a, r.first, "(") && isl_close_paren(a, r.first, r.end) == r.end - 1) {
        r.first++;
        r.end--;
    }
    if (r.first >= r.end) return -1;
    if (isl_punct(a, r.first, "*") || isl_punct(a, r.first, "&")) {
        bool star = isl_punct(a, r.first, "*");
        int t = isl_type_of(c, (Range){ r.first + 1, r.end });
        if (t < 0) return -1;
        if (star) {
            if (isl_kt(c, t)->pointers < 1) return -1;
            isl_kt(c, t)->pointers--;
            isl_kt(c, t)->lvalue = true;
        } else {
            isl_kt(c, t)->pointers++;
            isl_kt(c, t)->lvalue = false;
        }
        return t;
    }
    if (!isl_ident(a, r.first)) return -1;
    size_t j = r.first;
    int t = -1;
    Callee ce;
    if (callee_at(c, j, &ce)) {
        size_t close = isl_close_paren(a, ce.open, r.end);
        if (close == SIZE_MAX) return -1;
        t = call_result(c, j, ce.verb, ce.open, ce.module);
        j = close + 1;
    } else {
        const Local *l = isl_find_local(c, isl_tok(a, j));
        if (!l) return -1;
        t = kt_of_local(c, l);
        j++;
    }
    while (t >= 0 && j < r.end) {
        if (isl_punct(a, j, "[")) {
            size_t close = isl_close_bracket(a, j, r.end);
            if (close == SIZE_MAX) return -1;
            size_t count = 1;
            for (size_t k = j + 1, d = 0; k < close; k++) {
                if (isl_punct(a, k, "(") || isl_punct(a, k, "[") || isl_punct(a, k, "{")) d++;
                else if (isl_punct(a, k, ")") || isl_punct(a, k, "]") || isl_punct(a, k, "}")) d--;
                else if (d == 0 && isl_punct(a, k, ",")) count++;
                else if (d == 0 && isl_punct(a, k, "..")) return -1;            /* the view: not typed */
            }
            t = index_type(c, t, count);
            j = close + 1;
        } else if ((isl_punct(a, j, ".") || isl_punct(a, j, "->")) && isl_ident(a, j + 1)) {
            t = field_type(c, t, isl_tok(a, j + 1));
            j += 2;
        } else {
            return -1;
        }
    }
    return j == r.end ? t : -1;
}

void isl_resolution_begin(Ctx *c) {
    if (c->nest++ != 0) return;
    c->type_count = 0;
    if (c->inst_mode) {   /* the instance and its arguments stay at the bottom of the pool */
        memcpy(c->types, c->inst_types, (size_t)c->inst_n * sizeof *c->types);
        c->type_count = c->inst_n;
    }
}
void isl_resolution_end(Ctx *c) { c->nest--; }

/* The instance a call's verb belongs to is named by the module and the
   arguments: `keel_routine_ag2_Ag` for `seq`, where the receiver is a table of
   slots and the modifier is not the first parameter. A verb whose object is the
   modifier itself takes the type's own symbol instead: `keel_routine_slot_ag2_Ag_code`. */
static bool module_instance_prefix(Ctx *c, const KAst *home, int inst, Text *t) {
    isl_put_module_prefix(t, home);
    for (int i = 0; inst >= 0 && i < isl_kt(c, inst)->argc; i++) {
        const char *s = isl_kt_symbol(c, isl_kt(c, inst)->arg[i]);
        if (!*s) return false;
        isl_put_str(t, "_");
        isl_put_str(t, s);
    }
    return t->ok;
}

static bool mentions_own(const KAst *home, const Param *p) {
    for (size_t k = p->first; k < p->end; k++)
        if (isl_ident(home, k) && isl_is_modifier(home, isl_tok(home, k))) return true;
    return false;
}

/* whether an erased `type` argument (spec §4.4, rule 13) is from another module: a
   qualified name (`pt.point`), or an unqualified one that is neither a primitive nor
   declared in this very file — it can only have arrived through an import. `type-arg-foreign`
   (rule 20): the instance's own module (`home`) is irrelevant here, only the caller's (`a`) is. */
static bool erased_type_arg_foreign(const Ctx *c, Range r) {
    const KAst *a = c->ast;
    for (size_t j = r.first; j < r.end; j++) if (isl_punct(a, j, ".")) return true;
    if (r.end != r.first + 1 || !isl_ident(a, r.first)) return false;
    KToken t = isl_tok(a, r.first);
    if (k_primitive_name((keel_slice_char){ t.len, (char *)t.ptr })) return false;
    if (isl_binder(a, (keel_slice_char){ t.len, (char *)t.ptr })) return false;   /* this file's own `module` line */
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *n = isl_node_at(a, k);
        if (n->name_first < n->name_end && k_symtab_same_name(isl_tok(a, n->name_first), t)) return false;
    }
    return true;
}

static int prim_type(Ctx *c, const char *name) {
    int t = isl_kt_new(c);
    if (t < 0) return -1;
    isl_kt(c, t)->kind = KT_PRIM;
    isl_kt_set_symbol(isl_kt(c, t), name, strlen(name));
    return t;
}

/* One call: `callee` is the first token of the written callee, `verb` its
   last, `open` the '(' — `module` is the qualifier's module, NULL for a call
   to the file's own function. The island is always printed, resolved or not:
   what the module does not declare goes on as the qualified call, for the C
   compiler to validate (spec §4.4, item 3). It is not printed only where this
   pass cannot name the instance: the object is a shape it does not type yet.
   Returns the type of the result, or -1. */
/* Spec §4.2, rules 12 and 22: the argument of an `array` parameter with a
   binder is an `array` symbol or field (binder-argument-not-array), and an
   `array` argument has the parameter's rank, the same dimensions from index 1
   on, and a dimension 0 no smaller than the declared one
   (array-argument-wrong-dimension). */
static void check_array_argument(Ctx *c, const KAst *home, const Param *p, Range arg, const KType *ak) {
    KAst *a = c->ast;
    keel_slice_char none = {0};
    size_t open = SIZE_MAX;
    for (size_t j = p->first; j < p->end; j++) if (isl_punct(home, j, "[")) { open = j; break; }
    if (open == SIZE_MAX) return;
    bool binder = isl_word(home, open + 1, "size_t") && isl_ident(home, open + 2);
    if (!ak || ak->kind != KT_ARRAY) {
        if (binder && arg.end > arg.first)
            isl_diag3(c, K_DIAG_BINDER_ARGUMENT_NOT_ARRAY, isl_tok(a, arg.first), isl_range_text(a, arg), none, none);
        return;
    }
    keel_slice_char dims = isl_range_text(home, (Range){ open, p->end });
    int rank = isl_rank_of(dims.ptr, dims.ptr + dims.len);
    long want[8], got[8];
    size_t nw = isl_dims_of(c, dims, want), ng = isl_dims_of(c, ak->dims, got);
    bool wrong = rank != ak->rank;
    for (size_t d = 1; !wrong && d < nw && d < ng && d < 8; d++)
        if (want[d] >= 0 && got[d] >= 0 && want[d] != got[d]) wrong = true;
    if (!wrong && !binder && nw && ng && want[0] >= 0 && got[0] >= 0 && got[0] < want[0]) wrong = true;
    if (wrong) isl_diag3(c, K_DIAG_ARRAY_ARGUMENT_WRONG_DIMENSION, isl_tok(a, arg.first), isl_range_text(a, arg), ak->dims, dims);
}

/* A function name without call arguments cannot select an arity. It
   depends on a draft when no visible definition of that name exists. */
static bool draft_only_name(const KAst *home, KToken name, bool public_only) {
    bool draft = false;
    for (size_t i = 0; i < home->nodes.len; i++) {
        const KAstNode *fn = isl_node_at(home, i);
        if (fn->kind != K_AST_FUNCTION || (public_only && !fn->is_public) ||
            !k_symtab_same_name(isl_tok(home, fn->name_first), name)) continue;
        if (!fn->is_draft) return false;
        draft = true;
    }
    return draft;
}

static void draft_use(Ctx *c, KToken at, keel_slice_char name) {
    isl_diag3(c, K_DIAG_USE_OF_DRAFT_FUNCTION, at, name, (keel_slice_char){0}, (keel_slice_char){0});
}

static int call_core(Ctx *c, size_t callee, size_t verb, size_t open, const KModule *module) {
    KAst *a = c->ast;
    size_t close = isl_close_paren(a, open, a->tokens.len);
    if (close == SIZE_MAX) return -1;

    Range args[K_PARAMS_MAX];
    size_t argc = 0, start = open + 1, depth = 0;
    for (size_t j = open + 1; j <= close; j++) {
        if (isl_punct(a, j, "(") || isl_punct(a, j, "[") || isl_punct(a, j, "{")) depth++;
        else if (j < close && (isl_punct(a, j, ")") || isl_punct(a, j, "]") || isl_punct(a, j, "}"))) depth--;
        else if (j == close || (depth == 0 && isl_punct(a, j, ","))) {
            if (j > start || argc > 0) {
                if (argc == K_PARAMS_MAX) return -1;
                args[argc++] = (Range){ start, j };
            }
            start = j + 1;
        }
    }

    const KAst *home = module ? isl_ast_of(c, module) : a;
    if (!home) return -1;
    KToken name = isl_tok(a, verb);
    keel_slice_char written = isl_range_text(a, (Range){ callee, verb + 1 });
    int t0 = argc ? isl_type_of(c, args[0]) : -1;
    const KType *k0 = t0 >= 0 ? isl_kt(c, t0) : NULL;
    keel_slice_char none = {0};

    /* the core's `length`, `capacity` and `dim` lower to no function (backend §5.2):
       the island says `core`, and the dimension of the array comes from the table */
    if (module && isl_module_named(home, "keel")) {
        bool length = k_token_spelled(name, "length"), capacity = k_token_spelled(name, "capacity"),
             dim = k_token_spelled(name, "dim");
        if (!(length || capacity || dim) || !argc) return -1;
        if (!k0 || k0->kind != KT_ARRAY) {
            if ((k0 && k0->kind != KT_NONE) || isl_container_shape(a, args[0]) == SHAPE_C)
                isl_diag3(c, K_DIAG_NOT_A_CONTAINER_EXPRESSION, isl_tok(a, args[0].first), written, isl_range_text(a, args[0]), none);
            return -1;
        }
        long known;
        if (dim && argc == 2 && !isl_decimal_of(c, args[1], &known))
            isl_diag3(c, K_DIAG_NONCONSTANT_DIM_INDEX, isl_tok(a, args[1].first), isl_range_text(a, args[1]), none, none);
        Text t = { .ok = true };
        isl_put(&t, written.ptr, written.len);
        isl_put_str(&t, "/");
        isl_put_uint(&t, argc);
        isl_put_str(&t, " \xe2\x86\x92 core dim:1");
        isl_emit(c, K_ISLAND_CALL, callee, &t);
        return prim_type(c, "size_t");
    }

    const KAst *original_home = home;
    Sig original = isl_find_verb(home, name, argc);
    /* Leave an explicitly qualified private verb unresolved, including
       when its C definition lives in a generic module's shared header. */
    if (module && callee != verb && original.found && !original.fn->is_public) return -1;
    if (c->check_draft_uses && !c->quiet &&
        (original.found ? original.fn->is_draft : draft_only_name(home, name, module && callee != verb))) {
        draft_use(c, isl_tok(a, callee), written);
        return -1;
    }

    keel_slice_char redirected = {0};
    /* A function over a protocol (spec §4.14, backend §5.19): the instance is
       named by the concrete type of the argument, `<prefix>_<name><arity>_<type>`.
       The island resolves the call as the concrete type's own verb — the one
       whose result is the function's associated return type, or the first verb
       that takes the receiver — to find the instance, the adaptation and the
       type of the result. Only the first parameter may be the protocol one. */
    bool proto_of = false;
    size_t redirect_arity = argc;
    const KAst *proto_home = NULL;
    Sig fsig = {0};
    if (argc) {
        Sig f = original;
        if (f.found && f.n && f.p[0].is_protocol) {
            KProtocolDecl pd;
            if (!isl_protocol_decl(c, home, f.p[0].base, &pd, 0)) return -1;
            const KModule *own_module = NULL;
            if (k0 && k0->kind == KT_ARRAY) {
                if (k0->rank > 1) {
                    isl_diag3(c, K_DIAG_FLAT_VIEW_OF_N_DIM_ARRAY, isl_tok(a, callee), written, isl_range_text(a, args[0]), k0->dims);
                    return -1;
                }
                own_module = isl_module_by_name(a->symbols, "keel.array");
            } else if (k0 && (k0->kind == KT_MODIFIER || k0->kind == KT_NAMED)) {
                own_module = k0->module;
            } else {
                return -1;
            }
            const KAst *own = own_module && own_module->ast ? own_module->ast
                            : k0->kind == KT_ARRAY ? NULL : a;   /* a type of this very file */
            Text missing = { .ok = true };
            if (!own || !isl_satisfies(c, own, k0->kind == KT_ARRAY ? (keel_slice_char){0} : k0->name, &pd, &missing, isl_tok(a, callee))) {
                isl_diag3(c, K_DIAG_PROTOCOL_NOT_SATISFIED, isl_tok(a, callee), isl_range_text(a, args[0]), f.p[0].base,
                      own ? isl_keep(c, &missing) : k_diag_text("its verbs"));
                return -1;
            }
            const KProtocolVerb *v = isl_verb_for_return(home, f.fn, &pd);
            if (!v) return -1;
            proto_of = true;
            proto_home = home;
            fsig = f;
            module = own_module;
            home = own;
            redirected = v->name;
            redirect_arity = v->arity;
        }
    }
    /* a verb of the protocol called on the protocol parameter of a function over a protocol
       (spec §4.14, rule 5; backend §5.19, rule 3): the verb is the concrete type's, found in the
       type's module as a qualified call would find it, so the instance and the adaptation are
       the type's. `length(items)` over `IndexPtr items`, a type of `app.ibox`, is
       `app_ibox_box_i32_length(&items)`. */
    const Local *recv_param = !proto_of && !module && argc ? isl_arg_local(c, args[0]) : NULL;
    if (recv_param && recv_param->proto_param && k0 && (k0->kind == KT_MODIFIER || k0->kind == KT_NAMED) && k0->module) {
        module = k0->module;
        home = isl_ast_of(c, module);
        if (!home) return -1;
    }

    Sig sig = !redirected.len && home == original_home
        ? original : isl_find_verb(home, redirected.len ? redirected : name, redirected.len ? redirect_arity : argc);
    if (c->check_draft_uses && !c->quiet && sig.found && sig.fn->is_draft) {
        draft_use(c, isl_tok(a, callee), written);
        return -1;
    }
    keel_slice_char declared = redirected.len ? redirected : name;
    bool gen = module && isl_generic(home);
    /* a function of a generic module that names no binder and no modifier belongs to the module,
       not to an instance (spec §4.3, rule 20): it is called like the verb of a plain module */
    if (gen && sig.found && sig.fn && !isl_names_instance(home, sig.fn)) gen = false;
    keel_slice_char modifier = gen ? isl_modifier_of(home) : none;

    /* which parameter takes the container, which one mentions the module's modifier
       inside another type, which takes an `array`, and whether a `type` parameter
       selects the instance (spec §4.4, item 4) */
    size_t recv = SIZE_MAX, nested = SIZE_MAX, arr = SIZE_MAX;
    bool selection = false;
    for (size_t k = 0; sig.found && k < sig.n; k++) {
        if (sig.p[k].is_type) selection = selection || isl_binder(home, sig.p[k].base);
        else if (sig.p[k].is_array) {
            if (arr == SIZE_MAX && isl_binder(home, sig.p[k].base)) arr = k;
        }
        else if (gen && recv == SIZE_MAX && isl_is_modifier(home, sig.p[k].base)) recv = k;
        else if (gen && nested == SIZE_MAX && mentions_own(home, &sig.p[k])) nested = k;
    }
    if (!sig.found && gen && argc) recv = 0;        /* the module declares no such verb: the object is first */

    /* slice.from over a `ref` would take a pointer keel does not vouch for (spec §5.3) */
    if (module && isl_module_named(home, "keel.slice") && k_token_spelled(name, "from") && argc >= 2) {
        const Local *p = isl_arg_local(c, args[1]);
        if (p && p->is_ref)
            isl_diag3(c, K_DIAG_SLICE_FROM_REF, isl_tok(a, args[1].first), isl_range_text(a, args[1]), none, none);
    }

    Text t = { .ok = true };
    isl_put(&t, written.ptr, written.len);
    isl_put_str(&t, "/");
    isl_put_uint(&t, argc);
    isl_put_str(&t, " \xe2\x86\x92 ");

    /* buffer.of(x) needs an `array` of one dimension, to read the extent from (spec §5.3) */
    if (module && !redirected.len && isl_module_named(home, "keel.buffer") && k_token_spelled(name, "of") &&
        argc == 1 && k0 && k0->kind != KT_ARRAY && k0->kind != KT_NONE) {
        isl_diag3(c, K_DIAG_BUFFER_OF_UNKNOWN_SIZE, isl_tok(a, callee), written, isl_range_text(a, args[0]), none);
        return -1;
    }

    /* arena.from_array(a, v) takes an `array u8` by its binder (spec §5.2); the
       element type is the C compiler's to check */
    if (module && isl_module_named(home, "keel.arena") && k_token_spelled(name, "from_array") && argc == 2) {
        int t1 = isl_type_of(c, args[1]);
        if (t1 < 0 || isl_kt(c, t1)->kind != KT_ARRAY) return -1;
        Text array_form = { .ok = true };
        isl_put(&array_form, written.ptr, written.len);
        isl_put_str(&array_form, "/2 \xe2\x86\x92 ");
        isl_put_module_prefix(&array_form, home);
        isl_put_str(&array_form, "_from_array");
        if (k0 && k0->pointers == 0 && k0->lvalue) isl_put_str(&array_form, " &1");
        isl_put_str(&array_form, " dim:2");
        isl_emit(c, K_ISLAND_CALL, callee, &array_form);
        isl_roles_at_call(c, home, &sig, args, argc, callee, name);
        return prim_type(c, "bool");
    }

    /* `buffer.of(v)` over an `array` lowers to the buffer's `of`, with dimension 0
       from the table (backend §5.2) */
    if (gen && !redirected.len && k0 && k0->kind == KT_ARRAY && k_token_spelled(name, "of") &&
        isl_module_named(home, "keel.buffer")) {
        const char *elem = isl_kt_symbol(c, k0->elem);
        if (!*elem) return -1;
        if (k0->rank > 1) {
            isl_diag3(c, K_DIAG_FLAT_VIEW_OF_N_DIM_ARRAY, isl_tok(a, callee), written, isl_range_text(a, args[0]), k0->dims);
            return -1;
        }
        if (argc == 1 && !strncmp(elem, "const_", 6))
            isl_diag3(c, K_DIAG_BUFFER_OVER_CONST, isl_tok(a, callee), written, (keel_slice_char){ strlen(elem), (char *)elem }, none);
        if (argc != 1) return -1;                   /* buffer.of(p, n) is the ordinary verb */
        isl_put_module_prefix(&t, home);
        isl_put_str(&t, "_");
        isl_put_str(&t, elem);
        isl_put_str(&t, "_of dim:1");
        isl_emit(c, K_ISLAND_CALL, callee, &t);
        /* the result is a buffer over the element */
        int view = isl_kt_new(c);
        if (view < 0) return -1;
        isl_kt(c, view)->kind = KT_MODIFIER;
        isl_kt(c, view)->module = module;
        isl_kt(c, view)->argc = 1;
        isl_kt(c, view)->arg[0] = kt_copy(c, k0->elem);
        char symbol[K_SYMBOL_MAX];
        Text sy = { .ok = true };
        isl_put_module_prefix(&sy, home);
        isl_put_str(&sy, "_");
        isl_put_str(&sy, elem);
        if (sy.ok) { memcpy(symbol, sy.s, sy.n); isl_kt_set_symbol(isl_kt(c, view), symbol, sy.n); }
        return view;
    }

    int inst = -1;                                  /* the instance of the module the verb belongs to */
    bool direct = false;                            /* the object is the modifier itself */
    bool named = false;                             /* inst came from isl_kt_from_text: its own symbol (k_spec_symbol,
                                                         dims included, spec §4.9) names it, not module_instance_prefix's
                                                         module+type-args reconstruction — kt_find's (the `nested` case)
                                                         does not: its `symbol` is not the whole instance's */
    if (gen) {
        if (recv != SIZE_MAX || nested != SIZE_MAX || arr != SIZE_MAX) {
            size_t k = recv != SIZE_MAX ? recv : nested != SIZE_MAX ? nested : arr;
            if (k >= argc) return -1;
            Range r = args[k];
            if (isl_punct(a, r.first, "&") && recv != SIZE_MAX) {
                isl_diag3(c, K_DIAG_ADDRESS_IN_OBJECT_POSITION, isl_tok(a, r.first), written, isl_range_text(a, r), none);
                return -1;
            }
            int tk = k == 0 ? t0 : isl_type_of(c, r);
            const KType *ok = tk >= 0 ? isl_kt(c, tk) : NULL;
            bool wanted = ok && (arr != SIZE_MAX && recv == SIZE_MAX && nested == SIZE_MAX ? ok->kind == KT_ARRAY
                                                                                            : ok->kind == KT_MODIFIER);
            if (!wanted) {
                /* only what is certainly not a container is refused: a name seen
                   declared as something else, or a shape that is C. A name this pass
                   could not have seen declared is not refused. */
                if ((ok && ok->kind != KT_NONE) || isl_container_shape(a, r) == SHAPE_C)
                    isl_diag3(c, K_DIAG_NOT_A_CONTAINER_EXPRESSION, isl_tok(a, r.first), written, isl_range_text(a, r), none);
                return -1;
            }
            if (recv != SIZE_MAX) {
                if (ok->module != module) {
                    if (ok->module && !sig.producer)
                        isl_diag3(c, K_DIAG_WRONG_QUALIFIER, isl_tok(a, callee), written, isl_alias_of(a->symbols, ok->module),
                              isl_range_text(a, r));
                    return -1;
                }
                inst = tk;
                direct = true;
                /* the receiver's declared type may write the module's own binders
                   explicitly, in a permuted order (spec §4.3): the self instance is
                   not `ok` itself then, but the one these binders solve to */
                size_t dims_open;
                if (kt_param_dims_paren(home, &sig.p[recv], &dims_open)) {
                    size_t dims_close = isl_close_paren(home, dims_open, home->tokens.len);
                    const KSymbol *rm = dims_close == SIZE_MAX ? NULL
                        : k_symbol_resolve(home->symbols, isl_tok(home, dims_open - 1));
                    int solved = rm ? kt_invert_dims(c, home, module, rm, ok, dims_open, dims_close) : -1;
                    if (solved >= 0) inst = solved;
                }
                /* get and set copy an element: an instance of a modifier is not copied by value */
                bool is_get = k_token_spelled(name, "get");
                if ((is_get || k_token_spelled(name, "set")) && sig.found && sig.fn) {
                    int copied = isl_copied_modifier_arg(c, home, &sig, is_get, inst);
                    if (copied >= 0) {
                        /* the sink formats later: the symbol lives in a type slot that is reused */
                        Text sym = { .ok = true };
                        isl_put_str(&sym, isl_kt_symbol(c, copied));
                        isl_diag3(c, K_DIAG_ELEMENT_COPY_IN_GET_SET, isl_tok(a, callee), written, isl_keep(c, &sym), none);
                    }
                }
            } else if (nested != SIZE_MAX) {
                inst = kt_find(c, tk, module, 0);
                if (inst < 0) return -1;
            } else {
                /* the verbs of `keel.array` are the family of one element type */
                inst = isl_kt_new(c);
                if (inst < 0) return -1;
                isl_kt(c, inst)->kind = KT_MODIFIER;
                isl_kt(c, inst)->module = module;
                isl_kt(c, inst)->argc = 1;
                isl_kt(c, inst)->arg[0] = kt_copy(c, ok->elem);
            }
        } else if (selection) {
            /* the written types are the instance's arguments, in parameter order */
            Text spelled = { .ok = true };
            keel_slice_char alias = isl_alias_of(a->symbols, module);    /* qualified: `types` may be absent */
            isl_put(&spelled, alias.ptr, alias.len);
            isl_put_str(&spelled, ".");
            isl_put(&spelled, modifier.ptr, modifier.len);
            for (size_t k = 0; k < sig.n && k < argc; k++) {
                if (!sig.p[k].is_type || !isl_binder(home, sig.p[k].base)) continue;
                isl_put_str(&spelled, " ");
                isl_put_tokens(&spelled, a, args[k].first, args[k].end);
            }
            if (!spelled.ok) return -1;
            inst = isl_kt_from_text(c, a->symbols, (keel_slice_char){ spelled.n, spelled.s });
            named = true;
        } else if (sig.found && c->has_target && target_is_instance(a, &c->target)) {
            /* in a generic's instance the target is written with its binders (`pair.pair K V`) */
            inst = c->inst_mode ? isl_kt_from_home(c, a, c->target.text, 0) : isl_kt_from_text(c, a->symbols, c->target.text);
            if (inst < 0 || isl_kt(c, inst)->module != module) return -1;
            named = true;
        } else {
            /* a verb that takes its instance from the target (spec §4.4, item 4):
               an assignment to a known symbol, or a return, gives one */
            KSpecifier spec;
            bool target = false;
            if (callee >= 2 && isl_punct(a, callee - 1, "=") && isl_ident(a, callee - 2)) {
                const Local *l = isl_find_local(c, isl_tok(a, callee - 2));
                if (l && target_is_instance(a, &l->spec)) { spec = l->spec; target = true; }
            } else if (callee >= 1 && isl_word(a, callee - 1, "return") && c->fn) {
                size_t s0 = c->fn->first;
                while (s0 < c->fn->name_first && (isl_word(a, s0, "pub") || isl_word(a, s0, "priv") || isl_word(a, s0, "inline") ||
                                                   isl_word(a, s0, "static") || k_token_role(isl_tok(a, s0)) != K_ROLE_NONE))
                    s0++;
                KLexer lexer;
                TKPpKind pp;
                KToken next = {0};
                KToken first = isl_enter(a, s0, &lexer, &pp);
                target = s0 < c->fn->name_first && k_scan_known_type(&lexer, first, a->symbols, &spec, &next, &pp) &&
                         target_is_instance(a, &spec);
            }
            if (!target) {
                if (sig.found) {
                    Text written = { .ok = true };
                    isl_put(&written, isl_tok(a, callee).ptr, (size_t)(isl_tok(a, verb).ptr + isl_tok(a, verb).len - isl_tok(a, callee).ptr));
                    isl_diag3(c, K_DIAG_FROM_WITHOUT_TARGET, isl_tok(a, callee), isl_keep(c, &written), (keel_slice_char){0},
                          (keel_slice_char){0});
                }
                return -1;
            }
            inst = c->inst_mode ? isl_kt_from_home(c, a, spec.text, 0) : isl_kt_from_text(c, a->symbols, spec.text);
            if (inst < 0 || isl_kt(c, inst)->module != module) return -1;
            named = true;
        }
        if (inst < 0 || isl_kt(c, inst)->kind != KT_MODIFIER) return -1;
        {
            /* the instance the call takes, for the closure */
            Text own = { .ok = true };
            if (*isl_kt(c, inst)->symbol) isl_put_str(&own, isl_kt(c, inst)->symbol);
            else module_instance_prefix(c, home, inst, &own);
            if (own.ok && own.n < K_SYMBOL_MAX) {
                own.s[own.n] = 0;
                isl_record_seed(c, inst, own.s, K_CLOSURE_INSTANCE, module);
                if (proto_of) {
                    Text fn = { .ok = true };
                    isl_put_module_prefix(&fn, proto_home);
                    isl_put_str(&fn, "_");
                    isl_put(&fn, name.ptr, name.len);
                    isl_put_str(&fn, "_");
                    isl_put(&fn, own.s, own.n);
                    if (fn.ok && fn.n < K_SYMBOL_MAX) {
                        fn.s[fn.n] = 0;
                        /* the function's module, as the ordinary-type branch below finds it: a
                           function of this very file is not its own import (ast_module is null).
                           The concrete type is this instance, in its own module: the closure
                           needs both to resolve the function's body over it (backend §5.19) */
                        const KSymbol *fs = k_symbol_resolve(a->symbols, name);
                        const KModule *proto_module = fs && fs->origin ? fs->origin : ast_module(c, proto_home);
                        if (module && proto_module)
                            isl_record_protocol_seed_plain(c, fn.s, proto_module, module, own.s, own.n, name);
                    }
                }
            }
        }
        if (proto_of) {
            /* keel_slice_of<arity>_<concrete type> (backend §5.19): the concrete
               type's canonical name is the prefix its own verbs carry */
            Text own = { .ok = true };
            if (direct ? (isl_put_str(&own, isl_kt(c, inst)->symbol), !*isl_kt(c, inst)->symbol)
                       : !module_instance_prefix(c, home, inst, &own)) return -1;
            isl_put_module_prefix(&t, proto_home);
            isl_put_str(&t, "_");
            isl_put(&t, name.ptr, name.len);
            if (fsig.overloaded && argc > 1) isl_put_uint(&t, argc - 1);
            isl_put_str(&t, "_");
            isl_put(&t, own.s, own.n);
        } else if (direct) {
            if (!*isl_kt(c, inst)->symbol) return -1;
            isl_put_str(&t, isl_kt(c, inst)->symbol);
        } else if (named && *isl_kt(c, inst)->symbol) {
            /* already named (k_spec_symbol, isl_kt_from_text): a dim binder's value is not
               one of KType.arg (module_instance_prefix only knows those), so an instance
               found by selection or by the call's target — not `direct`, a container of the
               instance itself — would lose it (spec §4.9) */
            isl_put_str(&t, isl_kt(c, inst)->symbol);
        } else if (!module_instance_prefix(c, home, inst, &t)) {
            return -1;
        }
        /* a verb the instance does not keep (spec §4.3, rule 13) */
        const char *cause = NULL;
        if (!proto_of && sig.found && !c->quiet && !isl_verb_available(c, home, sig.fn, inst, &cause)) {
            Text written = { .ok = true };
            isl_put(&written, isl_tok(a, callee).ptr, (size_t)(isl_tok(a, verb).ptr + isl_tok(a, verb).len - isl_tok(a, callee).ptr));
            Text where = { .ok = true }, why = { .ok = true };
            isl_put_str(&where, isl_kt(c, inst)->symbol);
            isl_put_str(&why, cause);
            isl_diag3(c, K_DIAG_VERB_NOT_IN_INSTANCE, isl_tok(a, callee), isl_keep(c, &written), isl_keep(c, &where), isl_keep(c, &why));
        }
    } else if (proto_of) {
        /* a type of a module that is not generic: its canonical name is its symbol */
        if (!k0 || !*k0->symbol) return -1;
        isl_put_module_prefix(&t, proto_home);
        isl_put_str(&t, "_");
        isl_put(&t, name.ptr, name.len);
        if (fsig.overloaded && argc > 1) isl_put_uint(&t, argc - 1);
        isl_put_str(&t, "_");
        isl_put_str(&t, k0->symbol);
        /* the instance of the function over this concrete type, for the closure (spec §4.14):
           `k0` is not itself a generic instance (the common case: an ordinary `typedef`), so
           `isl_record_seed` cannot carry its module forward through the one `module` field it
           keeps for the protocol function's own */
        {
            const KModule *concrete_module = module ? module : ast_module(c, home);
            /* `proto_home` is the file itself when the function over the protocol is
               this file's own: `ast_module` cannot find it (it is not its own import),
               but the function's own symbol already carries the right module (the
               same way a locally declared type's does, isl_kt_from_text above) */
            const KSymbol *fs = k_symbol_resolve(a->symbols, name);
            const KModule *proto_module = fs && fs->origin ? fs->origin : ast_module(c, proto_home);
            if (concrete_module && proto_module) {
                Text fn = { .ok = true };
                isl_put_module_prefix(&fn, proto_home);
                isl_put_str(&fn, "_");
                isl_put(&fn, name.ptr, name.len);
                if (fsig.overloaded && argc > 1) isl_put_uint(&fn, argc - 1);
                isl_put_str(&fn, "_");
                isl_put_str(&fn, k0->symbol);
                if (fn.ok && fn.n < K_SYMBOL_MAX) {
                    fn.s[fn.n] = 0;
                    isl_record_protocol_seed_plain(c, fn.s, proto_module, concrete_module,
                                                    k0->symbol, strlen(k0->symbol), name);
                }
            }
        }
    } else {
        isl_put_module_prefix(&t, home);
    }
    if (!proto_of) {
        isl_put_str(&t, "_");
        isl_put(&t, declared.ptr, declared.len);
        if (sig.found) {
            const KType *ki = inst >= 0 ? isl_kt(c, inst) : NULL;
            if (sig.rank_binder >= 0 && (!ki || !isl_put_verb_suffix(c, ki, &sig, argc, &t))) return -1;
            if (sig.rank_binder < 0 && sig.overloaded && argc > 1) isl_put_uint(&t, argc - 1);
        }
    }

    /* a function over a protocol has its own roles, not those of the verb it
       resolves through */
    if (proto_of) isl_roles_at_call(c, proto_home, &fsig, args, argc, callee, name);
    else isl_roles_at_call(c, home, &sig, args, argc, callee, name);

    /* a value of a set where the verb's parameter is the module's `tags`
       binder belongs to the instance's set (spec §4.3, rule 6) */
    if (inst >= 0 && sig.found && !proto_of && isl_kt(c, inst)->kind == KT_MODIFIER) {
        const KAstNode *mn = isl_module_node(home);
        size_t bi = 0;
        for (size_t j = mn->tags_first; j < mn->tags_end; j++) {
            if (!isl_ident(home, j)) continue;
            for (size_t k = 0; k < argc && k < sig.n; k++) {
                if (!k_symtab_same_name(sig.p[k].base, isl_tok(home, j)) || sig.p[k].pointer) continue;
                if (args[k].end != args[k].first + 1 || !isl_ident(a, args[k].first) || (int)bi >= isl_kt(c, inst)->argc) continue;
                const KType *set = isl_kt(c, isl_kt(c, inst)->arg[bi]);
                const KAst *where = set->module && isl_ast_of(c, set->module) ? isl_ast_of(c, set->module) : a;
                KTagsDecl tags;
                if (!isl_tags_decl(where, set->name, &tags)) continue;
                bool in = false;
                for (size_t m = 0; m < tags.item_count; m++) if (k_symtab_same_name(tags.items[m], isl_tok(a, args[k].first))) in = true;
                if (!in && isl_tag_of_some_set(a, isl_tok(a, args[k].first)))
                    isl_diag3(c, K_DIAG_TAG_FROM_OTHER_SET, isl_tok(a, args[k].first), isl_tok(a, args[k].first), set->name,
                          (keel_slice_char){0});
            }
            bi++;
        }
    }

    /* adaptation marks, from the declared parameter (spec §4.4, item 5) */
    for (size_t k = 0; sig.found && k < argc && k < sig.n; k++) {
        if (sig.p[k].is_type) {
            if (!isl_binder(home, sig.p[k].base)) {
                if (erased_type_arg_foreign(c, args[k])) {
                    isl_diag3(c, K_DIAG_TYPE_ARG_FOREIGN, isl_tok(a, args[k].first), isl_range_text(a, args[k]), none, none);
                    return -1;
                }
                isl_put_str(&t, " type:"); isl_put_uint(&t, k + 1);
            }
            continue;
        }
        int tk = k == 0 ? t0 : isl_type_of(c, args[k]);
        const KType *ak = tk >= 0 ? isl_kt(c, tk) : NULL;
        if (sig.p[k].is_array) {
            if (ak && ak->kind == KT_ARRAY) { isl_put_str(&t, " dim:"); isl_put_uint(&t, k + 1); }
            check_array_argument(c, home, &sig.p[k], args[k], ak);
            continue;
        }
        /* a function-pointer parameter takes the pointer as it is: a variable `h` of that type is
           passed as `h`, never as `&h` (rule 5 adapts data pointers only) */
        if (sig.p[k].is_fnptr) continue;
        /* a function over a protocol (spec §4.14, rule 7): the instance takes the concrete type
           by value or by pointer according to its own `byref`, not the redirected verb's (`sig`
           is `first`/`limit` or whichever verb matches the return type, found above to resolve
           the instance — its own pointer-ness is unrelated to the instance's signature) */
        bool wants_pointer = sig.p[k].pointer;
        if (proto_of && k == 0 && k0 && *k0->symbol && k0->kind != KT_ARRAY) {
            KSpecifier cs = { .kind = K_SPEC_NAMED_TYPE, .type_name = k0->name };
            wants_pointer = isl_spec_byref(a, &cs);
        }
        if (wants_pointer && ak && ak->pointers == 0 && ak->lvalue) { isl_put_str(&t, " &"); isl_put_uint(&t, k + 1); }
        /* a value parameter takes a pointer symbol `x` as `*x` (rule 5); only a bare name, not an
           expression, and not an array, whose record counts its dimension as a pointer */
        else if (!wants_pointer && ak && ak->pointers > 0 && ak->kind != KT_ARRAY &&
                 args[k].end == args[k].first + 1 && isl_ident(a, args[k].first)) { isl_put_str(&t, " *"); isl_put_uint(&t, k + 1); }
    }
    isl_emit(c, K_ISLAND_CALL, callee, &t);
    if (proto_of && !isl_returns_associated(proto_home, fsig.fn))
        return isl_ret_type(c, proto_home, fsig.fn, -1);
    return sig.found && sig.fn ? isl_ret_type(c, home, sig.fn, inst) : -1;
}

/* a call at token `i`, if it is one */
bool isl_call_at(Ctx *c, size_t i) {
    Callee ce;
    isl_resolution_begin(c);
    bool is = callee_at(c, i, &ce);
    if (is) call_core(c, i, ce.verb, ce.open, ce.module);
    isl_resolution_end(c);
    return is;
}

/* ---- names ------------------------------------------------------------- */

static bool tags_has_item(const KAst *where, keel_slice_char set, keel_slice_char item);

/* the tags item `name`, if some `tags` declaration of the file lists it: its symbol */
static bool tag_value(const KAst *a, keel_slice_char name, Text *t) {
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = isl_node_at(a, i);
        if (n->kind != K_AST_TAGS) continue;
        size_t j = n->name_end;
        if (!isl_punct(a, j, "[")) continue;
        for (bool item = true; j < n->end && !isl_punct(a, j, "]"); j++) {
            if (isl_punct(a, j, "[") || isl_punct(a, j, ",")) item = true;
            else if (item && isl_ident(a, j)) {
                item = false;
                if (!k_symtab_same_name(isl_tok(a, j), name)) continue;
                isl_put_module_prefix(t, a);
                isl_put_str(t, "_");
                isl_put_glued(t, a, n->name_first, n->name_end);
                isl_put_str(t, "_");
                isl_put(t, name.ptr, name.len);
                return true;
            }
        }
    }
    return false;
}

/* whether `name` is a value of a set declared in `where` */
bool isl_tag_of_some_set(const KAst *where, keel_slice_char name) {
    Text scratch = { .ok = true };
    return tag_value(where, name, &scratch);
}

/* `Set.VALUE` where `Set` is a `tags` of this file and VALUE one of its items
   (spec §4.9): the item's symbol replaces the three tokens. Also `Set.VALUE`
   where `Set` is a tags set `types` injected from another module (spec §4.1
   regra 6, since 0.3.0): the item's symbol, same as a qualified use would
   write it. False for any other. */
bool isl_tag_qualified(Ctx *c, size_t i) {
    KAst *a = c->ast;
    KToken set = isl_tok(a, i), item = isl_tok(a, i + 2);
    for (size_t k = 0; k < a->nodes.len; k++) {
        const KAstNode *n = isl_node_at(a, k);
        if (n->kind != K_AST_TAGS || n->name_first + 1 != n->name_end || !k_symtab_same_name(isl_tok(a, n->name_first), set)) continue;
        Text t = { .ok = true };
        isl_put_glued(&t, a, i, i + 3);
        isl_put_str(&t, " \xe2\x86\x92 ");
        if (!tag_value(a, item, &t)) return false;
        isl_emit(c, K_ISLAND_NAME, i, &t);
        return true;
    }
    const KSymbol *s = a->symbols ? k_symbol_resolve(a->symbols, set) : NULL;
    if (s && s->kind == K_SYM_TAGS && s->origin && s->origin->ast && tags_has_item(s->origin->ast, set, item)) {
        char sym[K_DETAIL_MAX];
        size_t n = k_mangle_symbol(s, (keel_slice_char){ sizeof sym, sym });
        if (n > sizeof sym) return false;
        Text t = { .ok = true };
        isl_put_glued(&t, a, i, i + 3);
        isl_put_str(&t, " \xe2\x86\x92 ");
        isl_put(&t, sym, n);
        isl_put_str(&t, "_");
        isl_put(&t, item.ptr, item.len);
        isl_emit(c, K_ISLAND_NAME, i, &t);
        return true;
    }
    return false;
}

void isl_name_island(Ctx *c, size_t i) {
    KAst *a = c->ast;
    KToken name = isl_tok(a, i);
    const Local *l = isl_find_local(c, name);
    if (l && !l->global) return;                    /* a local, or a parameter: not a name of the module */
    Text t = { .ok = true };
    isl_put(&t, name.ptr, name.len);
    isl_put_str(&t, " \xe2\x86\x92 ");
    const KSymbol *s = k_symbol_resolve(a->symbols, name);
    if (s && (s->kind == K_SYM_CONSTANT || s->kind == K_SYM_VARIABLE || s->kind == K_SYM_FUNCTION) && s->origin) {
        if (c->check_draft_uses && !c->quiet && s->kind == K_SYM_FUNCTION &&
            draft_only_name(s->origin->ast ? s->origin->ast : a, name, false)) {
            draft_use(c, name, name);
            return;
        }
        char sym[K_DETAIL_MAX];
        size_t n = k_mangle_symbol(s, (keel_slice_char){ sizeof sym, sym });
        if (n > sizeof sym) return;
        isl_put(&t, sym, n);
    } else if (!tag_value(a, name, &t)) {
        return;
    }
    isl_emit(c, K_ISLAND_NAME, i, &t);
}

/* whether `item` is listed by the `tags` declaration of `set` in `where` */
static bool tags_has_item(const KAst *where, keel_slice_char set, keel_slice_char item) {
    for (size_t i = 0; i < where->nodes.len; i++) {
        const KAstNode *n = isl_node_at(where, i);
        if (n->kind != K_AST_TAGS || n->name_first + 1 != n->name_end || !k_symtab_same_name(isl_tok(where, n->name_first), set)) continue;
        size_t j = n->name_end;
        if (!isl_punct(where, j, "[")) continue;
        for (bool first = true; j < n->end && !isl_punct(where, j, "]"); j++) {
            if (isl_punct(where, j, "[") || isl_punct(where, j, ",")) first = true;
            else if (first && isl_ident(where, j)) {
                first = false;
                if (k_symtab_same_name(isl_tok(where, j), item)) return true;
            }
        }
    }
    return false;
}

/* The module's own name written out in full before `.IDENT` (spec §2.5): `foo.helper(2)` inside
   `module foo;`, and `main.helper(2)` inside `module main;` even though `main` is also a function.
   A function, variable or constant the module declares gets the island `foo.helper -> foo_helper`;
   returns the tokens after the first that it covers (the qualifier and the member), or 0 when
   the use is not one: a local of that name wins, and so does a member access (`x.foo.helper`). */
size_t isl_own_qualified_name(Ctx *c, size_t i) {
    KAst *a = c->ast;
    const KAstNode *mod = isl_module_node(a);
    if (!mod || mod->name_first >= mod->name_end || !isl_ident(a, i)) return 0;
    if (i > 0 && (isl_punct(a, i - 1, ".") || isl_punct(a, i - 1, "->"))) return 0;
    size_t q = mod->name_end - mod->name_first;
    for (size_t k = 0; k < q; k++)
        if (!k_symtab_same_name(isl_tok(a, i + k), isl_tok(a, mod->name_first + k))) return 0;
    if (!isl_punct(a, i + q, ".") || !isl_ident(a, i + q + 1)) return 0;
    const Local *l = isl_find_local(c, isl_tok(a, i));
    if (l && !l->global) return 0;
    KToken member = isl_tok(a, i + q + 1);
    bool declared = false;
    for (size_t k = 0; k < a->nodes.len && !declared; k++) {
        const KAstNode *d = isl_node_at(a, k);
        declared = (d->kind == K_AST_FUNCTION || d->kind == K_AST_VARIABLE || d->kind == K_AST_CONSTEXPR) &&
                   d->name_first < d->name_end && k_symtab_same_name(isl_tok(a, d->name_first), member);
    }
    const KSymbol *s = declared ? k_symbol_resolve(a->symbols, member) : NULL;
    if (!s || !s->origin || (s->kind != K_SYM_FUNCTION && s->kind != K_SYM_VARIABLE && s->kind != K_SYM_CONSTANT)) return 0;
    char sym[K_DETAIL_MAX];
    size_t n = k_mangle_symbol(s, (keel_slice_char){ sizeof sym, sym });
    if (n > sizeof sym) return 0;
    Text t = { .ok = true };
    isl_put_glued(&t, a, i, i + q + 2);
    isl_put_str(&t, " \xe2\x86\x92 ");
    isl_put(&t, sym, n);
    isl_emit(c, K_ISLAND_NAME, i, &t);
    return q + 1;
}

/* `Q.IDENT` that is not a call: a constant, a variable or a function of the
   module the qualifier names. `Q` is `qlen` tokens — an alias (1), or the
   module's own dotted name written out without `as` (spec §4.1 regra 5; `*qlen`
   of isl_module_alias_at). What the module does not export goes on as the
   qualified name, for the C compiler to validate (spec §4.4, item 3).
   Returns the tokens after `Q` that the island covers: `qlen + 1`, or
   `qlen + 3` for `Q.Set.VALUE`. */
size_t isl_qualified_name(Ctx *c, size_t i, size_t qlen, const KModule *module) {
    KAst *a = c->ast;
    size_t dot = i + qlen;   /* the '.' right after the qualifier */
    KToken member = isl_tok(a, dot + 1);
    Text t = { .ok = true };
    size_t end = dot + 2;    /* one past the member: what the island covers so far */
    const KSymbol *found = NULL;
    for (size_t k = 0; k < module->symbol_count && !found; k++)
        if (k_symtab_same_name(module->symbols[k].name, member)) found = &module->symbols[k];
    /* `Q.Set.VALUE`: the value of a set of the module, written with its level (spec §4.9) */
    if (found && found->kind == K_SYM_TAGS && module->ast && isl_punct(a, end, ".") && isl_ident(a, end + 1) &&
        tags_has_item(module->ast, member, isl_tok(a, end + 1)))
        end += 2;
    isl_put_glued(&t, a, i, end);
    isl_put_str(&t, " \xe2\x86\x92 ");
    if (found) {
        if (c->check_draft_uses && !c->quiet && found->kind == K_SYM_FUNCTION && module->ast &&
            draft_only_name(module->ast, member, true)) {
            draft_use(c, isl_tok(a, i), isl_range_text(a, (Range){i, end}));
            return qlen + 1;
        }
        char sym[K_DETAIL_MAX];
        size_t n = k_mangle_symbol(found, (keel_slice_char){ sizeof sym, sym });
        if (n > sizeof sym) return qlen + 1;
        isl_put(&t, sym, n);
        if (end == dot + 4) {
            isl_put_str(&t, "_");
            KToken item = isl_tok(a, dot + 3);
            isl_put(&t, item.ptr, item.len);
        }
    } else if (module->ast) {
        for (size_t k = 0; k < module->ast->nodes.len; k++) {
            const KAstNode *decl = isl_node_at(module->ast, k);
            if (!decl->is_public && decl->kind != K_AST_IMPORT && decl->name_first < decl->name_end &&
                k_symtab_same_name(isl_tok(module->ast, decl->name_first), member))
                return qlen + 1;
        }
        /* a value of a set of the module, written without the level of the set:
           from outside, `M.Set.VALUE` (spec §4.2, item 9) */
        if (isl_tag_of_some_set(module->ast, member)) {
            Text written = { .ok = true };
            isl_put_glued(&written, a, i, dot + 2);
            isl_diag3(c, K_DIAG_ENUM_CONSTANT_WITHOUT_TYPE, isl_tok(a, i), isl_keep(c, &written), member, (keel_slice_char){0});
            return qlen + 1;
        }
        isl_put_module_prefix(&t, module->ast);
        isl_put_str(&t, "_");
        isl_put(&t, member.ptr, member.len);
    } else {
        return qlen + 1;
    }
    isl_emit(c, K_ISLAND_NAME, i, &t);
    return end - i - 1;
}

/* ---- declarations ------------------------------------------------------ */

bool isl_is_arena(const KAst *a, const KSpecifier *spec) {
    if (spec->kind != K_SPEC_NAMED_TYPE) return false;
    const KSymbol *s = k_symbol_resolve(a->symbols, spec->type_name);
    return s && s->kind == K_SYM_TYPE && s->origin &&
           k_symtab_same_name(s->origin->name, k_diag_text("keel.arena")) &&
           k_symtab_same_name(s->name, k_diag_text("arena"));
}

/* A keel type at token `i`: its `type` island, then what it declares. Returns
   the index of the last token of the specifier. */


/* a name the body of a `later` defer reads, declared again inside: the
   cleanup at an exit from here would read this one (defer-later-shadowed) */
void isl_note_shadow(Ctx *c, KToken name) {
    KAst *a = c->ast;
    for (size_t k = 0; k < c->later_count; k++) {
        if (c->depth <= c->later[k].depth || c->later[k].shadow.len) continue;
        for (size_t j = c->later[k].body_first; j < c->later[k].body_end; j++)
            if (isl_ident(a, j) && k_symtab_same_name(isl_tok(a, j), name)) {
                c->later[k].shadow = name;
                c->later[k].shadow_depth = c->depth;
                break;
            }
    }
}

/* whether `name` is the binder of an `array` parameter of `fn`: `[size_t name]` */
bool isl_binder_of(const KAst *a, const KAstNode *fn, KToken name) {
    size_t end = fn->body_first != SIZE_MAX ? fn->body_first : fn->end;
    for (size_t j = fn->name_end; j + 3 < end; j++)
        if (isl_punct(a, j, "[") && isl_word(a, j + 1, "size_t") && k_symtab_same_name(isl_tok(a, j + 2), name) && isl_punct(a, j + 3, "]"))
            return true;
    return false;
}

/* `int fd = 3;`, `struct S *p;`: a C declaration opening a statement, read
   only far enough to find the name it declares */
bool isl_c_declares(const KAst *a, size_t i, size_t from) {
    if (!(isl_punct(a, i + 1, "=") || isl_punct(a, i + 1, ";") || isl_punct(a, i + 1, ",") || isl_punct(a, i + 1, "["))) return false;
    size_t j = i, types = 0;
    while (j > from && j + 6 > i) {
        size_t p = j - 1;
        if (isl_punct(a, p, ";") || isl_punct(a, p, "{") || isl_punct(a, p, "}")) return types > 0;
        if (isl_punct(a, p, "*")) { j = p; continue; }
        if (isl_word(a, p, "return") || isl_word(a, p, "goto") || isl_word(a, p, "case") || isl_word(a, p, "else") ||
            isl_word(a, p, "do") || isl_word(a, p, "sizeof") || isl_word(a, p, "defer"))
            return false;                                   /* a statement, not a declaration */
        if (isl_ident(a, p) || k_token_is_c_word(isl_tok(a, p))) { types++; j = p; continue; }
        return false;
    }
    return false;
}

/* As isl_c_declares, for a parameter: token i is the declarator of a parameter
   whose type keel does not read. The walk back over `*` and type words ends at
   the `(` that opens the list or at the `,` of the previous parameter. */
bool isl_c_param_declares(const KAst *a, size_t i, size_t from) {
    if (!isl_ident(a, i)) return false;
    if (!(isl_punct(a, i + 1, ",") || isl_punct(a, i + 1, ")") || isl_punct(a, i + 1, "["))) return false;
    size_t j = i, types = 0;
    while (j > from && j + 6 > i) {
        size_t p = j - 1;
        if (isl_punct(a, p, "(") || isl_punct(a, p, ",")) return types > 0;
        if (isl_punct(a, p, "*")) { j = p; continue; }
        if (isl_ident(a, p) || k_token_is_c_word(isl_tok(a, p))) { types++; j = p; continue; }
        return false;
    }
    return false;
}

size_t isl_declaration(Ctx *c, size_t i, const KSpecifier *spec, KLexer *lexer, KToken next,
                          bool signature, bool declarators) {
    KAst *a = c->ast;
    isl_check_arguments(c, spec, isl_tok(a, i));
    size_t end = isl_index_at(a, i, spec->text.ptr + spec->text.len);

    bool primitive = spec->kind == K_SPEC_NAMED_TYPE && k_primitive_name(spec->type_name);
    if (!primitive) {
        char sym[K_DETAIL_MAX];
        size_t n = SIZE_MAX;
        if (c->inst_mode) {
            /* the type as the instance reads it: the binders are its arguments */
            isl_resolution_begin(c);
            int t = isl_kt_from_home(c, a, spec->text, 0);
            const char *ks = isl_kt_symbol(c, t);
            size_t kl = strlen(ks);
            /* a C type the instance takes (`i32`, `const char`) has no island: the
               binder is written in its place by the emitter */
            bool c_type = t >= 0 && (isl_kt(c, t)->kind == KT_PRIM || (!isl_kt(c, t)->module && isl_kt(c, t)->kind != KT_MODIFIER));
            if (kl && kl < sizeof sym && !c_type) { memcpy(sym, ks, kl); n = kl; }
            isl_resolution_end(c);
        } else if (spec->kind == K_SPEC_MODIFIER) n = k_spec_symbol(spec->text, a->symbols, sym, sizeof sym);
        else {
            const KSymbol *s = k_symbol_resolve(a->symbols, spec->type_name);
            if (s && s->origin) n = k_mangle_symbol(s, (keel_slice_char){ sizeof sym, sym });
        }
        if (n <= sizeof sym) {
            Text t = { .ok = true };
            isl_put_tokens(&t, a, i, end);
            isl_put_str(&t, " \xe2\x86\x92 ");
            isl_put(&t, sym, n);
            isl_emit(c, K_ISLAND_TYPE, i, &t);
        }
    }

    if (!declarators) return end - 1;

    bool external = i > 0 && isl_word(a, i - 1, "extern");
    TKPpKind pp;
    for (KToken d = next; d.len; ) {
        KDeclarator decl;
        KToken after;
        if (!(k_token_is_punct(d, "*") || k_token_is_punct(d, "(") || k_token_is_ident(d))) break;
        if (!k_scan_declarator(lexer, d, &decl, &after, &pp) || !decl.name.len) break;
        if (decl.has_function_suffix && !decl.parenthesized) break;   /* a prototype */
        size_t at = isl_index_at(a, i, decl.name.ptr);
        if (!signature && c->depth > 0) isl_check_name(c, decl.name, false, false);
        if (!signature) isl_note_shadow(c, decl.name);
        isl_add_local(c, (Local){ .name = decl.name, .spec = *spec, .decl_at = at,
                              .pointers = decl.pointer_depth + (decl.has_array_suffix ? 1 : 0) });

        bool initialized = k_token_is_punct(after, "=");
        if (!signature && !external && !initialized && decl.pointer_depth == 0 &&
            !decl.parenthesized && isl_is_arena(a, spec) &&
            (k_token_is_punct(after, ",") || k_token_is_punct(after, ";"))) {
            Text t = { .ok = true };
            isl_put(&t, decl.name.ptr, decl.name.len);
            isl_emit(c, K_ISLAND_IMPLICIT_INIT, at, &t);
        }
        if (initialized) {
            static const char *const stops[] = { ",", ";" };
            size_t which;
            if (!c->has_target) { c->has_target = true; c->target = *spec; }
            KToken value = k_lexer_next(lexer, &pp);
            k_scan_opaque_until(lexer, value, stops, 2, &which, &after, &pp);
        }
        /* in `(T *e, M.cursor c : x)` the comma separates binders, not declarators */
        size_t before = i;     /* past the qualifiers: `(const T *e, M.cursor c : x)` */
        while (before > 0 && (isl_word(a, before - 1, "const") || isl_word(a, before - 1, "volatile"))) before--;
        bool binder = before > 0 && (isl_punct(a, before - 1, "(") || isl_punct(a, before - 1, ","));
        if (signature || binder || !k_token_is_punct(after, ",")) break;
        d = k_lexer_next(lexer, &pp);
    }
    return end - 1;
}

bool isl_c_declares(const KAst *a, size_t i, size_t from);
bool isl_binder_of(const KAst *a, const KAstNode *fn, KToken name);

/* Protocol mode (k_collect_instance_islands with proto_fn): at token i, the
   protocol parameter `Proto C x` of the function being read, or its type's
   associated name `C.assoc`. The parameter becomes a local of the concrete type;
   `C.assoc` gets the type island of what the concrete type's verb returns — the
   verb the protocol declares with that result (backend §5.19, rules 2 and 3).
   *next is the token after what was read. */
bool isl_proto_param(Ctx *c, size_t i, size_t *next) {
    KAst *a = c->ast;
    const KAstNode *fn = c->fn;
    if (!fn || fn->kind != K_AST_FUNCTION) return false;
    Param p[K_PARAMS_MAX];
    size_t np = isl_params_of(a, fn, p, K_PARAMS_MAX, NULL);
    if (np == SIZE_MAX || !np || !p[0].is_protocol) return false;
    size_t base = p[0].role != K_ROLE_NONE ? p[0].first + 1 : p[0].first;
    /* the alias is optional (spec §4.14): `Proto C x`, or `Proto x`, whose type is the
       concrete one with no name for it (`IndexPtr items`, spec §4.14 example) */
    bool alias = base + 3 == p[0].end && isl_ident(a, base + 1) && isl_ident(a, base + 2);
    bool bare = base + 2 == p[0].end && isl_ident(a, base + 1);
    if (!alias && !bare) return false;
    size_t name_at = alias ? base + 2 : base + 1;
    KToken binder = alias ? isl_tok(a, base + 1) : (KToken){0};
    if (i == base) {
        Local l = { .name = isl_tok(a, name_at), .decl_at = name_at, .depth = c->depth };
        if (c->proto_array) {
            /* an `array` of one dimension, its extent by the binder (backend §5.18) */
            l.rank = 1;
            l.pointers = 1;
            l.element = (keel_slice_char){ strlen(c->inst_types[1].symbol), c->inst_types[1].symbol };
            l.dims = k_diag_text("[size_t N]");
            Text d = { .ok = true };
            isl_put(&d, l.name.ptr, l.name.len);
            isl_put_str(&d, " [size_t N]");
            isl_emit(c, K_ISLAND_ARRAY, name_at, &d);
        } else {
            if (alias) l.spec = (KSpecifier){ .kind = K_SPEC_MODIFIER, .modifier_name = binder, .text = binder };
            l.proto_param = true;
            l.pointers = c->proto_byref ? 1 : 0;
        }
        isl_add_local(c, l);
        *next = name_at + 1;
        return true;
    }
    if (alias && i < fn->name_first && k_symtab_same_name(isl_tok(a, i), binder) && isl_punct(a, i + 1, ".") && isl_ident(a, i + 2)) {
        KProtocolDecl pd;
        if (!isl_protocol_decl(c, a, p[0].base, &pd, 0)) return false;
        const KProtocolVerb *v = isl_verb_for_return(a, fn, &pd);
        if (!v) return false;
        Sig vs = isl_find_verb(c->proto_own, v->name, v->arity);
        if (!vs.found) return false;
        isl_resolution_begin(c);
        int t = isl_ret_type(c, c->proto_own, vs.fn, 0);
        const char *sym = isl_kt_symbol(c, t);
        Text d = { .ok = true };
        isl_put_glued(&d, a, i, i + 3);
        isl_put_str(&d, " \xe2\x86\x92 ");
        isl_put_str(&d, sym);
        if (*sym) isl_emit(c, K_ISLAND_TYPE, i, &d);
        isl_resolution_end(c);
        *next = i + 3;
        return true;
    }
    return false;
}
