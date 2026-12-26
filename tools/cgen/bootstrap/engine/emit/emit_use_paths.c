/* emit/emit_use_paths.c — generated from emit/use_paths.k by cgen, C11 profile. */
#include "emit/emit_use_paths.h"
#include "emit/emit_common.h"
#include "emit/emit_generic.h"
#include "emit/emit_mangle.h"
#include "emit/emit_shared.h"
#include "emit/emit_writer.h"
#line 1 "emit/use_paths.k"


























static bool emit_use_paths_prefix_of(const char *sym, size_t len, const char *p, size_t plen) {
    return len == plen ? memcmp(sym, p, plen) == 0 : len > plen && memcmp(sym, p, plen) == 0 && sym[plen] == '_';
}



static void emit_use_paths_consider_module(keel_slice_char mod, const char *sym, size_t len,
                            size_t *best, char *best_name, size_t *best_len) {
    if (!mod.len || mod.len > NAME_CAP || emit_shared_is_keel(mod)) return;
    char mangled[NAME_CAP];
    size_t ml = emit_mangle_module_name(mod, (keel_slice_char){ sizeof mangled, mangled });
    if (ml > sizeof mangled || ml <= *best || !emit_use_paths_prefix_of(sym, len, mangled, ml)) return;
    *best = ml;
    *best_len = mod.len;
    memcpy(best_name, mod.ptr, mod.len);
}


static int emit_use_paths_instance_of(const KAst *ast, const char *sym, size_t len) {
    int best = -1;
    size_t best_len = 0;
    for (size_t c = 0; c < ast->closure.len; c++) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, c);
        if (k->kind != K_CLOSURE_INSTANCE && k->kind != K_CLOSURE_PROTOCOL_FUNCTION) continue;
        if (emit_use_paths_prefix_of(sym, len, k->symbol, k->symbol_len) && k->symbol_len > best_len) { best = (int)c; best_len = k->symbol_len; }

        char unit[NAME_CAP];
        keel_slice_char file_symbol = emit_instances_closure_file_symbol(ast, k, unit, sizeof unit);
        if (file_symbol.ptr == unit && emit_use_paths_prefix_of(sym, len, unit, file_symbol.len) && file_symbol.len > best_len)
            { best = (int)c; best_len = file_symbol.len; }
    }
    return best;
}


static keel_slice_char emit_use_paths_import_name(const KAst *ast, const KAstNode *n, char *buf, size_t cap) {
    size_t len = 0;
    for (size_t j = n->name_first; j < n->name_end; j++) {
        KToken t = emit_shared_tok(ast, j);
        if (len + t.len > cap) return (keel_slice_char){ 0 };
        memcpy(buf + len, t.ptr, t.len);
        len += t.len;
    }
    return (keel_slice_char){ len, buf };
}





static const char *emit_use_paths_proto_family(const KAst *ast, const char *sym, size_t len, size_t *out_len) {
    for (size_t c = 0; c < ast->closure.len; c++) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, c);
        if (k->kind != K_CLOSURE_PROTOCOL_FUNCTION || k->symbol_len > len) continue;
        size_t i = 0;
        while (i < k->symbol_len && sym[i] == k->symbol[i]) i++;
        if (i == k->symbol_len && len == i) break;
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




size_t emit_use_paths_header_of_instance(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap) {
    int c = emit_use_paths_instance_of(ast, sym, len);
    if (c < 0) return 0;
    const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, (size_t)c);
    if (!k->module) return 0;
    char unit[NAME_CAP];
    keel_slice_char file_symbol = emit_instances_closure_file_symbol(ast, k, unit, sizeof unit);
    size_t pl = emit_mangle_instance_path(k->module->name, file_symbol, ext,
                                       (keel_slice_char){ cap, path });
    return pl <= cap ? pl : 0;
}



static size_t emit_use_paths_reachable_modules(const KAst *ast, const KModule **seen, size_t cap) {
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


static bool emit_use_paths_declares_type(const KAst *ast, KToken t) {
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_TYPE || n->name_first >= n->name_end) continue;
        KToken d = emit_shared_tok(ast, n->name_first);
        if (d.len == t.len && memcmp(d.ptr, t.ptr, t.len) == 0) return true;
    }
    return false;
}




static size_t emit_use_paths_aggregate_of(const KAst *ast, keel_slice_char mod, const KAstNode *n, char *out, size_t cap) {
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(ast, n->first)) ? 1 : 0);
    if (k + 3 >= n->end || !emit_shared_text_is(emit_shared_tok(ast, k), "typedef")) return 0;
    KToken word = emit_shared_tok(ast, k + 1), tag = emit_shared_tok(ast, k + 2);
    if (!emit_shared_text_is(word, "struct") && !emit_shared_text_is(word, "union")) return 0;

    KToken before = emit_shared_tok(ast, n->name_first - 1), after = emit_shared_tok(ast, n->name_first + 1);
    if (!emit_shared_text_is(before, "}") && !emit_shared_text_is(before, ",") && n->name_first != k + 3) return 0;
    if (!emit_shared_text_is(after, ";") && !emit_shared_text_is(after, ",")) return 0;
    bool renamed = true;
    if (emit_shared_text_is(tag, "{")) {

        const KAstNode *first = n;
        for (size_t q = 0; q < ast->nodes.len; q++) {
            const KAstNode *d = keel_buffer_KAstNode_ptr(&ast->nodes, q);
            if (d->first == n->first && d->name_first < d->name_end) { first = d; break; }
        }
        tag = emit_shared_tok(ast, first->name_first);
    } else {
        renamed = emit_use_paths_declares_type(ast, tag);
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
    size_t tl = emit_mangle_decl(mod, (keel_slice_char){ tag.len, (char *)tag.ptr }, true, (keel_slice_char){ cap - at, out + at });
    return tl <= cap - at ? at + tl : 0;
}





static size_t emit_use_paths_alias_of(const KAst *m, keel_slice_char mod, const KAstNode *n, char *out, size_t cap, int depth) {
    size_t k = n->first + (emit_shared_is_visibility(emit_shared_tok(m, n->first)) ? 1 : 0);
    if (!emit_shared_text_is(emit_shared_tok(m, k), "typedef") || n->name_first < k + 2) return 0;
    if (!emit_shared_text_is(emit_shared_tok(m, n->name_first + 1), ";")) return 0;
    size_t at = 0;
    for (size_t j = ++k; j < n->name_first; j++) {
        KToken t = emit_shared_tok(m, j);
        keel_slice_char word = { t.len, (char *)t.ptr };
        static const char *const PLAIN[] = { "*", "const", "volatile", "signed", "unsigned", "short", "int", "long", "float", "double" };
        bool plain = names_primitive(word) != NULL;
        for (size_t q = 0; q < sizeof PLAIN / sizeof *PLAIN && !plain; q++) plain = emit_shared_text_is(t, PLAIN[q]);
        if (!plain) {
            if (n->name_first != k + 1 || depth == 0) return 0;
            for (size_t q = 0; q < m->nodes.len; q++) {
                const KAstNode *d = keel_buffer_KAstNode_ptr(&m->nodes, q);
                if (d->kind != K_AST_TYPE || d == n || d->name_first >= d->name_end) continue;
                KToken x = emit_shared_tok(m, d->name_first);
                if (x.len != t.len || memcmp(x.ptr, t.ptr, t.len) != 0) continue;
                size_t al = emit_use_paths_aggregate_of(m, mod, d, out, cap);
                return al ? al : emit_use_paths_alias_of(m, mod, d, out, cap, depth - 1);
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





size_t emit_use_paths_declared_ahead(const KAst *ast, const char *sym, size_t len, char *out, size_t cap) {
    for (size_t c = 0; c < ast->closure.len; c++) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, c);
        if (k->kind != K_CLOSURE_INSTANCE || !k->modifier.len || k->symbol_len != len || memcmp(k->symbol, sym, len) != 0) continue;
        if (len + 7 > cap) return 0;
        memcpy(out, "struct ", 7);
        memcpy(out + 7, sym, len);
        return len + 7;
    }
    const KModule *mods[65];
    char own_buf[NAME_CAP];
    KModule self = { .name = emit_use_paths_import_name(ast, keel_buffer_KAstNode_ptr(&ast->nodes, ast->module), own_buf, sizeof own_buf), .ast = ast };
    mods[0] = &self;
    size_t nm = 1 + emit_use_paths_reachable_modules(ast, mods + 1, 64);
    for (size_t q = 0; q < nm; q++) {
        const KAst *m = mods[q]->ast;
        char ms[NAME_CAP];
        size_t ml = m && mods[q]->name.len ? emit_mangle_module_name(mods[q]->name, (keel_slice_char){ sizeof ms, ms }) : 0;
        if (!ml || ml > sizeof ms || !emit_use_paths_prefix_of(sym, len, ms, ml)) continue;
        for (size_t k = 0; k < m->nodes.len; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&m->nodes, k);
            if (n->kind != K_AST_TYPE || n->name_first >= n->name_end || emit_generic_generic_out(m, n)) continue;
            KToken t = emit_shared_tok(m, n->name_first);
            ml = emit_mangle_decl(mods[q]->name, (keel_slice_char){ t.len, (char *)t.ptr }, true, (keel_slice_char){ sizeof ms, ms });
            if (ml == len && memcmp(ms, sym, len) == 0) {
                size_t al = emit_use_paths_aggregate_of(m, mods[q]->name, n, out, cap);
                return al ? al : emit_use_paths_alias_of(m, mods[q]->name, n, out, cap, 8);
            }
        }
    }
    return 0;
}




size_t emit_use_paths_header_of_module(const KAst *ast, const KModule *owner, const char *sym, size_t len,
                             const char *ext, char *path, size_t cap) {
    int c = emit_use_paths_instance_of(ast, sym, len);
    if (c >= 0) {
        const KClosure *k = keel_buffer_KClosure_ptr(&ast->closure, (size_t)c);
        if (!k->module) return 0;
        char unit[NAME_CAP];
        keel_slice_char file_symbol = emit_instances_closure_file_symbol(ast, k, unit, sizeof unit);
        size_t pl = emit_mangle_instance_path(k->module->name, file_symbol, ext,
                                           (keel_slice_char){ cap, path });
        return pl <= cap ? pl : 0;
    }
    size_t best = 0;
    char name_buf[NAME_CAP], best_name[NAME_CAP];
    size_t best_len = 0;
    if (owner) emit_use_paths_consider_module(owner->name, sym, len, &best, best_name, &best_len);
    bool known_owner = best != 0;
    for (size_t k = 0; !known_owner && k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_IMPORT) continue;
        keel_slice_char name = emit_use_paths_import_name(ast, n, name_buf, sizeof name_buf);
        emit_use_paths_consider_module(name, sym, len, &best, best_name, &best_len);
    }

    const KAstNode *mn = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    keel_slice_char own = emit_use_paths_import_name(ast, mn, name_buf, sizeof name_buf);
    if (!known_owner) emit_use_paths_consider_module(own, sym, len, &best, best_name, &best_len);
    if (!best) {






        const KModule *seen[64];
        size_t ns = emit_use_paths_reachable_modules(ast, seen, 64);
        for (size_t k = 0; k < ns; k++) emit_use_paths_consider_module(seen[k]->name, sym, len, &best, best_name, &best_len);
    }
    if (!best) return 0;

    const KModule *gm = known_owner ? owner : NULL;
    for (size_t i = 0; ast->symbols && i < ast->symbols->len && !gm; i++) {
        const KSymbol *q = keel_buffer_KSymbol_ptr(ast->symbols, i);
        if (q->kind == K_SYM_MODULE && q->origin && q->origin->ast && q->origin->name.len == best_len &&
            memcmp(q->origin->name.ptr, best_name, best_len) == 0) gm = q->origin;
    }
    if (!gm && own.len && best_len == own.len && memcmp(best_name, own.ptr, own.len) == 0) {

        static KModule self;
        self = (KModule){ .name = own, .ast = ast };
        gm = &self;
    }
    if (gm && emit_generic_module_is_generic(gm->ast)) {
        bool share = false;
        for (size_t k = 0; k < gm->symbol_count && !share; k++) {
            char ms[NAME_CAP];
            size_t ml = names_mangle(&gm->symbols[k], (keel_slice_char){ sizeof ms, ms });
            share = ml == len && memcmp(ms, sym, len) == 0;
        }
        for (size_t k = 0; gm->ast == ast && k < ast->nodes.len && !share; k++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
            if (n->name_first >= n->name_end || emit_generic_generic_out(ast, n)) continue;
            char ms[NAME_CAP];
            KToken t = emit_shared_tok(ast, n->name_first);
            size_t ml = emit_mangle_decl(own, (keel_slice_char){ t.len, (char *)t.ptr }, n->kind == K_AST_TYPE || n->kind == K_AST_TAGS,
                                      (keel_slice_char){ sizeof ms, ms });
            share = ml == len && memcmp(ms, sym, len) == 0;
        }
        if (!share) {
            size_t fl;
            const char *fam = emit_use_paths_proto_family(ast, sym, len, &fl);
            size_t pl = emit_mangle_instance_path((keel_slice_char){ best_len, best_name }, (keel_slice_char){ fl, (char *)fam }, ext,
                                               (keel_slice_char){ cap, path });
            return pl <= cap ? pl : 0;
        }
    }
    size_t pl = emit_mangle_path((keel_slice_char){ best_len, best_name }, ext, (keel_slice_char){ cap, path });
    return pl <= cap ? pl : 0;
}

size_t emit_use_paths_header_of(const KAst *ast, const char *sym, size_t len, const char *ext, char *path, size_t cap) {
    return emit_use_paths_header_of_module(ast, NULL, sym, len, ext, path, cap);
}

void emit_use_paths_raw_include(Emit *e, const char *path, size_t len) {
    emit_writer_raw(&e->w, (keel_slice_char){ 10, (char *)"#include \"" });
    emit_writer_raw(&e->w, (keel_slice_char){ len, (char *)path });
    emit_writer_raw(&e->w, (keel_slice_char){ 2, (char *)"\"\n" });
}

bool emit_use_paths_add_include(Includes *s, const char *path, size_t len) {
    for (size_t k = 0; k < s->n; k++) if (s->len[k] == len && memcmp(s->path[k], path, len) == 0) return true;
    if (s->n == MAX_INCLUDES) return false;
    memcpy(s->path[s->n], path, len);
    s->len[s->n++] = len;
    return true;
}





size_t emit_use_paths_own_type_path(const Emit *e, char *path, size_t cap) {
    if (!e->inst) return 0;
    size_t pl = emit_mangle_path(e->module, ".type.h", (keel_slice_char){ cap, path });
    return pl <= cap ? pl : 0;
}



size_t emit_use_paths_import_rank(const KAst *ast, const char *sym, size_t len) {
    size_t rank = 1, best = SIZE_MAX, best_len = 0;
    char name_buf[NAME_CAP];

    const KAstNode *mn = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    keel_slice_char own = emit_use_paths_import_name(ast, mn, name_buf, sizeof name_buf);
    if (own.len) {
        char ms[NAME_CAP];
        size_t ml = emit_mangle_module_name(own, (keel_slice_char){ sizeof ms, ms });
        if (ml <= sizeof ms && emit_use_paths_prefix_of(sym, len, ms, ml)) { best = 0; best_len = ml; }
    }
    for (size_t k = 0; k < ast->nodes.len; k++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, k);
        if (n->kind != K_AST_IMPORT) continue;
        keel_slice_char name = emit_use_paths_import_name(ast, n, name_buf, sizeof name_buf);
        char ms[NAME_CAP];
        size_t ml = name.len ? emit_mangle_module_name(name, (keel_slice_char){ sizeof ms, ms }) : 0;
        if (ml && ml <= sizeof ms && emit_use_paths_prefix_of(sym, len, ms, ml) && ml > best_len) { best = rank; best_len = ml; }
        rank++;
    }
    return best == SIZE_MAX ? rank : best;
}



bool emit_use_paths_plain_arg(const Emit *e, const char *sym, size_t len) {
    for (size_t k = 0; e->inst && k < e->inst->argc; k++)
        if (!e->inst->arg_module[k].len && e->inst->arg[k].len == len && memcmp(e->inst->arg[k].ptr, sym, len) == 0) return true;
    return false;
}


size_t emit_use_paths_arg_header(const Emit *e, const char *sym, size_t len, const char *ext, char *path, size_t cap) {
    for (size_t k = 0; e->inst && k < e->inst->argc; k++) {
        keel_slice_char a = e->inst->arg[k];
        if (!e->inst->arg_module[k].len || a.len != len || memcmp(a.ptr, sym, len) != 0) continue;
        size_t pl = emit_mangle_instance_path(e->inst->arg_module[k], k_emit_arg_file(e->inst, k), ext, (keel_slice_char){ cap, path });
        if (emit_instances_binder_use(e, k) == 2) return SIZE_MAX;
        return pl <= cap ? pl : 0;
    }
    return 0;
}


bool emit_use_paths_own_instance(const Emit *e, const char *sym, size_t len) {
    return e->inst && (emit_use_paths_prefix_of(sym, len, e->inst->symbol.ptr, e->inst->symbol.len) ||
                       (e->inst->unit_len && emit_use_paths_prefix_of(sym, len, e->inst->unit_buf, e->inst->unit_len)) ||
                       emit_common_own_declaration(e, sym, len));
}



bool emit_use_paths_sym_is_tags_named(const KAst *ast, const char *sym, size_t len, const char *written, size_t wlen) {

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
