/*
   FILE: nodes.k
   DESC: The dispatcher of the edits of a node
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/nodes.k — the dispatcher of the edits of a node (emit.h; codegen design E5;
 * backend §4.1, §4.3, §5, §6). node_edits asks each file of the emitter for the edits a
 * node makes in a source span, in the order the output needs: the declaration (decls.k)
 * and the constructions of a function body (one file each). The files are assembled in
 * files.k, the partition of a generic module is in generic.k, the lines are written in
 * lines.k, and the slice is tested in supported.k. No I/O, no allocation. */
module emit.nodes;
import_c <string.h>;
import emit.arrays;
import emit.decls;
import emit.elses;
import emit.routine;
import emit.shared;
import emit.uses;
import_c "engine/emit/emit_types.h";
import_c "engine/names.h";
import_c "engine/symtab.h";
/* The analyzers of a function body (backend §5), in the order their edits are wanted. Each one
 * scans the whole body for its own construction and keeps the edits that fall in [a, b), so a
 * function of L lines costs L scans per analyzer. Most functions hold no construction of most
 * kinds: the first time a function is asked for, each analyzer is run once over the whole
 * source (a throwaway Edit array; the Emit state it may touch is put back), and one that finds
 * nothing is skipped for every line of that function (achados 2026-11-25, A4b). An analyzer
 * only clips what it finds to [a, b), so what it finds in a part it also finds in the whole;
 * a build with -DCGEN_CHECK_IDLE refuses where that fails, and the suite is run with it. */
/* The analyzers of a function body, by their place in the order of the edits: lower the other
 * constructions first. Defer consumes the C exits attached to their edits, so it must run after
 * the edits for match and parallel exist (the last one). */
#define N_ANALYZERS 16
priv void run_analyzer(unsigned j, Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
    switch (j) {
    case 0: emit_roles_edits_roles(e, fn, a, b, ed, cnt); break;
    case 1: emit_roles_edits_range_check(e, fn, a, b, ed, cnt); break;
    case 2: emit_arrays_edits_array(e, fn, a, b, ed, cnt); break;
    case 3: emit_traversals_edits_foreach(e, fn, a, b, ed, cnt); break;
    case 4: emit_constexpr_block_edits_constblock(e, fn, a, b, ed, cnt); break;
    case 5: emit_indexing_edits_index(e, fn, a, b, ed, cnt); break;
    case 6: emit_elses_edits_else(e, fn, a, b, ed, cnt); break;
    case 7: emit_matches_edits_match(e, fn, a, b, ed, cnt); break;
    case 8: emit_parallels_edits_parallel(e, fn, a, b, ed, cnt); break;
    case 9: emit_parallels_edits_worker_exit(e, fn, a, b, ed, cnt); break;
    case 10: emit_subscript_edits_subscript(e, fn, a, b, ed, cnt); break;
    case 11: emit_rangelit_edits_rangelit(e, fn, a, b, ed, cnt); break;
    case 12: emit_routine_edits_routine(e, fn, a, b, ed, cnt); break;
    case 13: emit_extents_edits_column(e, fn, a, b, ed, cnt); break;
    case 14: emit_core_edits_core(e, fn, a, b, ed, cnt); break;
    case 15: emit_defers_edits_defer(e, fn, a, b, ed, cnt); break;
    }
}

priv bool analyzer_is_idle(Emit *e, const KAstNode *fn, unsigned j) {
    if (e->idle_fn != fn) { e->idle_fn = fn; e->idle_probed = 0; e->idle_mask = 0; }
    if (!((e->idle_probed >> j) & 1u)) {
        Edit probe[MAX_EDITS];
        size_t cnt = 0;
        bool ok = e->ok;
        size_t limit = e->limit, limit_line = e->limit_line, refuse_tok = e->refuse_tok, n = e->n, scratch_n = e->scratch_n;
        const char *refuse_what = e->refuse_what;
        const char *cap = emit.shared.take_cap(e);
        run_analyzer(j, e, fn, 0, e->ast->source.len, probe, &cnt);
        bool idle = cnt == 0 && e->ok == ok && e->limit == limit && e->refuse_tok == refuse_tok;
        e->ok = ok; e->limit = limit; e->limit_line = limit_line; e->refuse_tok = refuse_tok;
        e->refuse_what = refuse_what; e->n = n; e->scratch_n = scratch_n;
        emit.shared.note_cap(e, cap);
        e->idle_probed |= 1u << j;
        if (idle) e->idle_mask |= 1u << j;
    }
    return (e->idle_mask >> j) & 1u;
}

pub void node_edits(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (n->is_draft) {
        size_t start = emit.shared.first_off(e, n), end = emit.shared.last_end(e, n);
        if (start < a) start = a;
        if (end >= b) end = b - (b > a && ast->source.ptr[b - 1] == '\n');
        if (end > start)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = start, .skip = end - start });
        return;
    }
    size_t entry = *cnt;
    if (!emit.decls.decl_edits(e, n, a, b, ed, cnt)) return;
    /* the constructions of a function body (backend §5): each file adds its edits
     * in [a, b); the new ones are sorted in among the rename edits of this node */
    if (n->kind == K_AST_FUNCTION) {
        size_t before = *cnt;
        for (unsigned j = 0; j < N_ANALYZERS; j++) {
            if (analyzer_is_idle(e, n, j)) {
                /* a build that proves the probe (EMIT_CHECK_IDLE, emit_types.h): an idle analyzer must stay idle on every line */
                if (EMIT_CHECK_IDLE) {
                    Edit probe[MAX_EDITS];
                    size_t pc = 0;
                    run_analyzer(j, e, n, a, b, probe, &pc);
                    if (pc != 0) emit.shared.refuse(e, n->first, "an analyzer judged idle made edits (CGEN_CHECK_IDLE)");
                }
                continue;
            }
            run_analyzer(j, e, n, a, b, ed, cnt);
        }
        emit.shared.sort_edits(ed, before, *cnt);
    }
    /* an `array` variable at file scope (arrays.k) */
    if (n->kind == K_AST_VARIABLE) {
        size_t before = *cnt;
        emit.arrays.edits_array(e, n, a, b, ed, cnt);
        emit.routine.edits_routine(e, n, a, b, ed, cnt);
        emit.shared.sort_edits(ed, before, *cnt);
    }
    /* the uses of another module's names, by their islands (uses.k) */
    if (n->kind != K_AST_MODULE && n->kind != K_AST_IMPORT) emit.uses.edits_uses(e, n, a, b, ed, cnt);
    /* a default whose value starts a line of its own: after uses.k, which drops the edits in a call it rewrites */
    if (n->kind == K_AST_FUNCTION) {
        size_t before = *cnt;
        emit.elses.edits_else_tail(e, n, a, b, ed, cnt);
        emit.shared.sort_edits(ed, before, *cnt);
    }
    /* the `array` fields of a struct (arrays.k); an extent's columns are its own (extents.k) */
    if (n->kind == K_AST_TYPE && !emit.shared.is_extent(ast, n)) {
        emit.arrays.edits_struct_arrays(e, n, a, b, ed, cnt);
        emit.shared.sort_edits(ed, entry, *cnt);
    }
    /* the prelude's static_assert in C11 (backend §4.2, §9): only the keyword changes */
    if (n->kind == K_AST_OPAQUE && !e->opt.c23 && emit.shared.text_is(emit.shared.tok(ast, n->first), "static_assert")) {
        size_t at = emit.shared.tok_off(ast, n->first);
        if (at >= a && at < b)
            emit.shared.push_edit(e, ed, cnt, (Edit){ .kind = EDIT_ASSERT, .at = at, .skip = emit.shared.tok(ast, n->first).len, .name_tok = 0, .is_type = false });
    }
}
