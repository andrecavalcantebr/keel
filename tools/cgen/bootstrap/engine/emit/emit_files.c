/* emit/emit_files.c — generated from emit/files.k by cgen, C11 profile. */
#include "emit/emit_files.h"
#include "emit/emit_decls.h"
#include "emit/emit_extents.h"
#include "emit/emit_generic.h"
#include "emit/emit_instances.h"
#include "emit/emit_lines.h"
#include "emit/emit_mangle.h"
#include "emit/emit_shared.h"
#include "emit/emit_supported.h"
#include "emit/emit_use_paths.h"
#include "emit/emit_uses.h"
#include "emit/emit_writer.h"
#line 1 "emit/files.k"





























static void emit_files_raw(Emit *e, const char *s) { emit_writer_raw(&e->w, (keel_slice_char){ strlen(s), (char *)s }); }
static void emit_files_raw_slice(Emit *e, keel_slice_char s) { emit_writer_raw(&e->w, s); }











static bool emit_files_is_directive_opaque(const KAst *ast, const KAstNode *n) {
    return n->kind == K_AST_OPAQUE && keel_buffer_KLexeme_ptr(&ast->tokens, n->first)->directive;
}

static void emit_files_type_h_body(Emit *e) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        size_t a, b;
        if (emit_generic_generic_out(ast, n)) continue;
        if (emit_files_is_directive_opaque(ast, n)) {
            a = emit_shared_line_start(e, emit_shared_first_off(e, n));
            if (a < e->done) a = e->done;
            b = emit_shared_line_end(e, emit_shared_last_end(e, n) - 1);
            if (a < b) { emit_lines_emit_opaque_range(e, a, b); e->done = b; }
            continue;
        }
        switch (n->kind) {
        case K_AST_IMPORT_C:
            a = emit_shared_line_start(e, emit_shared_first_off(e, n));
            if (a >= e->done) {
                emit_decls_emit_import(e, n, a);
                e->done = emit_shared_line_end(e, emit_shared_last_end(e, n));
            }
            break;
        case K_AST_CONSTEXPR:
            a = emit_shared_line_start(e, emit_shared_first_off(e, n));
            b = emit_shared_line_end(e, emit_shared_last_end(e, n));
            if (e->opt.c23) emit_lines_emit_range(e, a, b, K_EMIT_TYPE_H);
            else emit_decls_emit_constexpr_c11(e, n);
            e->done = b;
            break;
        case K_AST_TAGS:
        case K_AST_TYPE:
        case K_AST_OPAQUE: {
            size_t declarators = emit_shared_aggregate_declarators(ast, n);
            a = emit_shared_line_start(e, emit_shared_first_off(e, n));
            if (a < e->done) a = e->done;
            size_t last = declarators == SIZE_MAX ? n->end - 1 : declarators - 1;
            b = emit_shared_line_end(e, emit_shared_tok_end(ast, last) - 1);
            if (a < b) { emit_lines_emit_range(e, a, b, K_EMIT_TYPE_H); e->done = b; }
            break;
        }
        case K_AST_EXTERN_C:
            if (!emit_decls_extern_c_type_h(ast, n)) break;
            if (emit_decls_extern_c_inline(ast, n)) {
                emit_decls_extern_c_text(e, n);
                e->done = emit_shared_line_end(e, emit_shared_last_end(e, n));
                break;
            }
            emit_decls_extern_c_lines(e, n, &a, &b);
            if (a < e->done) a = e->done;
            if (a < b) { emit_lines_emit_opaque_range(e, a, b); e->done = b; }
            break;
        default:
            break;
        }
    }
}










static bool emit_files_header_function(const Emit *e, const KAstNode *n) {
    (void)e;
    return n->kind == K_AST_FUNCTION && n->body_first != SIZE_MAX && (n->is_public || n->is_inline);
}



static bool emit_files_header_body(const Emit *e, const KAstNode *n) {
    if (n->body_first == SIZE_MAX) return false;
    if (e->inst && e->inst->proto_fn.len) return true;
    return emit_decls_is_pub_inline(e->ast, n) || (n->kind == K_AST_FUNCTION && n->is_inline);
}

static void emit_files_h_body(Emit *e) {
    emit_uses_h_forward_decls(e);
    for (size_t i = 0; i < e->ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (emit_decls_skip(e, n)) continue;
        if (emit_files_header_function(e, n)) emit_decls_emit_proto(e, n);
        else if (n->kind == K_AST_VARIABLE && n->is_public) {

            const KAstNode *prev = i ? keel_buffer_KAstNode_ptr(&e->ast->nodes, i - 1) : NULL;
            if (!prev || prev->first != n->first) emit_decls_emit_extern(e, i, NULL);
            else if (emit_shared_aggregate_declarators(e->ast, prev) != SIZE_MAX) emit_decls_emit_extern(e, i, prev);
        }
        else if (n->kind == K_AST_TYPE && emit_shared_is_extent(e->ast, n)) emit_extents_extent_protos(e, n);
        else if (n->kind == K_AST_EXTERN_C && !emit_decls_extern_c_type_h(e->ast, n) && !emit_decls_extern_c_priv(e->ast, n)) {

            if (emit_decls_extern_c_inline(e->ast, n)) { emit_decls_extern_c_text(e, n); continue; }
            size_t a, b;
            emit_decls_extern_c_lines(e, n, &a, &b);
            if (a < b) emit_lines_emit_opaque_range(e, a, b);
        }
    }

    bool blank = false;
    for (size_t i = 0; i < e->ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        bool is_ext = n->kind == K_AST_TYPE && emit_shared_is_extent(e->ast, n);
        if (emit_decls_skip(e, n) || !(emit_files_header_body(e, n) || is_ext)) continue;
        if (!blank) {
            emit_files_raw(e, "\n");

            if (emit_uses_h_body_includes(e)) emit_files_raw(e, "\n");
            blank = true;
        }
        if (is_ext) { emit_extents_extent_bodies(e, n); continue; }
        emit_lines_emit_range(e, emit_shared_line_start(e, emit_shared_first_off(e, n)), emit_shared_line_end(e, emit_shared_last_end(e, n)), K_EMIT_H);
    }
}

static bool emit_files_type_h_has_content(const Emit *e) {
    for (size_t i = 0; i < e->ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (emit_generic_generic_out(e->ast, n)) continue;
        KAstKind k = n->kind;
        if (k == K_AST_IMPORT_C || k == K_AST_TYPE || k == K_AST_OPAQUE || k == K_AST_CONSTEXPR || k == K_AST_TAGS) return true;
        if (k == K_AST_EXTERN_C && emit_decls_extern_c_type_h(e->ast, n)) return true;
    }
    return false;
}

static bool emit_files_h_has_content(const Emit *e) {
    for (size_t i = 0; i < e->ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (emit_decls_skip(e, n)) continue;
        if (emit_files_header_function(e, n) || (n->kind == K_AST_VARIABLE && n->is_public)) return true;
        if (n->kind == K_AST_TYPE && emit_shared_is_extent(e->ast, n)) return true;
        if (n->kind == K_AST_EXTERN_C && !emit_decls_extern_c_type_h(e->ast, n) && !emit_decls_extern_c_priv(e->ast, n)) return true;
    }
    return false;
}





static keel_slice_char emit_files_fit(Emit *e, char *buf, size_t need) {
    if (need > NAME_CAP) emit_shared_limit(e, K_EMIT_LIMIT_NAME);
    return (keel_slice_char){ need <= NAME_CAP ? need : 0, buf };
}






static void emit_files_emit_header(Emit *e, KEmitFile which) {
    bool type_file = which == K_EMIT_TYPE_H;
    bool c23 = e->opt.c23;
    bool in_keel = emit_shared_is_keel(e->module);
    char path_buf[NAME_CAP], guard_buf[NAME_CAP], type_buf[NAME_CAP];
    char own_buf[NAME_CAP];
    const char *ext = type_file ? ".type.h" : ".h";
    keel_slice_char path = emit_files_fit(e, path_buf, e->inst
        ? emit_mangle_instance_path(e->inst->module, k_emit_unit(e->inst), ext, (keel_slice_char){ NAME_CAP, path_buf })
        : emit_mangle_path(e->module, ext, (keel_slice_char){ NAME_CAP, path_buf }));
    keel_slice_char guard = emit_files_fit(e, guard_buf, emit_mangle_guard(path, (keel_slice_char){ NAME_CAP, guard_buf }));
    keel_slice_char type_path = emit_files_fit(e, type_buf, e->inst
        ? emit_mangle_instance_path(e->inst->module, k_emit_unit(e->inst), ".type.h", (keel_slice_char){ NAME_CAP, type_buf })
        : emit_mangle_path(e->module, ".type.h", (keel_slice_char){ NAME_CAP, type_buf }));

    keel_slice_char own_type = emit_files_fit(e, own_buf, emit_mangle_path(e->module, ".type.h", (keel_slice_char){ NAME_CAP, own_buf }));
    if (!e->ok) return;

    bool has_content = type_file ? emit_files_type_h_has_content(e) : emit_files_h_has_content(e);



    bool block = !(type_file && in_keel) || !c23;

    emit_files_raw(e, "/* ");
    emit_files_raw_slice(e, path);
    emit_files_raw(e, " " EM_DASH " generated from ");
    emit_files_raw_slice(e, e->src_path);
    emit_files_raw(e, c23 ? " by cgen, C23 profile. */\n" : " by cgen, C11 profile. */\n");
    emit_files_raw(e, "#ifndef "); emit_files_raw_slice(e, guard);
    emit_files_raw(e, "\n#define "); emit_files_raw_slice(e, guard);
    emit_files_raw(e, "\n\n");
    if (type_file && in_keel) {
        if (!c23) emit_files_raw(e, "#include <stdbool.h>\n#include <assert.h>\n");
    } else if (type_file) {
        emit_files_raw(e, "#include \"keel.type.h\"\n");
        if (!e->inst && emit_uses_type_h_includes(e)) block = false;
    } else {
        emit_files_raw(e, "#include \""); emit_files_raw_slice(e, type_path); emit_files_raw(e, "\"\n");
        if (e->inst && emit_decls_uses_share(e)) { emit_files_raw(e, "#include \""); emit_files_raw_slice(e, own_type); emit_files_raw(e, "\"\n"); }
        emit_uses_h_type_includes(e);
    }
    if (block && has_content) emit_files_raw(e, "\n");
    if (type_file) emit_files_type_h_body(e);
    else emit_files_h_body(e);
    if (block || has_content) emit_files_raw(e, "\n");
    emit_files_raw(e, "#endif /* "); emit_files_raw_slice(e, guard); emit_files_raw(e, " */\n");
}

void emit_files_instance_h(Emit *e) { emit_files_emit_header(e, K_EMIT_H); }



void emit_files_instance_c(Emit *e) {
    char c_buf[NAME_CAP], h_buf[NAME_CAP];
    keel_slice_char c_path = emit_files_fit(e, c_buf, emit_mangle_instance_path(e->inst->module, k_emit_unit(e->inst), ".c", (keel_slice_char){ NAME_CAP, c_buf }));
    keel_slice_char h_path = emit_files_fit(e, h_buf, emit_mangle_instance_path(e->inst->module, k_emit_unit(e->inst), ".h", (keel_slice_char){ NAME_CAP, h_buf }));
    if (!e->ok) return;
    emit_files_raw(e, "/* ");
    emit_files_raw_slice(e, c_path);
    emit_files_raw(e, " " EM_DASH " generated from ");
    emit_files_raw_slice(e, e->src_path);
    emit_files_raw(e, e->opt.c23 ? " by cgen, C23 profile. */\n" : " by cgen, C11 profile. */\n");
    emit_files_raw(e, "#include \""); emit_files_raw_slice(e, h_path); emit_files_raw(e, "\"\n");
    Includes s = { .n = 0 };
    emit_uses_unit_includes(e, &s, NULL, 0);
    emit_uses_sort_includes(&s);
    for (size_t k = 0; k < s.n && e->ok; k++) {
        if (s.len[k] != h_path.len || memcmp(s.path[k], h_path.ptr, h_path.len) != 0) emit_use_paths_raw_include(e, s.path[k], s.len[k]);
    }
    emit_instances_out_of_line(e);
}




static void emit_files_emit_c(Emit *e) {
    char c_buf[NAME_CAP], h_buf[NAME_CAP];
    keel_slice_char c_path = emit_files_fit(e, c_buf, emit_mangle_path(e->module, ".c", (keel_slice_char){ NAME_CAP, c_buf }));
    keel_slice_char h_path = emit_files_fit(e, h_buf, emit_mangle_path(e->module, ".h", (keel_slice_char){ NAME_CAP, h_buf }));
    if (!e->ok) return;
    emit_files_raw(e, "/* ");
    emit_files_raw_slice(e, c_path);
    emit_files_raw(e, " " EM_DASH " generated from ");
    emit_files_raw_slice(e, e->src_path);
    emit_files_raw(e, e->opt.c23 ? " by cgen, C23 profile. */\n" : " by cgen, C11 profile. */\n");
    emit_files_raw(e, "#include \""); emit_files_raw_slice(e, h_path); emit_files_raw(e, "\"\n");



    bool places = emit_instances_places_instances(e->ast);
    if (places && emit_instances_only_places(e->ast)) { emit_instances_placement_c(e); return; }
    emit_uses_use_includes(e);

    size_t len = e->ast->source.len;
    char nl[] = "\n";
    size_t written = 0;
    for (size_t a = 0; a < len && e->ok; ) {
        size_t b = emit_shared_line_end(e, a);
        a = emit_lines_left_of_line(e, written, a, b);
        if (a == b) continue;
        bool empty = false, fn = false, opaque = false;
        const KAstNode *inl = NULL;
        for (size_t i = emit_shared_nodes_from(e, a); i < e->ast->nodes.len; i++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
            if (emit_shared_node_past(e, n, b)) break;
            if (n->is_draft || !emit_shared_overlaps(e, n, a, b)) continue;
            size_t declarators = emit_shared_aggregate_declarators(e->ast, n);
            if (declarators != SIZE_MAX) {

                if (emit_shared_tok_off(e->ast, declarators) < b) fn = true;
                while (i + 1 < e->ast->nodes.len) {
                    const KAstNode *next = keel_buffer_KAstNode_ptr(&e->ast->nodes, i + 1);
                    if (next->first != n->first || next->kind != K_AST_VARIABLE) break;
                    i++;
                }
                continue;
            }
            if (emit_decls_is_pub_inline(e->ast, n)) empty = true;


            else if (n->kind == K_AST_FUNCTION && emit_generic_generic_out(e->ast, n)) empty = true;
            else if (n->kind == K_AST_FUNCTION || n->kind == K_AST_VARIABLE) fn = true;
            else if (n->kind == K_AST_EXTERN_C && emit_decls_extern_c_priv(e->ast, n)) {


                if (emit_decls_extern_c_inline(e->ast, n)) { inl = n; continue; }
                size_t ba, bb;
                emit_decls_extern_c_lines(e, n, &ba, &bb);
                if (a < ba || b > bb) empty = true;
                else opaque = true;
            }
            else empty = true;
        }
        if (fn && empty) { e->ok = false; return; }
        if (inl) {

            if (inl->body_first >= inl->body_end) {
                if (!emit_writer_at(&e->w, emit_shared_line_at(e, a), (keel_slice_char){ 1, nl })) e->ok = false;
            } else {
                emit_decls_extern_c_text(e, inl);
                if (emit_lines_spanned_end(e) > b) written = emit_lines_spanned_end(e);
            }
        } else if (empty) {
            if (!emit_writer_at(&e->w, emit_shared_line_at(e, a), (keel_slice_char){ 1, nl })) e->ok = false;
        } else if (opaque) {
            emit_lines_emit_opaque_range(e, a, b);
        } else {
            emit_lines_emit_split(e, emit_shared_line_at(e, a), a, b, K_EMIT_C);
            if (emit_lines_spanned_end(e) > b) written = emit_lines_spanned_end(e);
        }
        a = b;
    }
    if (places && e->ok) emit_instances_placement_bodies(e);
}



static bool emit_files_main_takes_args(const Emit *e) {
    const KAst *ast = e->ast;
    if (!ast) return true;
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end || !emit_shared_text_is(emit_shared_tok(ast, n->name_first), "main")) continue;
        size_t open = n->name_first + 1;
        return !(emit_shared_text_is(emit_shared_tok(ast, open + 1), ")") ||
                 (emit_shared_text_is(emit_shared_tok(ast, open + 1), "void") && emit_shared_text_is(emit_shared_tok(ast, open + 2), ")")));
    }
    return true;
}


static void emit_files_emit_entry(Emit *e) {
    char entry_buf[NAME_CAP], h_buf[NAME_CAP], sym_buf[NAME_CAP];
    keel_slice_char entry = emit_files_fit(e, entry_buf, emit_mangle_entry(e->module, (keel_slice_char){ NAME_CAP, entry_buf }));
    keel_slice_char header = emit_files_fit(e, h_buf, emit_mangle_path(e->module, ".h", (keel_slice_char){ NAME_CAP, h_buf }));
    keel_slice_char main_name = { 4, (char *)"main" };
    keel_slice_char sym = emit_files_fit(e, sym_buf, emit_mangle_decl(e->module, main_name, false, (keel_slice_char){ NAME_CAP, sym_buf }));
    if (!e->ok) return;
    emit_files_raw(e, "/* "); emit_files_raw_slice(e, entry); emit_files_raw(e, " " EM_DASH " entry unit, generated by --main ");
    emit_files_raw_slice(e, e->module); emit_files_raw(e, ". */\n");
    emit_files_raw(e, "#include \""); emit_files_raw_slice(e, header); emit_files_raw(e, "\"\n");
    if (emit_files_main_takes_args(e)) {
        emit_files_raw(e, "int main(int argc, char **argv) { return "); emit_files_raw_slice(e, sym);
        emit_files_raw(e, "(argc, argv); }\n");
    } else {
        emit_files_raw(e, "int main(void) { return "); emit_files_raw_slice(e, sym);
        emit_files_raw(e, "(); }\n");
    }
}






const char *emit_files_limit_text(size_t code) {
    switch (code) {
    case K_EMIT_LIMIT_LINE:
        return "a generated line needs more than LINE_CAP = " EM_STR(LINE_CAP)
               " bytes (engine/emit/emit_internal.h); break that source line into several lines (the limit is per line, not per file)";
    case K_EMIT_LIMIT_EDITS:
        return "a source line needs more than MAX_EDITS = " EM_STR(MAX_EDITS)
               " edits (engine/emit/emit_internal.h); break that source line into several lines";
    case K_EMIT_LIMIT_SCRATCH:
        return "the text of a line's edits needs more than SCRATCH_CAP = " EM_STR(SCRATCH_CAP)
               " bytes (engine/emit/emit_internal.h); break that source line into several lines, or use fewer or shorter names (a `match` with many labels is one line)";
    case K_EMIT_LIMIT_NAME:
        return "a generated name or path needs more than NAME_CAP = " EM_STR(NAME_CAP)
               " bytes (engine/emit/emit_internal.h); shorten the name";
    case K_EMIT_LIMIT_INCLUDES:
        return "a file needs more than MAX_INCLUDES = " EM_STR(MAX_INCLUDES)
               " includes (engine/emit/emit_internal.h); split the module's imports";
    case K_EMIT_LIMIT_HEADER:
        return "the header of a parallel block needs more than PAR_HEADER_CAP = " EM_STR(PAR_HEADER_CAP)
               " bytes (engine/emit/emit_internal.h); shorten the block's names";
    default:
        return NULL;
    }
}


void emit_files_say_refusal(Emit *e, KEmitRefusal *r) {
    if (!r || e->refuse_tok == SIZE_MAX) return;
    KToken t = emit_shared_tok(e->ast, e->refuse_tok);
    size_t off = emit_shared_tok_off(e->ast, e->refuse_tok);
    r->line = emit_shared_line_at(e, off);
    r->col = off - emit_shared_line_start(e, off) + 1;
    r->tok = t.ptr;
    r->tok_len = t.len;
    r->what = e->refuse_what ? e->refuse_what : "this construction";
}

size_t emit_files_file(const KAst *ast, keel_slice_char mod_name, keel_slice_char src_path,
                   KEmitFile which, KEmitOptions opt, keel_slice_char out) {
    Emit e;
    e.ast = ast;
    e.module = mod_name;
    e.src_path = src_path;
    e.opt = opt;
    e.inst = NULL;
    e.spanned_end = 0;
    e.pending_cap = NULL;
    e.done = 0;
    e.cache_off = 0;
    e.cmt_gap = SIZE_MAX;
    e.nodes_floor = 0; e.floor_a = 0; e.nodes_sorted = 0;
    e.idle_fn = NULL;
    e.cache_line = 1;
    e.ok = true;
    e.limit = 0;
    e.at_line = 0;
    e.limit_line = 0;
    e.refuse_tok = SIZE_MAX;
    e.refuse_what = NULL;
    e.n = 0;
    e.block_ordinal = 0;
    e.scratch_n = 0;
    emit_writer_init(&e.w, out, src_path, opt.line_on);

    if (which == K_EMIT_ENTRY) {
        emit_files_emit_entry(&e);
    } else {
        if (!emit_supported_supported(&e)) { emit_files_say_refusal(&e, opt.refusal); return K_EMIT_UNSUPPORTED; }
        if (which == K_EMIT_C) emit_files_emit_c(&e);
        else emit_files_emit_header(&e, which);
    }
    if (!e.ok) {
        if (!e.limit) emit_files_say_refusal(&e, opt.refusal);
        else if (opt.refusal) opt.refusal->line = e.limit_line;
        return e.limit ? e.limit : K_EMIT_UNSUPPORTED;
    }
    return emit_writer_len(&e.w);
}
