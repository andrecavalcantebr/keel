/* instance_use.c — generated from instance_use.k by cgen, C11 profile. */
#include "instance_use.h"
#include "loading.h"
#line 1 "instance_use.k"



















static bool instance_use_put(char *buf, size_t *w, const char *s, size_t n) {
    if (*w + n >= CGEN_USE_CAP) return false;
    memcpy(buf + *w, s, n);
    *w += n;
    buf[*w] = '\0';
    return true;
}

static bool instance_use_ident_char(char c) { return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); }


static int instance_use_too_long(void) {
    fprintf(stderr, "cgen: error: the instance use does not fit in %d bytes; adjust CGEN_USE_CAP [implementation-limit]\n", CGEN_USE_CAP);
    return 2;
}



int instance_use_parse(void *tool, KDiagnosticSink *sink, const char *use, CgenInstanceUse *out) {


    char imports[CGEN_USE_CAP] = "", body[CGEN_USE_CAP] = "";
    size_t iw = 0, bw = 0, aliases = 0;
    const char *generic_name = NULL;
    size_t generic_len = 0;



    const char *start = use;
    while (*start == ' ') start++;
    const char *wend = start;
    while (*wend && (instance_use_ident_char(*wend) || *wend == '.')) wend++;
    KModule *family = NULL;
    keel_slice_char verb = {0};
    if (memchr(start, '.', (size_t)(wend - start))) {
        KModule *m = NULL;
        KLoadResult r = loading_load(tool, (keel_slice_char){ (size_t)(wend - start), (char *)start }, &m);
        if ((r == K_LOAD_OK || r == K_LOAD_ALREADY) && m && m->ast && emit_instances_generic_without_modifier(m->ast, &verb)) {
            family = m;
            generic_name = start;
            generic_len = (size_t)(wend - start);
            if (!instance_use_put(imports, &iw, "import ", 7) || !instance_use_put(imports, &iw, start, generic_len) ||
                !instance_use_put(imports, &iw, " as cgen_m0;\n", 13)) return instance_use_too_long();
            aliases = 1;
        }
    }



    keel_slice_char proto_fn = {0};
    bool proto_array = false;
    const char *concrete = wend;
    if (!family) {
        const char *dot = NULL;
        for (const char *q = start; q < wend; q++) if (*q == '.') dot = q;
        KModule *m = NULL;
        if (dot && loading_load(tool, (keel_slice_char){ (size_t)(dot - start), (char *)start }, &m) != K_LOAD_NOT_FOUND && m && m->ast &&
            emit_instances_protocol_function(m->ast, (keel_slice_char){ (size_t)(wend - dot - 1), (char *)dot + 1 })) {
            proto_fn = (keel_slice_char){ (size_t)(wend - dot - 1), (char *)dot + 1 };
            generic_name = start;
            generic_len = (size_t)(dot - start);
            if (!instance_use_put(imports, &iw, "import ", 7) || !instance_use_put(imports, &iw, start, generic_len) ||
                !instance_use_put(imports, &iw, " as cgen_mp;\n", 13)) return instance_use_too_long();

            while (*concrete == ' ') concrete++;
            const char *ce = concrete;
            while (*ce && (instance_use_ident_char(*ce) || *ce == '.')) ce++;
            KModule *cm = NULL;
            keel_slice_char unused;
            if (memchr(concrete, '.', (size_t)(ce - concrete)) &&
                loading_load(tool, (keel_slice_char){ (size_t)(ce - concrete), (char *)concrete }, &cm) != K_LOAD_NOT_FOUND &&
                cm && cm->ast && emit_instances_generic_without_modifier(cm->ast, &unused)) {
                proto_array = true;
                if (!instance_use_put(imports, &iw, "import ", 7) || !instance_use_put(imports, &iw, concrete, (size_t)(ce - concrete)) ||
                    !instance_use_put(imports, &iw, " as cgen_ma;\n", 13)) return instance_use_too_long();
                concrete = ce;
            }
        }
    }

    if (!family && !proto_fn.len) {
        const char *dot = NULL;
        for (const char *q = start; q < wend; q++) if (*q == '.') dot = q;
        int wl = (int)(wend - start);
        if (!dot) {
            fprintf(stderr, "cgen: error: '%.*s' does not name a modifier in full [invalid-instance]\n", wl, start);
                return 2;
        }
        KModule *m = NULL;
        KLoadResult r = loading_load(tool, (keel_slice_char){ (size_t)(dot - start), (char *)start }, &m);
        if (r == K_LOAD_NOT_FOUND) {
            fprintf(stderr, "cgen: error: module '%.*s' not found [module-not-found]\n", (int)(dot - start), start);
                return 2;
        }
        if ((r != K_LOAD_OK && r != K_LOAD_ALREADY) || !m || !m->ast) { loading_diagnostics(tool, sink); return 1; }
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
        if (!instance_use_ident_char(*p)) { if (!instance_use_put(body, &bw, p, 1)) return instance_use_too_long(); p++; continue; }
        const char *q = p, *last_dot = NULL;
        while (*q && (instance_use_ident_char(*q) || (*q == '.' && instance_use_ident_char(q[1])))) { if (*q == '.') last_dot = q; q++; }
        if (!last_dot) { if (!instance_use_put(body, &bw, p, (size_t)(q - p))) return instance_use_too_long(); p = q; continue; }
        size_t ml = (size_t)(last_dot - p);
        KModule *m = NULL;
        KLoadResult r = loading_load(tool, (keel_slice_char){ ml, (char *)p }, &m);
        if (r == K_LOAD_NOT_FOUND) {
            fprintf(stderr, "cgen: error: module '%.*s' not found [module-not-found]\n", (int)ml, p);
                return 2;
        }
        if ((r != K_LOAD_OK && r != K_LOAD_ALREADY) || !m) { loading_diagnostics(tool, sink); return 1; }
        if (!generic_name) { generic_name = p; generic_len = ml; }
        char alias[32];
        int al = snprintf(alias, sizeof alias, "cgen_m%zu", aliases++);
        if (!instance_use_put(imports, &iw, "import ", 7) || !instance_use_put(imports, &iw, p, ml) || !instance_use_put(imports, &iw, " as ", 4) ||
            !instance_use_put(imports, &iw, alias, (size_t)al) || !instance_use_put(imports, &iw, ";\n", 2) ||
            !instance_use_put(body, &bw, alias, (size_t)al) || !instance_use_put(body, &bw, last_dot, (size_t)(q - last_dot))) return instance_use_too_long();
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
    if (tl < 0 || (size_t)tl >= sizeof out->text) return instance_use_too_long();
    out->len = (size_t)tl;
    out->family = family;
    out->proto_fn = proto_fn;
    return 0;
}
