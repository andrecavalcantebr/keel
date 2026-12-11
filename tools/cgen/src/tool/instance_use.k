/*
   FILE: instance_use.k
   DESC: The text of --instance: the synthetic module that places an instance
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module instance_use;
/* tool/instance_use.k — the text of `--instance` (cgen design §2.8, §8.7): from the use as it is
 * written on the command line to the source of the synthetic module that places the instance.
 * It loads the modules the use names, to tell a modifier from a family of verbs from a function
 * over a protocol, and writes nothing: the emission is stop_gen.k's. */
import loading;
import_c <stdio.h>;
import_c <string.h>;
import_c "tool/tool_types.h";
import_c "engine/emit/emit.h";

/* appends s[0..n) to buf at *w; false when it does not fit */
priv bool put(char *buf, size_t *w, const char *s, size_t n) {
    if (*w + n >= CGEN_USE_CAP) return false;
    memcpy(buf + *w, s, n);
    *w += n;
    buf[*w] = '\0';
    return true;
}

priv bool ident_char(char c) { return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); }

/* the use, or the text synthesized from it, does not fit: said once, with the limit */
priv int too_long(void) {
    fprintf(stderr, "cgen: error: the instance use does not fit in %d bytes; adjust CGEN_USE_CAP [implementation-limit]\n", CGEN_USE_CAP);
    return 2;
}

/* 0: `out` is filled. 1: the loader's diagnostics were reported. 2: an error was printed (or the
 * use does not fit). The loader is the caller's to destroy, whatever the answer. */
pub int parse(void *tool, KDiagnosticSink *sink, const char *use, CgenInstanceUse *out) {
    /* every dotted name of the use: its module is imported under an alias of
       its own, and the name is written through it */
    char imports[CGEN_USE_CAP] = "", body[CGEN_USE_CAP] = "";
    size_t iw = 0, bw = 0, aliases = 0;
    const char *generic_name = NULL;
    size_t generic_len = 0;
    /* a generic without a modifier, named whole (`keel.array i32`): its instance
       is the family of verbs of the arguments, reached by a call of one of them
       over an `array` of the arguments (backend §5.2, rule 8) */
    const char *start = use;
    while (*start == ' ') start++;
    const char *wend = start;
    while (*wend && (ident_char(*wend) || *wend == '.')) wend++;
    KModule *family = NULL;
    keel_slice_char verb = {0};
    if (memchr(start, '.', (size_t)(wend - start))) {
        KModule *m = NULL;
        KLoadResult r = loading.load(tool, (keel_slice_char){ (size_t)(wend - start), (char *)start }, &m);
        if ((r == K_LOAD_OK || r == K_LOAD_ALREADY) && m && m->ast && emit_instances_generic_without_modifier(m->ast, &verb)) {
            family = m;
            generic_name = start;
            generic_len = (size_t)(wend - start);
            if (!put(imports, &iw, "import ", 7) || !put(imports, &iw, start, generic_len) ||
                !put(imports, &iw, " as cgen_m0;\n", 13)) return too_long();
            aliases = 1;
        }
    }
    /* a function over a protocol, then the concrete type (`keel.slice.of
       keel.buffer.buffer i32`, backend §5.19): reached by a call of it over a
       variable of that type */
    keel_slice_char proto_fn = {0};
    bool proto_array = false;
    const char *concrete = wend;
    if (!family) {
        const char *dot = NULL;
        for (const char *q = start; q < wend; q++) if (*q == '.') dot = q;
        KModule *m = NULL;
        if (dot && loading.load(tool, (keel_slice_char){ (size_t)(dot - start), (char *)start }, &m) != K_LOAD_NOT_FOUND && m && m->ast &&
            emit_instances_protocol_function(m->ast, (keel_slice_char){ (size_t)(wend - dot - 1), (char *)dot + 1 })) {
            proto_fn = (keel_slice_char){ (size_t)(wend - dot - 1), (char *)dot + 1 };
            generic_name = start;
            generic_len = (size_t)(dot - start);
            if (!put(imports, &iw, "import ", 7) || !put(imports, &iw, start, generic_len) ||
                !put(imports, &iw, " as cgen_mp;\n", 13)) return too_long();
            /* the concrete type: `keel.array T` is an `array` of T */
            while (*concrete == ' ') concrete++;
            const char *ce = concrete;
            while (*ce && (ident_char(*ce) || *ce == '.')) ce++;
            KModule *cm = NULL;
            keel_slice_char unused;
            if (memchr(concrete, '.', (size_t)(ce - concrete)) &&
                loading.load(tool, (keel_slice_char){ (size_t)(ce - concrete), (char *)concrete }, &cm) != K_LOAD_NOT_FOUND &&
                cm && cm->ast && emit_instances_generic_without_modifier(cm->ast, &unused)) {
                proto_array = true;
                if (!put(imports, &iw, "import ", 7) || !put(imports, &iw, concrete, (size_t)(ce - concrete)) ||
                    !put(imports, &iw, " as cgen_ma;\n", 13)) return too_long();
                concrete = ce;
            }
        }
    }
    /* §2.8, step 3: the first name is <module>.<modifier> of a generic module */
    if (!family && !proto_fn.len) {
        const char *dot = NULL;
        for (const char *q = start; q < wend; q++) if (*q == '.') dot = q;
        int wl = (int)(wend - start);
        if (!dot) {
            fprintf(stderr, "cgen: error: '%.*s' does not name a modifier in full [invalid-instance]\n", wl, start);
                return 2;
        }
        KModule *m = NULL;
        KLoadResult r = loading.load(tool, (keel_slice_char){ (size_t)(dot - start), (char *)start }, &m);
        if (r == K_LOAD_NOT_FOUND) {
            fprintf(stderr, "cgen: error: module '%.*s' not found [module-not-found]\n", (int)(dot - start), start);
                return 2;
        }
        if ((r != K_LOAD_OK && r != K_LOAD_ALREADY) || !m || !m->ast) { loading.diagnostics(tool, sink); return 1; }
        bool declares = false;
        keel_slice_char mod = { (size_t)(wend - dot - 1), (char *)dot + 1 };
        for (size_t k = 0; k < m->symbol_count; k++)
            if (m->symbols[k].kind == K_SYM_MODIFIER && m->symbols[k].name.len == mod.len &&
                memcmp(m->symbols[k].name.ptr, mod.ptr, mod.len) == 0) declares = true;
        if (!emit_instances_module_is_generic(m->ast) || !declares) {
            fprintf(stderr, "cgen: error: '%.*s' does not name a modifier in full; module '%.*s' %s [invalid-instance]\n",
                    wl, start, (int)(dot - start), start,
                    !emit_instances_module_is_generic(m->ast) ? "is not generic" : "declares no such modifier");
                return 2;
        }
    }
    for (const char *p = family ? wend : proto_fn.len ? concrete : use; *p; ) {
        if (!ident_char(*p)) { if (!put(body, &bw, p, 1)) return too_long(); p++; continue; }
        const char *q = p, *last_dot = NULL;
        while (*q && (ident_char(*q) || (*q == '.' && ident_char(q[1])))) { if (*q == '.') last_dot = q; q++; }
        if (!last_dot) { if (!put(body, &bw, p, (size_t)(q - p))) return too_long(); p = q; continue; }
        size_t ml = (size_t)(last_dot - p);
        KModule *m = NULL;
        KLoadResult r = loading.load(tool, (keel_slice_char){ ml, (char *)p }, &m);
        if (r == K_LOAD_NOT_FOUND) {
            fprintf(stderr, "cgen: error: module '%.*s' not found [module-not-found]\n", (int)ml, p);
                return 2;
        }
        if ((r != K_LOAD_OK && r != K_LOAD_ALREADY) || !m) { loading.diagnostics(tool, sink); return 1; }
        if (!generic_name) { generic_name = p; generic_len = ml; }
        char alias[32];
        int al = snprintf(alias, sizeof alias, "cgen_m%zu", aliases++);
        if (!put(imports, &iw, "import ", 7) || !put(imports, &iw, p, ml) || !put(imports, &iw, " as ", 4) ||
            !put(imports, &iw, alias, (size_t)al) || !put(imports, &iw, ";\n", 2) ||
            !put(body, &bw, alias, (size_t)al) || !put(body, &bw, last_dot, (size_t)(q - last_dot))) return too_long();
        p = q;
    }
    if (!generic_name) {
        fprintf(stderr, "cgen: error: '%s' does not name a modifier in full [invalid-instance]\n", use);
        return 2;
    }
    char *text = out->text;
    int tl = proto_fn.len
        ? snprintf(text, sizeof out->text, "module cgen_instance;\n%spriv %s%s cgen_x%s;\npriv void cgen_use(void) { (void)cgen_mp.%.*s(cgen_x); }\n",
                   imports, proto_array ? "array " : "", body, proto_array ? "[1]" : "", (int)proto_fn.len, proto_fn.ptr)
        : family
        ? snprintf(text, sizeof out->text, "module cgen_instance;\n%spriv array%s cgen_v[1];\npriv void cgen_use(void) { (void)cgen_m0.%.*s(cgen_v); }\n",
                   imports, body, (int)verb.len, verb.ptr)
        : snprintf(text, sizeof out->text, "module cgen_instance;\n%sinstance %s;\n", imports, body);
    (void)generic_len;
    if (tl < 0 || (size_t)tl >= sizeof out->text) return too_long();
    out->len = (size_t)tl;
    out->family = family;
    out->proto_fn = proto_fn;
    return 0;
}
