/* stop_gen.c — generated from stop_gen.k by cgen, C11 profile. */
#include "stop_gen.h"
#include "instance_use.h"
#include "loading.h"
#include "output.h"
#include "paths.h"
#include "report.h"
#line 1 "stop_gen.k"


































int stop_gen_record_sources(void *tool, CgenUnits *units) {
    size_t n = loading_sources(tool, units->sources, CGEN_SOURCES_CAP);
    if (n > CGEN_SOURCES_CAP) {
        fprintf(stderr, "cgen: error: the module reaches %zu sources, more than the depfile holds (%d); adjust CGEN_SOURCES_CAP [implementation-limit]\n", n, CGEN_SOURCES_CAP);
        return 2;
    }
    units->source_count = n;
    return 0;
}

static bool stop_gen_absolute(const char *path, char *out, size_t cap) {
    if (path[0] == '/') return paths_normalize(path, out, cap);
    char cwd[4096], joined[8192];
    if (!getcwd(cwd, sizeof cwd)) return false;
    int n = snprintf(joined, sizeof joined, "%s/%s", cwd, path);
    return n >= 0 && (size_t)n < sizeof joined && paths_normalize(joined, out, cap);
}


static bool stop_gen_profile_is_c23(const char *profile, const char *const *pass, int pass_n) {
    if (profile && strcmp(profile, "c23") == 0) return true;
    if (profile && strcmp(profile, "c11") == 0) return false;
    for (int i = 0; i < pass_n; i++) {
        if (strncmp(pass[i], "-std=", 5) != 0) continue;
        const char *v = pass[i] + 5;
        return strcmp(v, "c23") == 0 || strcmp(v, "gnu23") == 0 ||
               strcmp(v, "c2x") == 0 || strcmp(v, "gnu2x") == 0;
    }
    return false;
}



static bool stop_gen_parallel_is_omp(const char *lowering, const char *const *pass, int pass_n) {
    if (lowering && strcmp(lowering, "serie") == 0) return false;
    if (lowering && strcmp(lowering, "openmp") == 0) return true;
    for (int i = 0; i < pass_n; i++)
        if (strcmp(pass[i], "-fopenmp") == 0 || strncmp(pass[i], "-fopenmp=", 9) == 0) return true;
    return false;
}


static bool stop_gen_make_parents(const char *path) {
    char buf[8192];
    size_t len = strlen(path);
    if (len >= sizeof buf) return false;
    memcpy(buf, path, len + 1);
    for (size_t i = 1; i < len; i++) {
        if (buf[i] != '/') continue;
        buf[i] = '\0';
        if (mkdir(buf, 0777) != 0 && errno != EEXIST) return false;
        buf[i] = '/';
    }
    return true;
}

static int stop_gen_write_failed(const char *path) {
    fprintf(stderr, "cgen: error: cannot write '%s' [write-failure]\n", path);
    return 2;
}




static void stop_gen_report_refused(size_t need, int len, const char *what, const char *cover, const KEmitRefusal *site) {
    if (need == K_EMIT_UNSUPPORTED && site && site->what && site->what[0] == '!')
        fprintf(stderr, "%.*s:%zu:%zu: error: %s [implementation-limit]\n", len, what, site->line, site->col, site->what + 1);
    else if (need == K_EMIT_UNSUPPORTED && site && site->what)
        fprintf(stderr, "%.*s:%zu:%zu: error: the emitter does not cover %s yet (at `%.*s`) [implementation-limit]\n", len, what,
                site->line, site->col, site->what, (int)site->tok_len, site->tok);
    else if (need == K_EMIT_UNSUPPORTED)
        fprintf(stderr, "cgen: error: %.*s: the emitter does not cover %s yet [implementation-limit]\n", len, what, cover);
    else if (site && site->line)
        fprintf(stderr, "%.*s:%zu: error: %s [implementation-limit]\n", len, what, site->line, emit_files_limit_text(need));
    else
        fprintf(stderr, "cgen: error: %.*s: %s [implementation-limit]\n", len, what, emit_files_limit_text(need));
}


static int stop_gen_emit_one(keel_arena *arena, const char *dest, const KAst *ast, keel_slice_char mod,
                    keel_slice_char src_path, KEmitFile which, const char *ext, KEmitOptions opt) {
    KEmitRefusal site = {0};
    opt.refusal = &site;
    size_t need = emit_files_file(ast, mod, src_path, which, opt, (keel_slice_char){0});
    if (K_EMIT_IS_FAILURE(need)) {
        stop_gen_report_refused(need, (int)src_path.len, src_path.ptr, "this module's constructions", &site);
        return 2;
    }
    char *data = cgen_alloc(arena, need ? need : 1, 1, 1, false, "generated file");
    if (!data) return 2;
    emit_files_file(ast, mod, src_path, which, opt, (keel_slice_char){ need, data });

    char rel[4096];
    size_t rel_len;
    if (which == K_EMIT_ENTRY) rel_len = emit_mangle_entry(mod, (keel_slice_char){ sizeof rel, rel });
    else rel_len = emit_mangle_path(mod, ext, (keel_slice_char){ sizeof rel, rel });
    char path[8192];
    if (rel_len >= sizeof rel) return stop_gen_write_failed(dest);
    int n = snprintf(path, sizeof path, "%s/%.*s", dest, (int)rel_len, rel);
    if (n < 0 || (size_t)n >= sizeof path || !stop_gen_make_parents(path)) return stop_gen_write_failed(dest);
    return output_write(path, data, need);
}



static keel_slice_char stop_gen_source_path(keel_slice_char name, char *buf, size_t cap) {
    if (name.len + 2 > cap) return (keel_slice_char){ 0 };
    for (size_t i = 0; i < name.len; i++) buf[i] = name.ptr[i] == '.' ? '/' : name.ptr[i];
    memcpy(buf + name.len, ".k", 2);
    return (keel_slice_char){ name.len + 2, buf };
}








static keel_slice_char stop_gen_name_span(const KAst *a, size_t first, size_t end) {
    KToken x = keel_buffer_KLexeme_ptr(&a->tokens, first)->token, y = keel_buffer_KLexeme_ptr(&a->tokens, end-1)->token;
    return (keel_slice_char){ (size_t)(y.ptr + y.len - x.ptr), x.ptr };
}






static int stop_gen_emit_instances(keel_arena *arena, const char *dest, const KAst *ast, KEmitOptions opt, bool base);

static int stop_gen_emit_imports(keel_arena *arena, void *tool, const char *dest, const KModule *m,
                        stop_gen_Written *w, KEmitOptions opt, bool base) {
    const KAst *ast = m->ast;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind != K_AST_IMPORT) continue;
        KModule *dep = NULL;
        KLoadResult r = loading_load(tool, stop_gen_name_span(ast, n->name_first, n->name_end), &dep);
        if ((r != K_LOAD_OK && r != K_LOAD_ALREADY) || !dep) return 2;

        keel_slice_char dn = dep->name;
        if (!base && dn.len > 5 && memcmp(dn.ptr, "keel.", 5) == 0) continue;
        if (dn.len == 4 && memcmp(dn.ptr, "keel", 4) == 0) continue;
        bool done = false;
        for (size_t k = 0; k < w->n; k++) if (w->seen[k] == dep) { done = true; break; }
        if (done) continue;
        if (w->n == WRITTEN_CAP) {
            fprintf(stderr, "cgen: error: imported modules exceed the writing limit %d [implementation-limit]\n", WRITTEN_CAP);
            return 2;
        }
        w->seen[w->n++] = dep;
        char src_buf[8192];
        keel_slice_char src_path = stop_gen_source_path(dep->name, src_buf, sizeof src_buf);
        int rc = stop_gen_emit_one(arena, dest, dep->ast, dep->name, src_path, K_EMIT_TYPE_H, ".type.h", opt);
        if (!rc) rc = stop_gen_emit_one(arena, dest, dep->ast, dep->name, src_path, K_EMIT_H, ".h", opt);


        if (!rc) rc = stop_gen_emit_instances(arena, dest, dep->ast, opt, true);
        if (!rc) rc = stop_gen_emit_imports(arena, tool, dest, dep, w, opt, base);
        if (rc) return rc;
    }
    return 0;
}














static bool stop_gen_of_the_instance(KDiagId id) {
    static const KDiagId taken[] = { K_DIAG_USE_OF_DRAFT_FUNCTION, K_DIAG_NOT_A_CONTAINER_EXPRESSION, K_DIAG_NO_PTR_FOR_ARITY,
        K_DIAG_PROTOCOL_NOT_SATISFIED, K_DIAG_WRONG_QUALIFIER, K_DIAG_CURSOR_TYPE_MISMATCH, K_DIAG_PARTIAL_ARRAY_INDEX };
    for (size_t i = 0; i < sizeof taken / sizeof taken[0]; i++) if (taken[i] == id) return true;
    return false;
}

static bool stop_gen_report_instance_errors(const KAst *ast, char *path, size_t len, const KDiagnosticSink *sink) {
    if (!len) return false;
    path[len] = '\0';
    bool found = false;
    for (size_t i = 0; i < sink->len; i++) {
        KDiagnostic *item = &sink->items[i];
        KDiagnosticSink one = { .items = item, .len = 1 };
        if (item->severity != K_ERROR || !stop_gen_of_the_instance(item->id)) continue;
        report_show(path, ast->source, &one);
        found = true;
    }
    return found;
}

static int stop_gen_emit_protocol_functions(keel_arena *arena, const char *dest, const KAst *ast, KEmitOptions opt, bool base) {
    for (size_t i = 0; i < ast->closure.len; i++) {
        const KClosure *c = keel_buffer_KClosure_ptr(&ast->closure, i);
        if (c->kind != K_CLOSURE_PROTOCOL_FUNCTION || !c->module || !c->module->ast) continue;
        keel_slice_char gen = c->module->name;
        char pre[4096];
        size_t pl = emit_mangle_module_name(gen, (keel_slice_char){ sizeof pre, pre });
        if (pl >= sizeof pre || pl + 1 >= c->symbol_len || memcmp(c->symbol, pre, pl) != 0 || c->symbol[pl] != '_') continue;


        const KClosure *k = NULL;
        size_t name_len = 0;


        for (size_t q = 0; q < ast->closure.len; q++) {
            const KClosure *o = keel_buffer_KClosure_ptr(&ast->closure, q);
            if (o->kind != K_CLOSURE_INSTANCE || !o->module || o->symbol_len + pl + 2 >= c->symbol_len) continue;
            if (k && o->symbol_len <= k->symbol_len) continue;
            size_t at = c->symbol_len - o->symbol_len;
            if (memcmp(c->symbol + at, o->symbol, o->symbol_len) != 0 || c->symbol[at - 1] != '_') continue;
            k = o;
            name_len = at - 1 - (pl + 1);
        }
        const KModule *concrete_module; keel_slice_char concrete_symbol, proto_fn_name; size_t concrete_argc = 0;
        keel_slice_char concrete_arg[K_EMIT_INSTANCE_ARGS]; keel_slice_char concrete_modifier = {0};
        if (k) {
            KEmitInstance concrete;
            if (!emit_instances_instance_of(ast, k, &concrete)) return 2;
            concrete_module = k->module; concrete_symbol = concrete.symbol; concrete_modifier = concrete.modifier;
            concrete_argc = concrete.argc;
            for (size_t q = 0; q < concrete.argc && q < K_EMIT_INSTANCE_ARGS; q++) concrete_arg[q] = concrete.arg[q];
            proto_fn_name = (keel_slice_char){ name_len, (char *)c->symbol + pl + 1 };
        } else if (c->proto_concrete_module && c->proto_concrete_module->ast && c->argc == 1) {
            concrete_module = c->proto_concrete_module;
            concrete_symbol = (keel_slice_char){ c->arg_len[0], (char *)ast->closure_text.ptr + c->arg_text[0] };
            proto_fn_name = c->modifier;
        } else {
            fprintf(stderr, "cgen: error: %.*s: the emitter does not cover this function over a protocol yet [implementation-limit]\n",
                    (int)c->symbol_len, c->symbol);
            return 2;
        }



        keel_slice_char cm = concrete_module->name;
        if (!base && cm.len >= 4 && memcmp(cm.ptr, "keel", 4) == 0 && (cm.len == 4 || cm.ptr[4] == '.')) continue;
        KEmitInstance inst;
        if (!emit_instances_protocol_instance_of(c, concrete_module, concrete_symbol, proto_fn_name,
                                         concrete_argc ? concrete_arg[0] : (keel_slice_char){0}, &inst)) return 2;
        KAst *generic = (KAst *)c->module->ast;
        KIslandInstance ii = { .self = concrete_module, .symbol = concrete_symbol, .modifier = concrete_modifier, .argc = concrete_argc,
                               .proto_fn = inst.proto_fn };
        for (size_t q = 0; q < concrete_argc && q < 8; q++) ii.arg[q] = concrete_arg[q];
        KDiagnostic scratch_items[256];
        KDiagnosticSink scratch;
        diag_init(&scratch, scratch_items, 256);







        size_t save_islands = generic->islands.len, save_island_text = generic->island_text.len;
        size_t save_traversals = generic->traversals.len;
        size_t save_closure = generic->closure.len, save_closure_text = generic->closure_text.len;
        size_t save_unavailable = generic->unavailable.len;
        char src_buf[8192];
        keel_slice_char src_path = stop_gen_source_path(gen, src_buf, sizeof src_buf - 1);
        if (k) parser_islands_collect_instance(generic, &ii, &scratch, true);
        bool draft_use = stop_gen_report_instance_errors(generic, src_buf, src_path.len, &scratch);
        int rc = 0;
        for (int w = 0; w < 2 && !rc && !draft_use; w++) {
            KEmitFile which = w == 0 ? K_EMIT_TYPE_H : K_EMIT_H;
            const char *ext = w == 0 ? ".type.h" : ".h";
            size_t need = emit_instances_instance_file(generic, &inst, src_path, which, opt, (keel_slice_char){0});
            if (K_EMIT_IS_FAILURE(need)) {
                stop_gen_report_refused(need, (int)c->symbol_len, c->symbol, "this function over a protocol", NULL);
                rc = 2;
                break;
            }
            char *data = cgen_alloc(arena, need ? need : 1, 1, 1, false, "generated file");
            if (!data) { rc = 2; break; }
            emit_instances_instance_file(generic, &inst, src_path, which, opt, (keel_slice_char){ need, data });
            char rel[4096], path[8192];
            size_t rel_len = emit_mangle_instance_path(gen, k_emit_unit(&inst), ext, (keel_slice_char){ sizeof rel, rel });
            if (rel_len >= sizeof rel) { rc = stop_gen_write_failed(dest); break; }
            int n = snprintf(path, sizeof path, "%s/%.*s", dest, (int)rel_len, rel);
            if (n < 0 || (size_t)n >= sizeof path || !stop_gen_make_parents(path)) { rc = stop_gen_write_failed(dest); break; }
            rc = output_write(path, data, need);
        }
        generic->islands.len = save_islands;
        generic->island_text.len = save_island_text;
        generic->traversals.len = save_traversals;
        generic->closure.len = save_closure;
        generic->closure_text.len = save_closure_text;
        generic->unavailable.len = save_unavailable;
        if (rc || draft_use) return draft_use ? 1 : rc;
    }
    return 0;
}




static bool stop_gen_instance_site(const KAst *ast, const KClosure *c, size_t *line, size_t *col, KToken *tok) {
    size_t at = SIZE_MAX;
    for (size_t i = 0; i < ast->instances.len && at == SIZE_MAX; i++) {
        const KInstanceUse *u = keel_buffer_KInstanceUse_ptr(&ast->instances, i);
        if (u->symbol_len == c->symbol_len && !memcmp(u->symbol, c->symbol, u->symbol_len)) at = u->first;
    }
    for (size_t i = 0; i + 1 < ast->tokens.len && at == SIZE_MAX; i++) {
        KToken t = keel_buffer_KLexeme_ptr(&ast->tokens, i)->token;
        if (!token_is_ident(t) || !token_is_punct(keel_buffer_KLexeme_ptr(&ast->tokens, i + 1)->token, ".")) continue;
        if (names_module_qualifier(ast->symbols, t, false) == c->module) at = i;
    }
    if (at == SIZE_MAX) return false;
    *tok = keel_buffer_KLexeme_ptr(&ast->tokens, at)->token;
    *line = 1; *col = 1;
    for (const char *p = ast->source.ptr; p < tok->ptr; p++) {
        if (*p == '\n') { ++*line; *col = 1; } else ++*col;
    }
    return true;
}


static void stop_gen_report_unnamed_instance(const KAst *ast, const KClosure *c) {
    size_t line, col;
    KToken use;
    const KAstNode *mod = keel_buffer_KAstNode_ptr(&ast->nodes, ast->module);
    char own[4096];
    keel_slice_char name = { 0, NULL };
    if (mod->name_first < mod->name_end) {
        KToken a0 = keel_buffer_KLexeme_ptr(&ast->tokens, mod->name_first)->token;
        KToken a1 = keel_buffer_KLexeme_ptr(&ast->tokens, mod->name_end - 1)->token;
        name = (keel_slice_char){ (size_t)(a1.ptr + a1.len - a0.ptr), (char *)a0.ptr };
    }
    keel_slice_char path = stop_gen_source_path(name, own, sizeof own - 1);
    if (path.len && stop_gen_instance_site(ast, c, &line, &col, &use))
        fprintf(stderr, "%.*s:%zu:%zu: error: the emitter does not cover the instance `%.*s` yet (at `%.*s`) [implementation-limit]\n",
                (int)path.len, path.ptr, line, col, (int)c->symbol_len, c->symbol, (int)use.len, use.ptr);
    else
        fprintf(stderr, "cgen: error: %.*s: the emitter does not cover this instance yet [implementation-limit]\n",
                (int)c->symbol_len, c->symbol);
}









static bool stop_gen_note_instance(keel_arena *arena, stop_gen_Emitted *done, const char *symbol, size_t len) {
    if (done->n == EMITTED_CAP) {
        fprintf(stderr, "cgen: error: instances written for one module exceed configured limit %d; adjust EMITTED_CAP [implementation-limit]\n", EMITTED_CAP);
        return false;
    }
    char *copy = cgen_alloc(arena, len + 1, 1, 1, false, "instance name");
    if (!copy) return false;
    memcpy(copy, symbol, len);
    copy[len] = '\0';
    done->symbol[done->n] = copy;
    done->len[done->n++] = len;
    return true;
}



static bool stop_gen_hold_closure(keel_arena *arena, stop_gen_Emitted *done, const KAst *generic) {
    size_t nc = generic->closure.len, nt = generic->closure_text.len, nu = generic->unavailable.len;
    if (!nc) return true;
    KAst *held = cgen_alloc(arena, 1, sizeof *held, _Alignof(KAst), false, "closure");
    KClosure *c = cgen_alloc(arena, nc, sizeof *c, _Alignof(KClosure), false, "closure");
    char *t = cgen_alloc(arena, nt ? nt : 1, 1, 1, false, "closure");
    KUnavailable *u = cgen_alloc(arena, nu ? nu : 1, sizeof *u, _Alignof(KUnavailable), false, "closure");
    if (!held || !c || !t || !u) return false;
    *held = *generic;
    memcpy(c, generic->closure.ptr, nc * sizeof *c);
    if (nt) memcpy(t, generic->closure_text.ptr, nt);
    if (nu) memcpy(u, generic->unavailable.ptr, nu * sizeof *u);
    held->closure.ptr = c;
    held->closure_text.ptr = t;
    held->unavailable.ptr = u;
    done->waiting[done->waiting_n++] = held;
    return true;
}


static void stop_gen_open_instance(KAst *generic, const KModule *self, const KEmitInstance *inst, KDiagnosticSink *scratch) {
    KIslandInstance ii = { .self = self, .symbol = inst->symbol, .modifier = inst->modifier, .argc = inst->argc };
    for (size_t k = 0; k < inst->argc && k < 8; k++) ii.arg[k] = inst->arg[k];
    parser_islands_collect_instance(generic, &ii, scratch, true);
}

static void stop_gen_close_instance(KAst *generic) {
    generic->islands.len = 0;
    generic->island_text.len = 0;
    generic->traversals.len = 0;
    generic->closure.len = 0;
    generic->closure_text.len = 0;
}



static int stop_gen_emit_closure(keel_arena *arena, const char *dest, const KAst *root, const KAst *ast, KEmitOptions opt, bool base,
                      stop_gen_Emitted *done) {
    for (size_t i = 0; i < ast->closure.len; i++) {
        const KClosure *c = keel_buffer_KClosure_ptr(&ast->closure, i);
        if (c->kind != K_CLOSURE_INSTANCE || !c->module || !c->module->ast) continue;
        bool known = false;
        for (size_t k = 0; k < done->n && !known; k++)
            known = done->len[k] == c->symbol_len && !memcmp(done->symbol[k], c->symbol, c->symbol_len);
        if (known) continue;
        keel_slice_char gen = c->module->name;
        if (!base && gen.len >= 4 && memcmp(gen.ptr, "keel", 4) == 0 && (gen.len == 4 || gen.ptr[4] == '.')) continue;
        KEmitInstance inst;
        if (!emit_instances_instance_of(ast, c, &inst)) {
            stop_gen_report_unnamed_instance(ast, c);
            return 2;
        }
        inst.user = root;
        KAst *generic = (KAst *)c->module->ast;
        KDiagnostic scratch_items[256];
        KDiagnosticSink scratch;
        diag_init(&scratch, scratch_items, 256);
        stop_gen_open_instance(generic, c->module, &inst, &scratch);
        char src_buf[8192];
        keel_slice_char src_path = stop_gen_source_path(gen, src_buf, sizeof src_buf - 1);
        if (stop_gen_report_instance_errors(generic, src_buf, src_path.len, &scratch)) return 1;
        for (int w = 0; w < 2; w++) {
            KEmitFile which = w == 0 ? K_EMIT_TYPE_H : K_EMIT_H;
            const char *ext = w == 0 ? ".type.h" : ".h";
            KEmitRefusal site = {0};
            opt.refusal = &site;
            size_t need = emit_instances_instance_file(c->module->ast, &inst, src_path, which, opt, (keel_slice_char){0});
            if (K_EMIT_IS_FAILURE(need)) {
                if (need == K_EMIT_UNSUPPORTED && !site.what) stop_gen_report_unnamed_instance(ast, c);
                else if (site.what) stop_gen_report_refused(need, (int)src_path.len, src_path.ptr, "this instance", &site);
                else stop_gen_report_refused(need, (int)inst.symbol.len, inst.symbol.ptr, "this instance", &site);
                return 2;
            }
            char *data = cgen_alloc(arena, need ? need : 1, 1, 1, false, "generated file");
            if (!data) return 2;
            emit_instances_instance_file(c->module->ast, &inst, src_path, which, opt, (keel_slice_char){ need, data });
            char rel[4096], path[8192];
            size_t rel_len = emit_mangle_instance_path(gen, k_emit_unit(&inst), ext, (keel_slice_char){ sizeof rel, rel });
            if (rel_len >= sizeof rel) return stop_gen_write_failed(dest);
            int n = snprintf(path, sizeof path, "%s/%.*s", dest, (int)rel_len, rel);
            if (n < 0 || (size_t)n >= sizeof path || !stop_gen_make_parents(path)) return stop_gen_write_failed(dest);
            int rc = output_write(path, data, need);
            if (rc) return rc;
        }

        if (!stop_gen_note_instance(arena, done, c->symbol, c->symbol_len) || !stop_gen_hold_closure(arena, done, generic)) return 2;
        stop_gen_close_instance(generic);
    }
    return 0;
}

static int stop_gen_emit_instances(keel_arena *arena, const char *dest, const KAst *ast, KEmitOptions opt, bool base) {
    int prc = stop_gen_emit_protocol_functions(arena, dest, ast, opt, base);
    if (prc) return prc;
    stop_gen_Emitted done = { .n = 0 };
    prc = stop_gen_emit_closure(arena, dest, ast, ast, opt, base, &done);
    for (size_t i = 0; i < done.waiting_n && !prc; i++) prc = stop_gen_emit_closure(arena, dest, ast, done.waiting[i], opt, base, &done);
    return prc;
}

static bool stop_gen_has_public_main(const KAst *ast) {
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind != K_AST_FUNCTION || !n->is_public || n->is_draft) continue;
        KToken t = keel_buffer_KLexeme_ptr(&ast->tokens, n->name_first)->token;
        if (t.len == 4 && memcmp(t.ptr, "main", 4) == 0) return true;
    }
    return false;
}

int stop_gen_run(keel_arena *arena, const char *path, const char *const *roots, int n,
                        const char *base, const char *dest_dir, const char *profile,
                        const char *const *pass, int pass_n, bool line_on, const char *main_module,
                        const char *lowering, CgenUnits *units) {
    if (n < 0 || n > CGEN_CLI_ROOTS_CAP) {
        fprintf(stderr, "cgen: error: search roots exceed configured limit %d; adjust CGEN_CLI_ROOTS_CAP [implementation-limit]\n", CGEN_CLI_ROOTS_CAP);
        return 2;
    }
    char source[8192], normalized[8192], name[8192];
    if (!stop_gen_absolute(path, source, sizeof source)) return 2;
    bool found = false;
    for (int i = 0; i < n; i++)
        if (stop_gen_absolute(roots[i], normalized, sizeof normalized) &&
            paths_module_name_of(source, normalized, name, sizeof name)) { found = true; break; }
    if (!found) name[0] = '\0';
    const char *search[CGEN_SEARCH_ROOTS_CAP];
    for (int i = 0; i < n; i++) search[i] = roots[i];
    search[n++] = base;
    KDiagnostic items[4096];
    KDiagnosticSink sink;
    diag_init(&sink, items, 4096);
    void *tool = cgen_alloc(arena, 1, loading_size(), _Alignof(max_align_t), true, "loader");
    if (!tool) return 2;
    KLoader loader;
    loading_init(tool, arena, search, n, &sink, &loader);
    loading_for_generation(tool);
    KModule *kmod = NULL;
    KLoadResult result = loading_load_path(tool, path, name, &kmod);
    loading_diagnostics(tool, &sink);
    int rc = 1;
    if (result == K_LOAD_NOT_FOUND) { fprintf(stderr, "cgen: error: cannot read source '%s' [source-not-found]\n", path); rc = 2; }
    if (result == K_LOAD_ERROR && diag_count(&sink, K_ERROR) == 0) rc = 2;
    if (result == K_LOAD_OK && kmod && diag_count(&sink, K_ERROR) == 0) {
        KModule *prelude = NULL;
        KLoadResult pr = loading_load(tool, diag_text("keel"), &prelude);
        const char *dest = dest_dir ? dest_dir : "gen";
        KEmitOptions opt = { .c23 = stop_gen_profile_is_c23(profile, pass, pass_n), .line_on = line_on,
                          .omp = stop_gen_parallel_is_omp(lowering, pass, pass_n) };
        keel_slice_char mod = diag_text(name);
        char src_buf[8192];
        keel_slice_char src_path = stop_gen_source_path(mod, src_buf, sizeof src_buf);

        if (main_module && !*main_module) main_module = stop_gen_has_public_main(kmod->ast) ? name : NULL;
        if (emit_instances_module_is_generic(kmod->ast)) {

            fprintf(stderr, "cgen: error: %s is a generic module; use --instance [generic-source-without-instance]\n", name);
            rc = 2;
        } else if (main_module && strcmp(main_module, name) != 0) {
            fprintf(stderr, "cgen: error: --main names '%s', but the compiled module is '%s' [invalid-option]\n", main_module, name);
            rc = 2;
        } else if (main_module && !stop_gen_has_public_main(kmod->ast)) {
            fprintf(stderr, "%s: error: module '%s' has no public function main [missing-entry-point]\n", path, name);
            rc = 2;
        } else if (pr != K_LOAD_OK && pr != K_LOAD_ALREADY) {
            fprintf(stderr, "cgen: error: cannot load the prelude keel [module-not-found]\n");
            rc = 2;
        } else {
            rc = 0;
            keel_slice_char prelude_mod = diag_text("keel"), prelude_src = diag_text("keel.k");
            if (!rc) rc = stop_gen_emit_one(arena, dest, prelude->ast, prelude_mod, prelude_src, K_EMIT_TYPE_H, ".type.h", opt);
            if (!rc) rc = stop_gen_emit_one(arena, dest, prelude->ast, prelude_mod, prelude_src, K_EMIT_H, ".h", opt);
            if (!rc) rc = stop_gen_emit_instances(arena, dest, kmod->ast, opt, true);
            if (!rc) rc = stop_gen_emit_one(arena, dest, kmod->ast, mod, src_path, K_EMIT_TYPE_H, ".type.h", opt);
            if (!rc) rc = stop_gen_emit_one(arena, dest, kmod->ast, mod, src_path, K_EMIT_H, ".h", opt);
            if (!rc) rc = stop_gen_emit_one(arena, dest, kmod->ast, mod, src_path, K_EMIT_C, ".c", opt);
            stop_gen_Written written = { .n = 0 };
            written.seen[written.n++] = prelude;
            written.seen[written.n++] = kmod;
            if (!rc) rc = stop_gen_emit_imports(arena, tool, dest, kmod, &written, opt, true);
            if (!rc && main_module) rc = stop_gen_emit_one(arena, dest, kmod->ast, mod, src_path, K_EMIT_ENTRY, NULL, opt);
            if (!rc && units) {

                char rel[4096];
                size_t rl = emit_mangle_path(mod, ".c", (keel_slice_char){ sizeof rel, rel });
                if (rl >= sizeof rel || snprintf(units->unit, sizeof units->unit, "%s/%.*s", dest, (int)rl, rel) >= (int)sizeof units->unit) rc = stop_gen_write_failed(dest);
                units->entry[0] = '\0';
                if (stop_gen_record_sources(tool, units)) rc = 2;
                if (!rc && main_module) {
                    rl = emit_mangle_entry(mod, (keel_slice_char){ sizeof rel, rel });
                    if (rl >= sizeof rel || snprintf(units->entry, sizeof units->entry, "%s/%.*s", dest, (int)rl, rel) >= (int)sizeof units->entry) rc = stop_gen_write_failed(dest);
                }
            }
        }
    }
    loading_destroy(tool);
    return rc;
}









int stop_gen_run_instance(keel_arena *arena, const char *use, const char *const *roots, int n,
                             const char *base, const char *dest_dir, const char *profile,
                             const char *const *pass, int pass_n, bool line_on, const char *lowering, CgenUnits *units) {
    if (n < 0 || n > CGEN_CLI_ROOTS_CAP) {
        fprintf(stderr, "cgen: error: search roots exceed configured limit %d; adjust CGEN_CLI_ROOTS_CAP [implementation-limit]\n", CGEN_CLI_ROOTS_CAP);
        return 2;
    }
    const char *search[CGEN_SEARCH_ROOTS_CAP];
    for (int i = 0; i < n; i++) search[i] = roots[i];
    search[n++] = base;
    KDiagnostic items[4096];
    KDiagnosticSink sink;
    diag_init(&sink, items, 4096);
    void *tool = cgen_alloc(arena, 1, loading_size(), _Alignof(max_align_t), true, "loader");
    if (!tool) return 2;
    KLoader loader;
    loading_init(tool, arena, search, n, &sink, &loader);
    loading_for_generation(tool);

    CgenInstanceUse parsed;
    int prc = instance_use_parse(tool, &sink, use, &parsed);
    if (prc) { loading_destroy(tool); return prc; }
    KModule *family = parsed.family;
    keel_slice_char proto_fn = parsed.proto_fn;
    size_t tl = parsed.len;
    char *saved = cgen_alloc(arena, tl + 1, 1, 1, false, "instance source");
    if (!saved) return 2;
    memcpy(saved, parsed.text, tl + 1);

    KModule *kmod = NULL;
    KLoadResult result = loading_load_text(tool, "<instance>", "cgen_instance", (keel_slice_char){ tl, saved }, &kmod);


    size_t kept = 0;
    bool mismatch = false;
    for (size_t i = 0; i < sink.len; i++) {
        if (sink.items[i].id == K_DIAG_INSTANCE_NOT_MODIFIER) mismatch = true;
        else if (sink.items[i].id != K_DIAG_REDUNDANT_INSTANCE) sink.items[kept++] = sink.items[i];
    }
    sink.len = kept;
    if (mismatch) {

        fprintf(stderr, "cgen: error: '%s': the arguments do not match the parameters of the generic [invalid-instance]\n", use);
        loading_destroy(tool);
        return 2;
    }
    loading_diagnostics(tool, &sink);
    int rc = 1;
    if (result != K_LOAD_OK || !kmod || diag_count(&sink, K_ERROR) != 0) { loading_destroy(tool); return rc; }


    const KAst *ast = kmod->ast;
    const KClosure *target = NULL;
    for (size_t i = 0; i < ast->closure.len && !target; i++) {
        const KClosure *c = keel_buffer_KClosure_ptr(&ast->closure, i);
        if (proto_fn.len ? c->kind == K_CLOSURE_PROTOCOL_FUNCTION
                         : c->kind == K_CLOSURE_INSTANCE && (family ? c->module == family : c->origin == K_CLOSURE_WRITTEN)) target = c;
    }
    if (!target || !target->module) {
        fprintf(stderr, "cgen: error: '%s' does not name a modifier in full [invalid-instance]\n", use);
        loading_destroy(tool);
        return 2;
    }
    KModule *prelude = NULL;
    KLoadResult pr = loading_load(tool, diag_text("keel"), &prelude);
    if (pr != K_LOAD_OK && pr != K_LOAD_ALREADY) {
        fprintf(stderr, "cgen: error: cannot load the prelude keel [module-not-found]\n");
        loading_destroy(tool);
        return 2;
    }
    const char *dest = dest_dir ? dest_dir : "gen";
    KEmitOptions opt = { .c23 = stop_gen_profile_is_c23(profile, pass, pass_n), .line_on = line_on,
                          .omp = stop_gen_parallel_is_omp(lowering, pass, pass_n) };
    keel_slice_char prelude_mod = diag_text("keel"), prelude_src = diag_text("keel.k");
    rc = stop_gen_emit_one(arena, dest, prelude->ast, prelude_mod, prelude_src, K_EMIT_TYPE_H, ".type.h", opt);
    if (!rc) rc = stop_gen_emit_one(arena, dest, prelude->ast, prelude_mod, prelude_src, K_EMIT_H, ".h", opt);
    if (!rc) rc = stop_gen_emit_instances(arena, dest, ast, opt, true);
    stop_gen_Written written = { .n = 0 };
    written.seen[written.n++] = prelude;
    written.seen[written.n++] = kmod;
    if (!rc) rc = stop_gen_emit_imports(arena, tool, dest, kmod, &written, opt, true);



    if (!rc && !proto_fn.len) {
        KEmitInstance inst;
        if (!emit_instances_instance_of(ast, target, &inst)) rc = 2;
        char src_buf[8192];
        keel_slice_char src_path = stop_gen_source_path(target->module->name, src_buf, sizeof src_buf);
        KAst *generic = (KAst *)target->module->ast;
        KDiagnostic scratch_items[16];
        KDiagnosticSink scratch;
        diag_init(&scratch, scratch_items, 16);
        if (!rc) stop_gen_open_instance(generic, target->module, &inst, &scratch);
        size_t need = rc ? 0 : emit_instances_instance_file(target->module->ast, &inst, src_path, K_EMIT_C, opt, (keel_slice_char){0});
        if (!rc && K_EMIT_IS_FAILURE(need)) {
            stop_gen_report_refused(need, (int)inst.symbol.len, inst.symbol.ptr, "this instance", NULL);
            rc = 2;
        }
        if (!rc) {
            char *data = cgen_alloc(arena, need ? need : 1, 1, 1, false, "generated file");
            if (!data) rc = 2;
            else {
                emit_instances_instance_file(target->module->ast, &inst, src_path, K_EMIT_C, opt, (keel_slice_char){ need, data });
                if (emit_instances_instance_redundant(target->module->ast))
                    fprintf(stderr, "cgen: warning: %.*s%s%.*s is entirely pub inline; the .c will have no body [redundant-instance]\n",
                            (int)target->module->name.len, target->module->name.ptr, inst.modifier.len ? "." : "",
                            (int)inst.modifier.len, inst.modifier.ptr);
                char rel[4096], path[8192];
                size_t rel_len = emit_mangle_instance_path(target->module->name, k_emit_unit(&inst), ".c", (keel_slice_char){ sizeof rel, rel });
                int w = rel_len < sizeof rel ? snprintf(path, sizeof path, "%s/%.*s", dest, (int)rel_len, rel) : -1;
                if (w < 0 || (size_t)w >= sizeof path || !stop_gen_make_parents(path)) rc = stop_gen_write_failed(dest);
                else rc = output_write(path, data, need);
                if (!rc && units && snprintf(units->unit, sizeof units->unit, "%s", path) >= (int)sizeof units->unit) rc = stop_gen_write_failed(dest);
            }
        }
        stop_gen_close_instance(generic);
    }
    if (!rc && units && stop_gen_record_sources(tool, units)) rc = 2;
    loading_destroy(tool);
    return rc;
}
