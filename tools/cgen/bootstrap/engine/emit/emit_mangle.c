/* emit/emit_mangle.c — generated from emit/mangle.k by cgen, C11 profile. */
#include "emit/emit_mangle.h"
#line 1 "emit/mangle.k"














static void emit_mangle_put_c(emit_mangle_KOut *o, char c) {
    if (o->n < o->out.len) o->out.ptr[o->n] = c;
    o->n++;
}
static void emit_mangle_put_s(emit_mangle_KOut *o, const char *s) { while (*s) emit_mangle_put_c(o, *s++); }
static void emit_mangle_put_slice(emit_mangle_KOut *o, keel_slice_char s) {
    for (size_t i = 0; i < s.len; i++) emit_mangle_put_c(o, s.ptr[i]);
}


static void emit_mangle_put_module_symbol(emit_mangle_KOut *o, keel_slice_char mod) {
    for (size_t i = 0; i < mod.len; i++) emit_mangle_put_c(o, mod.ptr[i] == '.' ? '_' : mod.ptr[i]);
}


static bool emit_mangle_is_prelude(keel_slice_char mod) {
    return mod.len == 4 && memcmp(mod.ptr, "keel", 4) == 0;
}


static size_t emit_mangle_last_component_start(keel_slice_char mod) {
    size_t start = 0;
    for (size_t i = 0; i < mod.len; i++)
        if (mod.ptr[i] == '.') start = i + 1;
    return start;
}


static bool emit_mangle_is_last_component(keel_slice_char mod, keel_slice_char name) {
    size_t start = emit_mangle_last_component_start(mod);
    size_t len = mod.len - start;
    return len == name.len && memcmp(mod.ptr + start, name.ptr, len) == 0;
}


size_t emit_mangle_module_name(keel_slice_char mod, keel_slice_char out) {
    emit_mangle_KOut o = { out, 0 };
    emit_mangle_put_module_symbol(&o, mod);
    return o.n;
}








size_t emit_mangle_decl(keel_slice_char mod, keel_slice_char name, bool is_type, keel_slice_char out) {
    emit_mangle_KOut o = { out, 0 };
    if (emit_mangle_is_prelude(mod)) {
        emit_mangle_put_slice(&o, name);
    } else if (is_type && emit_mangle_is_last_component(mod, name)) {
        emit_mangle_put_module_symbol(&o, mod);
    } else {
        emit_mangle_put_module_symbol(&o, mod);
        emit_mangle_put_c(&o, '_');
        emit_mangle_put_slice(&o, name);
    }
    return o.n;
}






size_t emit_mangle_path(keel_slice_char mod, const char *ext, keel_slice_char out) {
    emit_mangle_KOut o = { out, 0 };
    size_t start = emit_mangle_last_component_start(mod);

    if (start != 0) {
        for (size_t i = 0; i < start - 1; i++) emit_mangle_put_c(&o, mod.ptr[i] == '.' ? '/' : mod.ptr[i]);
        emit_mangle_put_c(&o, '/');
    }
    emit_mangle_put_module_symbol(&o, mod);
    emit_mangle_put_s(&o, ext);
    return o.n;
}




size_t emit_mangle_instance_path(keel_slice_char mod, keel_slice_char symbol, const char *ext, keel_slice_char out) {
    emit_mangle_KOut o = { out, 0 };
    size_t start = emit_mangle_last_component_start(mod);
    if (start != 0) {
        for (size_t i = 0; i < start - 1; i++) emit_mangle_put_c(&o, mod.ptr[i] == '.' ? '/' : mod.ptr[i]);
        emit_mangle_put_c(&o, '/');
    }
    for (size_t i = 0; i < symbol.len; i++) emit_mangle_put_c(&o, symbol.ptr[i]);
    emit_mangle_put_s(&o, ext);
    return o.n;
}




size_t emit_mangle_guard(keel_slice_char file, keel_slice_char out) {
    emit_mangle_KOut o = { out, 0 };
    for (size_t i = 0; i < file.len; i++) {
        char c = file.ptr[i];
        if (c >= 'a' && c <= 'z') emit_mangle_put_c(&o, (char)(c - 'a' + 'A'));
        else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) emit_mangle_put_c(&o, c);
        else emit_mangle_put_c(&o, '_');
    }
    return o.n;
}



size_t emit_mangle_entry(keel_slice_char mod, keel_slice_char out) {
    emit_mangle_KOut o = { out, 0 };
    emit_mangle_put_s(&o, "main_");
    emit_mangle_put_module_symbol(&o, mod);
    emit_mangle_put_s(&o, ".c");
    return o.n;
}
