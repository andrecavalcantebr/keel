/*
   FILE: mangle.k
   DESC: Emitter: mangling of file-level names
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/mangle.k — file-level names (mangle.h; backend §2.1, §4.1,
 * §4.2, §5.8; cgen design §5.3). Plain concatenation, no table. No I/O. */
module emit.mangle;
import_c <string.h>;
import_c "engine/emit/mangle.h";

typedef struct { keel_slice_char out; size_t n; } KOut;
priv void put_c(KOut *o, char c) {
    if (o->n < o->out.len) o->out.ptr[o->n] = c;
    o->n++;
}
priv void put_s(KOut *o, const char *s) { while (*s) put_c(o, *s++); }
priv void put_slice(KOut *o, keel_slice_char s) {
    for (size_t i = 0; i < s.len; i++) put_c(o, s.ptr[i]);
}

/* the module symbol: "app.cfg" -> "app_cfg" (backend §2.1, rule 1) */
priv void put_module_symbol(KOut *o, keel_slice_char mod) {
    for (size_t i = 0; i < mod.len; i++) put_c(o, mod.ptr[i] == '.' ? '_' : mod.ptr[i]);
}

/* the prelude module: the whole name is "keel" (backend §4.2) */
priv bool is_prelude(keel_slice_char mod) {
    return mod.len == 4 && memcmp(mod.ptr, "keel", 4) == 0;
}

/* where the last component of module starts: 0, or just after the last '.' */
priv size_t last_component_start(keel_slice_char mod) {
    size_t start = 0;
    for (size_t i = 0; i < mod.len; i++)
        if (mod.ptr[i] == '.') start = i + 1;
    return start;
}

/* the last component of module equals name (exact spelling) */
priv bool is_last_component(keel_slice_char mod, keel_slice_char name) {
    size_t start = last_component_start(mod);
    size_t len = mod.len - start;
    return len == name.len && memcmp(mod.ptr + start, name.ptr, len) == 0;
}

/* "app.cfg" -> "app_cfg"; "keel" -> "keel"; "net.http.server" -> "net_http_server". */
pub size_t module_name(keel_slice_char mod, keel_slice_char out) {
    KOut o = { out, 0 };
    put_module_symbol(&o, mod);
    return o.n;
}

/* The C name of a declaration of the module: "<module symbol>_<name>".
 * "app.cfg", "MAX" -> "app_cfg_MAX"; "hello", "main" -> "hello_main".
 * For a type or a modifier (`is_type`), a name equal to the module's last
 * component is not repeated (backend §2.1, rule 2): "keel.arena", "arena" ->
 * "keel_arena". A function or variable of that name is concatenated as usual:
 * "app.cfg", "cfg" -> "app_cfg_cfg".
 * The prelude keeps the spelling (backend §4.2, rule 1): "keel", "i8" -> "i8". */
pub size_t decl(keel_slice_char mod, keel_slice_char name, bool is_type, keel_slice_char out) {
    KOut o = { out, 0 };
    if (is_prelude(mod)) {
        put_slice(&o, name);                       /* "i8" stays "i8" */
    } else if (is_type && is_last_component(mod, name)) {
        put_module_symbol(&o, mod);             /* "keel.arena", "arena" -> keel_arena */
    } else {
        put_module_symbol(&o, mod);
        put_c(&o, '_');
        put_slice(&o, name);
    }
    return o.n;
}

/* The path of a generated file, relative to --dest-dir (backend §4.1, rules 5
 * and 6): the parent components are directories, the file is the symbol.
 * `ext` is ".type.h", ".h" or ".c".
 * "app.cfg", ".type.h" -> "app/app_cfg.type.h"; "keel", ".h" -> "keel.h";
 * "net.http.server", ".c" -> "net/http/net_http_server.c". */
pub size_t path(keel_slice_char mod, const char *ext, keel_slice_char out) {
    KOut o = { out, 0 };
    size_t start = last_component_start(mod);
    /* the parent components are directories: "net.http.server" -> "net/http/" */
    if (start != 0) {
        for (size_t i = 0; i < start - 1; i++) put_c(&o, mod.ptr[i] == '.' ? '/' : mod.ptr[i]);
        put_c(&o, '/');
    }
    put_module_symbol(&o, mod);
    put_s(&o, ext);
    return o.n;
}

/* The path of an instance's file: the generic module's directory and the
 * instance's own symbol. "coll", "coll_stack_i32", ".h" -> "coll_stack_i32.h";
 * "keel.buffer", "keel_buffer_i32", ".type.h" -> "keel/keel_buffer_i32.type.h". */
pub size_t instance_path(keel_slice_char mod, keel_slice_char symbol, const char *ext, keel_slice_char out) {
    KOut o = { out, 0 };
    size_t start = last_component_start(mod);
    if (start != 0) {
        for (size_t i = 0; i < start - 1; i++) put_c(&o, mod.ptr[i] == '.' ? '/' : mod.ptr[i]);
        put_c(&o, '/');
    }
    for (size_t i = 0; i < symbol.len; i++) put_c(&o, symbol.ptr[i]);
    put_s(&o, ext);
    return o.n;
}

/* The include guard of a path (cgen design §5.3): upper case, and every
 * byte outside [A-Z0-9] becomes '_'.
 * "app/app_cfg.type.h" -> "APP_APP_CFG_TYPE_H"; "keel.h" -> "KEEL_H". */
pub size_t guard(keel_slice_char file, keel_slice_char out) {
    KOut o = { out, 0 };
    for (size_t i = 0; i < file.len; i++) {
        char c = file.ptr[i];
        if (c >= 'a' && c <= 'z') put_c(&o, (char)(c - 'a' + 'A'));
        else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) put_c(&o, c);
        else put_c(&o, '_');
    }
    return o.n;
}

/* The entry unit of --main (backend §5.8), at the root of --dest-dir:
 * "app.cx" -> "main_app_cx.c"; "hello" -> "main_hello.c". */
pub size_t entry(keel_slice_char mod, keel_slice_char out) {
    KOut o = { out, 0 };
    put_s(&o, "main_");
    put_module_symbol(&o, mod);
    put_s(&o, ".c");
    return o.n;
}
