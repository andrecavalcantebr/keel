/*
   FILE: use_paths.k
   DESC: The header of a symbol another module owns: the
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/use_paths.k — the header of a symbol another module owns: the
 * imported module's, or an instance's (backend §4.3.2, rules 2, 3 and 4). Split
 * from uses.k, whose rename of a use (Detail, detail_of) this does not need: a
 * self-contained "which header does this symbol live in" library that
 * forward_decls, h_type_includes, use_includes, h_body_includes, type_h_includes
 * and instance_type_includes (uses.k) share. No I/O, no allocation. */
module emit.use_paths;
import emit.common;
import emit.shared;
import emit.mangle;
import emit.generic;
import emit.writer;
import_c <string.h>;
import_c "engine/emit/emit_types.h";
import_c "engine/names.h";
import_c "engine/symtab.h";

/* ---- the includes (rule 3, section 1; rule 4) ---- */

priv bool prefix_of(const char *sym, size_t len, const char *p, size_t plen) {
    return len == plen ? memcmp(sym, p, plen) == 0 : len > plen && memcmp(sym, p, plen) == 0 && sym[plen] == '_';
}

/* One module identity for an explicit owner, a direct import, the current
 * module and a transitive import. The longest matching mangled prefix wins. */
priv void consider_module(keel_slice_char mod, const char *sym, size_t len,
                            size_t *best, char *best_name, size_t *best_len) {
    if (!mod.len || mod.len > NAME_CAP || emit.shared.is_keel(mod)) return;
    char mangled[NAME_CAP];
    size_t ml = emit.mangle.module_name(mod, (keel_slice_char){ sizeof mangled, mangled });
    if (ml > sizeof mangled || ml <= *best || !prefix_of(sym, len, mangled, ml)) return;
    *best = ml;
    *best_len = mod.len;
    memcpy(best_name, mod.ptr, mod.len);
}

/* the instance of the closure the symbol belongs to (the longest), or -1 */
priv int instance_of(const KAst *ast, const char *sym, size_t len) {
    int best = -1;
    size_t best_len = 0;
    for (size_t c = 0; c < ast->closure.len; c++) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, c);
        if (k->kind != K_CLOSURE_INSTANCE && k->kind != K_CLOSURE_PROTOCOL_FUNCTION) continue;
        if (prefix_of(sym, len, k->symbol, k->symbol_len) && k->symbol_len > best_len) { best = (int)c; best_len = k->symbol_len; }
        /* the unit of a module instance (`keel_routine_ag2_Ag_seq`) */
        char unit[NAME_CAP];
        keel_slice_char file_symbol = emit_instances_closure_file_symbol(ast, k, unit, sizeof unit);
        if (file_symbol.ptr == unit && prefix_of(sym, len, unit, file_symbol.len) && file_symbol.len > best_len)
            { best = (int)c; best_len = file_symbol.len; }
    }
    return best;
}

/* the dotted name of an import node, into buf */
priv keel_slice_char import_name(const KAst *ast, const KAstNode *n, char *buf, size_t cap) {
    size_t len = 0;
    for (size_t j = n->name_first; j < n->name_end; j++) {
        KToken t = emit.shared.tok(ast, j);
        if (len + t.len > cap) return (keel_slice_char){ 0 };
        memcpy(buf + len, t.ptr, t.len);
        len += t.len;
    }
    return (keel_slice_char){ len, buf };
}

/* The symbol of the protocol-function instance a verb symbol belongs to: the verbs of
 * `keel_slice_of_keel_array_i16` are `..of`, `..of1` and `..of2` (the arity digits
 * follow the verb), and all live in the instance's one header. The instance's symbol,
 * or the symbol itself when no protocol function of the closure matches. */
priv const char *proto_family(const KAst *ast, const char *sym, size_t len, size_t *out_len) {
    for (size_t c = 0; c < ast->closure.len; c++) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, c);
        if (k->kind != K_CLOSURE_PROTOCOL_FUNCTION || k->symbol_len > len) continue;
        size_t i = 0;
        while (i < k->symbol_len && sym[i] == k->symbol[i]) i++;
        if (i == k->symbol_len && len == i) break;                       /* the instance's own symbol */
        size_t j = i;
        while (j < len && sym[j] >= '0' && sym[j] <= '9') j++;
        if (j > i && sym[i - 1] != '_' && len - j == k->symbol_len - i && memcmp(sym + j, k->symbol + i, len - j) == 0) {
            *out_len = k->symbol_len;
            return k->symbol;
        }
    }
    *out_len = len;
    return sym;
}

/* The header of an instance of the closure of `ast` that `sym` names, or 0: the instance emitter reads the
 * generic module's tree, whose own closure is empty, and asks the user's (`inst->user`) for the instances
 * the generic's body names through its binders (`pair.pair K V` -> `r3_pair_i32_i64`). */
size_t header_of_instance(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap) {
    int c = instance_of(ast, sym, len);
    if (c < 0) return 0;
    const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, (size_t)c);
    if (!k->module) return 0;
    char unit[NAME_CAP];
    keel_slice_char file_symbol = emit_instances_closure_file_symbol(ast, k, unit, sizeof unit);
    size_t pl = emit.mangle.instance_path(k->module->name, file_symbol, ext,
                                       (keel_slice_char){ cap, path });
    return pl <= cap ? pl : 0;
}

/* the modules a file reaches: the ones it imports, and what those import (spec §4.1, rule 8),
 * nearest first; the number written into `seen` */
priv size_t reachable_modules(const KAst *ast, const KModule **seen, size_t cap) {
    size_t ns = 0;
    for (size_t at = 0; ; at++) {
        const KAst *from = at == 0 ? ast : seen[at - 1]->ast;
        for (size_t i = 0; from && from->symbols && i < from->symbols->len && ns < cap; i++) {
            const KSymbol *q = keel_buffer_KSymbol_ptr(from->symbols, i);
            if (q->kind != K_SYM_MODULE || !q->origin) continue;
            bool dup = false;
            for (size_t k = 0; k < ns; k++) if (seen[k] == q->origin) dup = true;
            if (!dup) seen[ns++] = q->origin;
        }
        if (at >= ns) return ns;
    }
}

/* whether the module declares a type with the name `t` */
priv bool declares_type(const KAst *ast, KToken t) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_TYPE || n->name_first >= n->name_end) continue;
        KToken d = emit.shared.tok(ast, n->name_first);
        if (d.len == t.len && memcmp(d.ptr, t.ptr, t.len) == 0) return true;
    }
    return false;
}

/* `struct <tag>` or `union <tag>`, when the declaration `n` of module `mod` is a `typedef` whose
 * declarator names the aggregate itself (`typedef struct { … } P;`, `typedef struct P P;`);
 * 0 for a pointer, an array, a scalar, an enum, or an instance */
priv size_t aggregate_of(const KAst *ast, keel_slice_char mod, const KAstNode *n, char *out, size_t cap) {
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(ast, n->first)) ? 1 : 0);
    if (k + 3 >= n->end || !emit.shared.text_is(emit.shared.tok(ast, k), "typedef")) return 0;
    KToken word = emit.shared.tok(ast, k + 1), tag = emit.shared.tok(ast, k + 2);
    if (!emit.shared.text_is(word, "struct") && !emit.shared.text_is(word, "union")) return 0;
    /* the declarator is the bare name: what comes before it is the `}`, the tag or a comma */
    KToken before = emit.shared.tok(ast, n->name_first - 1), after = emit.shared.tok(ast, n->name_first + 1);
    if (!emit.shared.text_is(before, "}") && !emit.shared.text_is(before, ",") && n->name_first != k + 3) return 0;
    if (!emit.shared.text_is(after, ";") && !emit.shared.text_is(after, ",")) return 0;
    bool renamed = true;
    if (emit.shared.text_is(tag, "{")) {
        /* the tag of a struct without one is the first declarator's name (backend §2.1, rule 6) */
        const KAstNode *first = n;
        for (size_t q = 0; q < ast->nodes.len; q++) {
            const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, q);
            if (d->first == n->first && d->name_first < d->name_end) { first = d; break; }
        }
        tag = emit.shared.tok(ast, first->name_first);
    } else {
        renamed = declares_type(ast, tag);   /* a tag of C keeps its name */
    }
    if (word.len + 1 > cap) return 0;
    memcpy(out, word.ptr, word.len);
    out[word.len] = ' ';
    size_t at = word.len + 1;
    if (!renamed) {
        if (at + tag.len > cap) return 0;
        memcpy(out + at, tag.ptr, tag.len);
        return at + tag.len;
    }
    size_t tl = emit.mangle.decl(mod, (keel_slice_char){ tag.len, (char *)tag.ptr }, true, (keel_slice_char){ cap - at, out + at });
    return tl <= cap - at ? at + tl : 0;
}

/* The scalar behind a `typedef` of module `m`, as the declaration ahead repeats it (`u32`, for
 * `typedef u32 s3_Id;`; C takes the same `typedef` twice since C11), or 0: an enum, an array, a
 * function, a type of C that is not a primitive one, or a name of the language. A `typedef` of
 * another one of the same module (`typedef Id Key;`) goes down the chain, at most `depth` links. */
priv size_t alias_of(const KAst *m, keel_slice_char mod, const KAstNode *n, char *out, size_t cap, int depth) {
    size_t k = n->first + (emit.shared.is_visibility(emit.shared.tok(m, n->first)) ? 1 : 0);
    if (!emit.shared.text_is(emit.shared.tok(m, k), "typedef") || n->name_first < k + 2) return 0;
    if (!emit.shared.text_is(emit.shared.tok(m, n->name_first + 1), ";")) return 0;   /* `Id v[4]`, `A, B` */
    size_t at = 0;
    for (size_t j = ++k; j < n->name_first; j++) {
        KToken t = emit.shared.tok(m, j);
        keel_slice_char word = { t.len, (char *)t.ptr };
        static const char *const PLAIN[] = { "*", "const", "volatile", "signed", "unsigned", "short", "int", "long", "float", "double" };
        bool plain = names_primitive(word) != NULL;
        for (size_t q = 0; q < sizeof PLAIN / sizeof *PLAIN && !plain; q++) plain = emit.shared.text_is(t, PLAIN[q]);
        if (!plain) {
            if (n->name_first != k + 1 || depth == 0) return 0;   /* only the bare name of another `typedef` */
            for (size_t q = 0; q < m->nodes.len; q++) {
                const KAstNode *d = keel_buffer_KAstNode_ptr(&m->nodes, q);
                if (d->kind != K_AST_TYPE || d == n || d->name_first >= d->name_end) continue;
                KToken x = emit.shared.tok(m, d->name_first);
                if (x.len != t.len || memcmp(x.ptr, t.ptr, t.len) != 0) continue;
                size_t al = aggregate_of(m, mod, d, out, cap);
                return al ? al : alias_of(m, mod, d, out, cap, depth - 1);
            }
            return 0;
        }
        if (at + t.len + 1 > cap) return 0;
        if (at) out[at++] = ' ';
        memcpy(out + at, t.ptr, t.len);
        at += t.len;
    }
    return at;
}

/* What the declaration ahead of the type `sym` writes before its name: the aggregate behind it
 * (`struct geom_Point`, for `typedef struct geom_Point geom_Point;`), or the scalar (`u32`), or 0 when
 * C has none for it (an enum): a type held only by pointer takes that declaration, and not the
 * include of its .type.h (backend §4.3.2, rule 2). */
size_t declared_ahead(const KAst *ast, const char *sym, size_t len, char *out, size_t cap) {
    for (size_t c = 0; c < ast->closure.len; c++) {   /* an instance of a modifier is a struct with its own symbol */
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, c);
        if (k->kind != K_CLOSURE_INSTANCE || !k->modifier.len || k->symbol_len != len || memcmp(k->symbol, sym, len) != 0) continue;
        if (len + 7 > cap) return 0;
        memcpy(out, "struct ", 7);
        memcpy(out + 7, sym, len);
        return len + 7;
    }
    const KModule *mods[65];
    char own_buf[NAME_CAP];
    KModule self = { .name = import_name(ast, keel_buffer_KAstNode_ptr(&ast->nodes, ast->module), own_buf, sizeof own_buf), .ast = ast };
    mods[0] = &self;
    size_t nm = 1 + reachable_modules(ast, mods + 1, 64);
    for (size_t q = 0; q < nm; q++) {
        const KAst *m = mods[q]->ast;
        char ms[NAME_CAP];
        size_t ml = m && mods[q]->name.len ? emit.mangle.module_name(mods[q]->name, (keel_slice_char){ sizeof ms, ms }) : 0;
        if (!ml || ml > sizeof ms || !prefix_of(sym, len, ms, ml)) continue;
        for (size_t k = 0; k < m->nodes.len; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&m->nodes, k);
            if (n->kind != K_AST_TYPE || n->name_first >= n->name_end || emit.generic.generic_out(m, n)) continue;
            KToken t = emit.shared.tok(m, n->name_first);
            ml = emit.mangle.decl(mods[q]->name, (keel_slice_char){ t.len, (char *)t.ptr }, true, (keel_slice_char){ sizeof ms, ms });
            if (ml == len && memcmp(ms, sym, len) == 0) {
                size_t al = aggregate_of(m, mods[q]->name, n, out, cap);
                return al ? al : alias_of(m, mods[q]->name, n, out, cap, 8);
            }
        }
    }
    return 0;
}

/* The header a symbol of another module lives in, with extension `ext`: its
 * instance's, or the imported module's whose symbol prefixes it (the longest).
 * Its length in path, 0 when none (the prelude's names are everywhere). */
size_t header_of_module(const KAst *ast, const KModule *owner, const char *sym, size_t len,
                             const char *ext, char *path, size_t cap) {
    int c = instance_of(ast, sym, len);
    if (c >= 0) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, (size_t)c);
        if (!k->module) return 0;
        char unit[NAME_CAP];
        keel_slice_char file_symbol = emit_instances_closure_file_symbol(ast, k, unit, sizeof unit);
        size_t pl = emit.mangle.instance_path(k->module->name, file_symbol, ext,
                                           (keel_slice_char){ cap, path });
        return pl <= cap ? pl : 0;
    }
    size_t best = 0;
    char name_buf[NAME_CAP], best_name[NAME_CAP];
    size_t best_len = 0;
    if (owner) consider_module(owner->name, sym, len, &best, best_name, &best_len);
    bool known_owner = best != 0;
    for (size_t k = 0; !known_owner && k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_IMPORT) continue;
        keel_slice_char name = import_name(ast, n, name_buf, sizeof name_buf);
        consider_module(name, sym, len, &best, best_name, &best_len);
    }
    /* the module itself: an instance reaches the generic's share (backend §4.4.1, rule 4) */
    const KAstNode *mn = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    keel_slice_char own = import_name(ast, mn, name_buf, sizeof name_buf);
    if (!known_owner) consider_module(own, sym, len, &best, best_name, &best_len);
    if (!best) {
        /* spec §4.1 regra 8: the symbol's module may be only transitively
           imported — walk the closure of this file's own direct imports
           (same flattening module_alias uses for the parser's own
           resolution, parser/islands.k: grow the worklist as each level
           turns up new modules) and match the mangled prefix the same way
           the direct-imports loop above does. */
        const KModule *seen[64];
        size_t ns = reachable_modules(ast, seen, 64);
        for (size_t k = 0; k < ns; k++) consider_module(seen[k]->name, sym, len, &best, best_name, &best_len);
    }
    if (!best) return 0;
    /* a generic module's symbol that none of its declarations has: one of its instances */
    const KModule *gm = known_owner ? owner : NULL;
    for (size_t i = 0; ast->symbols && i < ast->symbols->len && !gm; i++) {
        const KSymbol *q = keel_buffer_KSymbol_ptr(ast->symbols, i);
        if (q->kind == K_SYM_MODULE && q->origin && q->origin->ast && q->origin->name.len == best_len &&
            memcmp(q->origin->name.ptr, best_name, best_len) == 0) gm = q->origin;
    }
    if (!gm && own.len && best_len == own.len && memcmp(best_name, own.ptr, own.len) == 0) {
        /* the module itself: its generic tree is this one */
        static KModule self;
        self = (KModule){ .name = own, .ast = ast };
        gm = &self;
    }
    if (gm && emit.generic.module_is_generic(gm->ast)) {
        bool share = false;
        for (size_t k = 0; k < gm->symbol_count && !share; k++) {
            char ms[NAME_CAP];
            size_t ml = names_mangle(&gm->symbols[k], (keel_slice_char){ sizeof ms, ms });
            share = ml == len && memcmp(ms, sym, len) == 0;
        }
        for (size_t k = 0; gm->ast == ast && k < ast->nodes.len && !share; k++) {   /* the module's own share */
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            if (n->name_first >= n->name_end || emit.generic.generic_out(ast, n)) continue;
            char ms[NAME_CAP];
            KToken t = emit.shared.tok(ast, n->name_first);
            size_t ml = emit.mangle.decl(own, (keel_slice_char){ t.len, (char *)t.ptr }, n->kind == K_AST_TYPE || n->kind == K_AST_TAGS,
                                      (keel_slice_char){ sizeof ms, ms });
            share = ml == len && memcmp(ms, sym, len) == 0;
        }
        if (!share) {
            size_t fl;
            const char *fam = proto_family(ast, sym, len, &fl);
            size_t pl = emit.mangle.instance_path((keel_slice_char){ best_len, best_name }, (keel_slice_char){ fl, (char *)fam }, ext,
                                               (keel_slice_char){ cap, path });
            return pl <= cap ? pl : 0;
        }
    }
    size_t pl = emit.mangle.path((keel_slice_char){ best_len, best_name }, ext, (keel_slice_char){ cap, path });
    return pl <= cap ? pl : 0;
}

size_t header_of(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap) {
    return header_of_module(ast, NULL, sym, len, ext, path, cap);
}

void raw_include(Emit *e, const char *path, size_t len) {
    emit.writer.raw(&e->w, (keel_slice_char){ 10, (char *)"#include \"" });
    emit.writer.raw(&e->w, (keel_slice_char){ len, (char *)path });
    emit.writer.raw(&e->w, (keel_slice_char){ 2, (char *)"\"\n" });
}

bool add_include(Includes *s, const char *path, size_t len) {
    for (size_t k = 0; k < s->n; k++) if (s->len[k] == len && memcmp(s->path[k], path, len) == 0) return true;
    if (s->n == MAX_INCLUDES) return false;
    memcpy(s->path[s->n], path, len);
    s->len[s->n++] = len;
    return true;
}


/* .h, section 1: the .type.h of each type of another module a public signature
 * takes by value, in the order of the first use (codegen design E2) */
/* the generic's own .type.h, which an instance's .h includes ahead (emit/core.k) */
size_t own_type_path(const Emit *e, char *path, size_t cap) {
    if (!e->inst) return 0;
    size_t pl = emit.mangle.path(e->module, ".type.h", (keel_slice_char){ cap, path });
    return pl <= cap ? pl : 0;
}

/* the place of the import whose module prefixes `sym` (the longest), among the
 * imports in the order written; one past the last when none does */
size_t import_rank(const KAst *ast, const char *sym, size_t len) {
    size_t rank = 1, best = SIZE_MAX, best_len = 0;
    char name_buf[NAME_CAP];
    /* the module itself first: its line comes before the imports */
    const KAstNode *mn = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    keel_slice_char own = import_name(ast, mn, name_buf, sizeof name_buf);
    if (own.len) {
        char ms[NAME_CAP];
        size_t ml = emit.mangle.module_name(own, (keel_slice_char){ sizeof ms, ms });
        if (ml <= sizeof ms && prefix_of(sym, len, ms, ml)) { best = 0; best_len = ml; }
    }
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_IMPORT) continue;
        keel_slice_char name = import_name(ast, n, name_buf, sizeof name_buf);
        char ms[NAME_CAP];
        size_t ml = name.len ? emit.mangle.module_name(name, (keel_slice_char){ sizeof ms, ms }) : 0;
        if (ml && ml <= sizeof ms && prefix_of(sym, len, ms, ml) && ml > best_len) { best = rank; best_len = ml; }
        rank++;
    }
    return best == SIZE_MAX ? rank : best;
}

/* an argument of the instance being written that is a C type (`i32`, `const char`):
 * no module, so no header of keel */
bool plain_arg(const Emit *e, const char *sym, size_t len) {
    for (size_t k = 0; e->inst && k < e->inst->argc; k++)
        if (!e->inst->arg_module[k].len && e->inst->arg[k].len == len && memcmp(e->inst->arg[k].ptr, sym, len) == 0) return true;
    return false;
}

/* an argument of the instance being written that is itself an instance: its header */
size_t arg_header(const Emit *e, const char *sym, size_t len, const char *ext, char *path, size_t cap) {
    for (size_t k = 0; e->inst && k < e->inst->argc; k++) {
        keel_slice_char a = e->inst->arg[k];
        if (!e->inst->arg_module[k].len || a.len != len || memcmp(a.ptr, sym, len) != 0) continue;
        size_t pl = emit.mangle.instance_path(e->inst->arg_module[k], k_emit_arg_file(e->inst, k), ext, (keel_slice_char){ cap, path });
        if (emit_instances_binder_use(e, k) == 2) return SIZE_MAX;   /* the instance's own .type.h includes it */
        return pl <= cap ? pl : 0;
    }
    return 0;
}

/* whether `sym` is the instance being written, or one of its verbs */
bool own_instance(const Emit *e, const char *sym, size_t len) {
    return e->inst && (prefix_of(sym, len, e->inst->symbol.ptr, e->inst->symbol.len) ||
                       (e->inst->unit_len && prefix_of(sym, len, e->inst->unit_buf, e->inst->unit_len)) ||
                       emit.common.own_declaration(e, sym, len));
}

/* whether `sym` is the symbol of a `tags` set: an `enum`, which C cannot declare ahead
 * (`typedef struct X X;` would name another type), so a pointer to it needs the definition */
bool sym_is_tags_named(const KAst *ast, const char *sym, size_t len, const char *written, size_t wlen) {
    /* the written name (`corot.Status`) may be known to the table only qualified */
    const KSymbol *w = written && ast->symbols ? names_resolve(ast->symbols, (keel_slice_char){ wlen, (char *)written }) : NULL;
    if (w && w->kind == K_SYM_TAGS) return true;
    for (size_t i = 0; ast->symbols && i < ast->symbols->len; i++) {
        const KSymbol *s = keel_buffer_KSymbol_ptr(ast->symbols, i);
        char ms[NAME_CAP];
        if (s->kind != K_SYM_TAGS) continue;
        size_t ml = names_mangle(s, (keel_slice_char){ sizeof ms, ms });
        if (ml == len && memcmp(ms, sym, len) == 0) return true;
    }
    return false;
}
