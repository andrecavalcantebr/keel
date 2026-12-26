/*
   FILE: files.k
   DESC: The files of a module: the .h, the .type.h, the .c and
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/files.k — the files of a module: the .h, the .type.h, the .c and
 * the entry unit, each written from the nodes of the module (emit_types.h; backend §4.1,
 * §4.3.2, §5.8; cgen design §8.3). file is the call the tool makes (emit.h). No I/O,
 * no allocation. instance_h and instance_c are the .h and the .c of an instance; the
 * instances (instances.k) call them by their C name, as the modules that precede it do. */
module emit.files;
import emit.instances;
import_c <string.h>;
import emit.decls;
import emit.extents;
import emit.generic;
import emit.lines;
import emit.mangle;
import emit.shared;
import emit.supported;
import emit.use_paths;
import emit.uses;
import emit.writer;
import_c "engine/emit/emit_types.h";
#define EM_DASH "\xE2\x80\x94"  /* U+2014: the dash of every header comment */

/* ---- raw text ---- */
priv void raw(Emit *e, const char *s) { emit.writer.raw(&e->w, (keel_slice_char){ strlen(s), (char *)s }); }
priv void raw_slice(Emit *e, keel_slice_char s) { emit.writer.raw(&e->w, s); }


/* .type.h: the typedefs, the opaque C, the import_c lines and the body of
 * `extern_c [type_h]`, each with its own .k line (cgen design §8.3). A line
 * shared by two constructions (two typedefs) is written once. */
/* an K_AST_OPAQUE node that is a run of preprocessor directive lines (engine/ast.k):
 * a file-level directive goes to the .type.h, in its place among the types and
 * preserved (keel-spec §4.1, rule 13; backend §4.1, row "diretiva de topo"): it
 * precedes the types that use it, and the .type.h is the one layer an instance of
 * a generic reaches. An unrecognized top-level C declaration (the same AST kind, a
 * different source) is written here too, "o conteúdo, intacto". */
priv bool is_directive_opaque(const KAst *ast, const KAstNode *n) {
    return n->kind == K_AST_OPAQUE && keel_buffer_KLexeme_ptr(&ast->tokens, n->first)->directive;
}

priv void type_h_body(Emit *e) {
    const KAst *ast = e->ast;
    for (size_t i = 0; i < ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        size_t a, b;
        if (emit.generic.generic_out(ast, n)) continue;
        if (is_directive_opaque(ast, n)) {
            a = emit.shared.line_start(e, emit.shared.first_off(e, n));
            if (a < e->done) a = e->done;
            b = emit.shared.line_end(e, emit.shared.last_end(e, n) - 1);   /* a directive token ends past its newline */
            if (a < b) { emit.lines.emit_opaque_range(e, a, b); e->done = b; }
            continue;
        }
        switch (n->kind) {
        case K_AST_IMPORT_C:
            a = emit.shared.line_start(e, emit.shared.first_off(e, n));
            if (a >= e->done) {
                emit.decls.emit_import(e, n, a);
                e->done = emit.shared.line_end(e, emit.shared.last_end(e, n));
            }
            break;
        case K_AST_CONSTEXPR:
            a = emit.shared.line_start(e, emit.shared.first_off(e, n));
            b = emit.shared.line_end(e, emit.shared.last_end(e, n));
            if (e->opt.c23) emit.lines.emit_range(e, a, b, K_EMIT_TYPE_H);
            else emit.decls.emit_constexpr_c11(e, n);
            e->done = b;
            break;
        case K_AST_TAGS:
        case K_AST_TYPE:
        case K_AST_OPAQUE: {
            size_t declarators = emit.shared.aggregate_declarators(ast, n);
            a = emit.shared.line_start(e, emit.shared.first_off(e, n));
            if (a < e->done) a = e->done;
            size_t last = declarators == SIZE_MAX ? n->end - 1 : declarators - 1;
            b = emit.shared.line_end(e, emit.shared.tok_end(ast, last) - 1);
            if (a < b) { emit.lines.emit_range(e, a, b, K_EMIT_TYPE_H); e->done = b; }
            break;
        }
        case K_AST_EXTERN_C:
            if (!emit.decls.extern_c_type_h(ast, n)) break;   /* the plain and the priv forms: h_body and emit_c */
            if (emit.decls.extern_c_inline(ast, n)) {
                emit.decls.extern_c_text(e, n);
                e->done = emit.shared.line_end(e, emit.shared.last_end(e, n));
                break;
            }
            emit.decls.extern_c_lines(e, n, &a, &b);
            if (a < e->done) a = e->done;
            if (a < b) { emit.lines.emit_opaque_range(e, a, b); e->done = b; }
            break;
        default:
            break;
        }
    }
}


/* A function of the .h: a `pub` one, or any `inline` one — `priv inline` is
 * `static inline` too, under its own name, never exported (backend §4.3.2,
 * rule 6: privacy is by name, not by linkage). In a generic module this
 * reaches a `priv inline` that names neither `T` nor the modifier: it does
 * not belong to any one instance (emit_decls_skip keeps it out of those), so it is
 * the bare module's own .h that writes it once — the same file a `pub` one
 * of these already shares, never replicated, so two instances in the same
 * translation unit cannot redefine it. */
priv bool header_function(const Emit *e, const KAstNode *n) {
    (void)e;
    return n->kind == K_AST_FUNCTION && n->body_first != SIZE_MAX && (n->is_public || n->is_inline);
}

/* a `pub inline` function, any other `inline` one (same note as above), or in
 * an instance a function over a protocol: its body is in the .h */
priv bool header_body(const Emit *e, const KAstNode *n) {
    if (n->body_first == SIZE_MAX) return false;
    if (e->inst && e->inst->proto_fn.len) return true;
    return emit.decls.is_pub_inline(e->ast, n) || (n->kind == K_AST_FUNCTION && n->is_inline);
}

priv void h_body(Emit *e) {
    emit.uses.h_forward_decls(e);
    for (size_t i = 0; i < e->ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (emit.decls.skip(e, n)) continue;
        if (header_function(e, n)) emit.decls.emit_proto(e, n);
        else if (n->kind == K_AST_VARIABLE && n->is_public) {
            /* a declaration of several declarators: written at its first node only */
            const KAstNode *prev = i ? keel_buffer_KAstNode_ptr(&e->ast->nodes, i - 1) : NULL;
            if (!prev || prev->first != n->first) emit.decls.emit_extern(e, i, NULL);
            else if (emit.shared.aggregate_declarators(e->ast, prev) != SIZE_MAX) emit.decls.emit_extern(e, i, prev);
        }
        else if (n->kind == K_AST_TYPE && emit.shared.is_extent(e->ast, n)) emit.extents.extent_protos(e, n);
        else if (n->kind == K_AST_EXTERN_C && !emit.decls.extern_c_type_h(e->ast, n) && !emit.decls.extern_c_priv(e->ast, n)) {
            /* a plain extern_c: its text, in its place among the prototypes (backend §4.3.2, rule 9) */
            if (emit.decls.extern_c_inline(e->ast, n)) { emit.decls.extern_c_text(e, n); continue; }
            size_t a, b;
            emit.decls.extern_c_lines(e, n, &a, &b);
            if (a < b) emit.lines.emit_opaque_range(e, a, b);
        }
    }
    /* then the bodies of the `pub inline` functions, each with its own .k lines */
    bool blank = false;
    for (size_t i = 0; i < e->ast->nodes.len && e->ok; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        bool is_ext = n->kind == K_AST_TYPE && emit.shared.is_extent(e->ast, n);
        if (emit.decls.skip(e, n) || !(header_body(e, n) || is_ext)) continue;
        if (!blank) {
            raw(e, "\n");
            /* section 3: the .h of what the bodies call (backend §4.3.2, rule 3) */
            if (emit.uses.h_body_includes(e)) raw(e, "\n");
            blank = true;
        }
        if (is_ext) { emit.extents.extent_bodies(e, n); continue; }
        emit.lines.emit_range(e, emit.shared.line_start(e, emit.shared.first_off(e, n)), emit.shared.line_end(e, emit.shared.last_end(e, n)), K_EMIT_H);
    }
}

priv bool type_h_has_content(const Emit *e) {
    for (size_t i = 0; i < e->ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (emit.generic.generic_out(e->ast, n)) continue;
        KAstKind k = n->kind;
        if (k == K_AST_IMPORT_C || k == K_AST_TYPE || k == K_AST_OPAQUE || k == K_AST_CONSTEXPR || k == K_AST_TAGS) return true;
        if (k == K_AST_EXTERN_C && emit.decls.extern_c_type_h(e->ast, n)) return true;
    }
    return false;
}

priv bool h_has_content(const Emit *e) {
    for (size_t i = 0; i < e->ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
        if (emit.decls.skip(e, n)) continue;
        if (header_function(e, n) || (n->kind == K_AST_VARIABLE && n->is_public)) return true;
        if (n->kind == K_AST_TYPE && emit.shared.is_extent(e->ast, n)) return true;
        if (n->kind == K_AST_EXTERN_C && !emit.decls.extern_c_type_h(e->ast, n) && !emit.decls.extern_c_priv(e->ast, n)) return true;
    }
    return false;
}

/* ---- raw text and names ---- */


/* A name a mangle function wrote into buf; ok drops when it did not fit. */
priv keel_slice_char fit(Emit *e, char *buf, size_t need) {
    if (need > NAME_CAP) emit.shared.limit(e, K_EMIT_LIMIT_NAME);
    return (keel_slice_char){ need <= NAME_CAP ? need : 0, buf };
}

/* ---- the files ---- */

/* The frame of a header (backend §4.1; cgen design §8.3):
 *   R0 always a blank line after #define; R1 only after a block and before
 *   content; R5 before #endif unless the file is empty (no block, no content). */
priv void emit_header(Emit *e, KEmitFile which) {
    bool type_file = which == K_EMIT_TYPE_H;
    bool c23 = e->opt.c23;
    bool in_keel = emit.shared.is_keel(e->module);
    char path_buf[NAME_CAP], guard_buf[NAME_CAP], type_buf[NAME_CAP];
    char own_buf[NAME_CAP];
    const char *ext = type_file ? ".type.h" : ".h";
    keel_slice_char path = fit(e, path_buf, e->inst
        ? emit.mangle.instance_path(e->inst->module, k_emit_unit(e->inst), ext, (keel_slice_char){ NAME_CAP, path_buf })
        : emit.mangle.path(e->module, ext, (keel_slice_char){ NAME_CAP, path_buf }));
    keel_slice_char guard = fit(e, guard_buf, emit.mangle.guard(path, (keel_slice_char){ NAME_CAP, guard_buf }));
    keel_slice_char type_path = fit(e, type_buf, e->inst
        ? emit.mangle.instance_path(e->inst->module, k_emit_unit(e->inst), ".type.h", (keel_slice_char){ NAME_CAP, type_buf })
        : emit.mangle.path(e->module, ".type.h", (keel_slice_char){ NAME_CAP, type_buf }));
    /* an instance reaches what is the generic's through the module's .type.h (backend §4.4.1, rule 4) */
    keel_slice_char own_type = fit(e, own_buf, emit.mangle.path(e->module, ".type.h", (keel_slice_char){ NAME_CAP, own_buf }));
    if (!e->ok) return;

    bool has_content = type_file ? type_h_has_content(e) : h_has_content(e);
    /* the synthetic block (backend §4.1): under C11 the prelude's type header
     * includes stdbool and assert; the other modules include keel.type.h; the
     * C23 prelude has none */
    bool block = !(type_file && in_keel) || !c23;

    raw(e, "/* ");
    raw_slice(e, path);
    raw(e, " " EM_DASH " generated from ");
    raw_slice(e, e->src_path);
    raw(e, c23 ? " by cgen, C23 profile. */\n" : " by cgen, C11 profile. */\n");
    raw(e, "#ifndef "); raw_slice(e, guard);
    raw(e, "\n#define "); raw_slice(e, guard);
    raw(e, "\n\n");
    if (type_file && in_keel) {
        if (!c23) raw(e, "#include <stdbool.h>\n#include <assert.h>\n");
    } else if (type_file) {
        raw(e, "#include \"keel.type.h\"\n");
        if (!e->inst && emit.uses.type_h_includes(e)) block = false;   /* its blank came before the declarations */
    } else {
        raw(e, "#include \""); raw_slice(e, type_path); raw(e, "\"\n");
        if (e->inst && emit.decls.uses_share(e)) { raw(e, "#include \""); raw_slice(e, own_type); raw(e, "\"\n"); }
        emit.uses.h_type_includes(e);
    }
    if (block && has_content) raw(e, "\n");
    if (type_file) type_h_body(e);
    else h_body(e);
    if (block || has_content) raw(e, "\n");
    raw(e, "#endif /* "); raw_slice(e, guard); raw(e, " */\n");
}

pub void instance_h(Emit *e) { emit_header(e, K_EMIT_H); }

/* The .c of an instance compiled by itself (cgen design §2.8): its .h, then the
 * bodies of its functions without `inline`, each from the generic source */
pub void instance_c(Emit *e) {
    char c_buf[NAME_CAP], h_buf[NAME_CAP];
    keel_slice_char c_path = fit(e, c_buf, emit.mangle.instance_path(e->inst->module, k_emit_unit(e->inst), ".c", (keel_slice_char){ NAME_CAP, c_buf }));
    keel_slice_char h_path = fit(e, h_buf, emit.mangle.instance_path(e->inst->module, k_emit_unit(e->inst), ".h", (keel_slice_char){ NAME_CAP, h_buf }));
    if (!e->ok) return;
    raw(e, "/* ");
    raw_slice(e, c_path);
    raw(e, " " EM_DASH " generated from ");
    raw_slice(e, e->src_path);
    raw(e, e->opt.c23 ? " by cgen, C23 profile. */\n" : " by cgen, C11 profile. */\n");
    raw(e, "#include \""); raw_slice(e, h_path); raw(e, "\"\n");
    Includes s = { .n = 0 };
    emit.uses.unit_includes(e, &s, NULL, 0);
    emit.uses.sort_includes(&s);
    for (size_t k = 0; k < s.n && e->ok; k++) {
        if (s.len[k] != h_path.len || memcmp(s.path[k], h_path.ptr, h_path.len) != 0) emit.use_paths.raw_include(e, s.path[k], s.len[k]);
    }
    emit.instances.out_of_line(e);
}

/* The .c: every source line, in order. A line of a construction that does not
 * go to C is empty (backend §6, rule 3: the breaks stay); the rest is copied,
 * with the function's edits. */
priv void emit_c(Emit *e) {
    char c_buf[NAME_CAP], h_buf[NAME_CAP];
    keel_slice_char c_path = fit(e, c_buf, emit.mangle.path(e->module, ".c", (keel_slice_char){ NAME_CAP, c_buf }));
    keel_slice_char h_path = fit(e, h_buf, emit.mangle.path(e->module, ".h", (keel_slice_char){ NAME_CAP, h_buf }));
    if (!e->ok) return;
    raw(e, "/* ");
    raw_slice(e, c_path);
    raw(e, " " EM_DASH " generated from ");
    raw_slice(e, e->src_path);
    raw(e, e->opt.c23 ? " by cgen, C23 profile. */\n" : " by cgen, C11 profile. */\n");
    raw(e, "#include \""); raw_slice(e, h_path); raw(e, "\"\n");
    /* a module that only places has no code of its own; one that also declares things emits them
       like any module, and its placed bodies follow (§4.9 asks for a module of the program that
       places, not for one that does nothing else) */
    bool places = emit.instances.places_instances(e->ast);
    if (places && emit.instances.only_places(e->ast)) { emit.instances.placement_c(e); return; }
    emit.uses.use_includes(e);

    size_t len = e->ast->source.len;
    char nl[] = "\n";
    size_t written = 0;   /* the lines before this offset went out with an edit that spans them */
    for (size_t a = 0; a < len && e->ok; ) {
        size_t b = emit.shared.line_end(e, a);
        a = emit.lines.left_of_line(e, written, a, b);
        if (a == b) continue;
        bool empty = false, fn = false, opaque = false;
        const KAstNode *inl = NULL;   /* a one-line priv extern_c: its line is its text */
        for (size_t i = emit.shared.nodes_from(e, a); i < e->ast->nodes.len; i++) {
            const KAstNode *n = keel_buffer_KAstNode_ptr(&e->ast->nodes, i);
            if (emit.shared.node_past(e, n, b)) break;
            if (n->is_draft || !emit.shared.overlaps(e, n, a, b)) continue;
            size_t declarators = emit.shared.aggregate_declarators(e->ast, n);
            if (declarators != SIZE_MAX) {
                /* Only the declarator part belongs to this translation unit. */
                if (emit.shared.tok_off(e->ast, declarators) < b) fn = true;
                while (i + 1 < e->ast->nodes.len) {
                    const KAstNode *next = keel_buffer_KAstNode_ptr(&e->ast->nodes, i + 1);
                    if (next->first != n->first || next->kind != K_AST_VARIABLE) break;
                    i++;
                }
                continue;
            }
            if (emit.decls.is_pub_inline(e->ast, n)) empty = true;   /* its body is in the .h */
            /* a function over a protocol (spec §4.14): one instance per concrete type, none of
               them this module's own common translation (backend §5.19) */
            else if (n->kind == K_AST_FUNCTION && emit.generic.generic_out(e->ast, n)) empty = true;
            else if (n->kind == K_AST_FUNCTION || n->kind == K_AST_VARIABLE) fn = true;
            else if (n->kind == K_AST_EXTERN_C && emit.decls.extern_c_priv(e->ast, n)) {
                /* a priv extern_c: its text is the .c's (backend §4.3.2, rule 10); its braces are not.
                   Its content is opaque: no comment stripped, no name renamed (keel-spec §2.1). */
                if (emit.decls.extern_c_inline(e->ast, n)) { inl = n; continue; }
                size_t ba, bb;
                emit.decls.extern_c_lines(e, n, &ba, &bb);
                if (a < ba || b > bb) empty = true;
                else opaque = true;
            }
            else empty = true;   /* every other kind in the slice has no C in the .c */
        }
        if (fn && empty) { e->ok = false; return; }
        if (inl) {
            /* the line of the `{` is the text, alone on it (supported() checks it) */
            if (inl->body_first >= inl->body_end) {
                if (!emit.writer.at(&e->w, emit.shared.line_at(e, a), (keel_slice_char){ 1, nl })) e->ok = false;
            } else {
                emit.decls.extern_c_text(e, inl);
                if (emit.lines.spanned_end(e) > b) written = emit.lines.spanned_end(e);
            }
        } else if (empty) {
            if (!emit.writer.at(&e->w, emit.shared.line_at(e, a), (keel_slice_char){ 1, nl })) e->ok = false;
        } else if (opaque) {
            emit.lines.emit_opaque_range(e, a, b);
        } else {
            emit.lines.emit_split(e, emit.shared.line_at(e, a), a, b, K_EMIT_C);
            if (emit.lines.spanned_end(e) > b) written = emit.lines.spanned_end(e);
        }
        a = b;
    }
    if (places && e->ok) emit.instances.placement_bodies(e);
}

/* whether the module's `main` takes (argc, argv); `main()` and `main(void)` do not
 * (backend §5.8, rule 3; the parser has already refused any other signature) */
priv bool main_takes_args(const Emit *e) {
    const KAst *ast = e->ast;
    if (!ast) return true;   /* no tree (a unit test): the general form */
    for (size_t i = 0; i < ast->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&ast->nodes, i);
        if (n->kind != K_AST_FUNCTION || n->name_first >= n->name_end || !emit.shared.text_is(emit.shared.tok(ast, n->name_first), "main")) continue;
        size_t open = n->name_first + 1;
        return !(emit.shared.text_is(emit.shared.tok(ast, open + 1), ")") ||
                 (emit.shared.text_is(emit.shared.tok(ast, open + 1), "void") && emit.shared.text_is(emit.shared.tok(ast, open + 2), ")")));
    }
    return true;
}

/* main_<symbol>.c (backend §5.8): a fixed unit that calls the module's main */
priv void emit_entry(Emit *e) {
    char entry_buf[NAME_CAP], h_buf[NAME_CAP], sym_buf[NAME_CAP];
    keel_slice_char entry = fit(e, entry_buf, emit.mangle.entry(e->module, (keel_slice_char){ NAME_CAP, entry_buf }));
    keel_slice_char header = fit(e, h_buf, emit.mangle.path(e->module, ".h", (keel_slice_char){ NAME_CAP, h_buf }));
    keel_slice_char main_name = { 4, (char *)"main" };
    keel_slice_char sym = fit(e, sym_buf, emit.mangle.decl(e->module, main_name, false, (keel_slice_char){ NAME_CAP, sym_buf }));
    if (!e->ok) return;
    raw(e, "/* "); raw_slice(e, entry); raw(e, " " EM_DASH " entry unit, generated by --main ");
    raw_slice(e, e->module); raw(e, ". */\n");
    raw(e, "#include \""); raw_slice(e, header); raw(e, "\"\n");
    if (main_takes_args(e)) {
        raw(e, "int main(int argc, char **argv) { return "); raw_slice(e, sym);
        raw(e, "(argc, argv); }\n");
    } else {
        raw(e, "int main(void) { return "); raw_slice(e, sym);
        raw(e, "(); }\n");
    }
}

/* The text of a limit, named and valued from the defines (cgen-tool-spec §7.1). The
 * stringizing gives the value the code is built with, so the text cannot drift. */
#define EM_STR2(x) #x
#define EM_STR(x) EM_STR2(x)

pub const char *limit_text(size_t code) {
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

/* the site of the refusal, for the message: line and column of its first token */
pub void say_refusal(Emit *e, KEmitRefusal *r) {
    if (!r || e->refuse_tok == SIZE_MAX) return;
    KToken t = emit.shared.tok(e->ast, e->refuse_tok);
    size_t off = emit.shared.tok_off(e->ast, e->refuse_tok);
    r->line = emit.shared.line_at(e, off);
    r->col = off - emit.shared.line_start(e, off) + 1;
    r->tok = t.ptr;
    r->tok_len = t.len;
    r->what = e->refuse_what ? e->refuse_what : "this construction";
}

pub size_t file(const KAst *ast, keel_slice_char mod_name, keel_slice_char src_path,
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
    emit.writer.init(&e.w, out, src_path, opt.line_on);

    if (which == K_EMIT_ENTRY) {
        emit_entry(&e);
    } else {
        if (!emit.supported.supported(&e)) { say_refusal(&e, opt.refusal); return K_EMIT_UNSUPPORTED; }
        if (which == K_EMIT_C) emit_c(&e);
        else emit_header(&e, which);
    }
    if (!e.ok) {
        if (!e.limit) say_refusal(&e, opt.refusal);
        else if (opt.refusal) opt.refusal->line = e.limit_line;   /* the .k line of the limit, 0 when unknown */
        return e.limit ? e.limit : K_EMIT_UNSUPPORTED;
    }
    return emit.writer.len(&e.w);
}
