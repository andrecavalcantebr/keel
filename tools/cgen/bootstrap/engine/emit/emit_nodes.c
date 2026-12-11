/* emit/emit_nodes.c — generated from emit/nodes.k by cgen, C11 profile. */
#include "emit/emit_nodes.h"
#include "emit/emit_arrays.h"
#include "emit/emit_decls.h"
#include "emit/emit_elses.h"
#include "emit/emit_routine.h"
#include "emit/emit_shared.h"
#include "emit/emit_uses.h"
#line 1 "emit/nodes.k"




































static void emit_nodes_run_analyzer(unsigned j, Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt) {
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

static bool emit_nodes_analyzer_is_idle(Emit *e, const KAstNode *fn, unsigned j) {
    if (e->idle_fn != fn) { e->idle_fn = fn; e->idle_probed = 0; e->idle_mask = 0; }
    if (!((e->idle_probed >> j) & 1u)) {
        Edit probe[MAX_EDITS];
        size_t cnt = 0;
        bool ok = e->ok;
        size_t limit = e->limit, limit_line = e->limit_line, refuse_tok = e->refuse_tok, n = e->n, scratch_n = e->scratch_n;
        const char *refuse_what = e->refuse_what;
        const char *cap = emit_shared_take_cap(e);
        emit_nodes_run_analyzer(j, e, fn, 0, e->ast->source.len, probe, &cnt);
        bool idle = cnt == 0 && e->ok == ok && e->limit == limit && e->refuse_tok == refuse_tok;
        e->ok = ok; e->limit = limit; e->limit_line = limit_line; e->refuse_tok = refuse_tok;
        e->refuse_what = refuse_what; e->n = n; e->scratch_n = scratch_n;
        emit_shared_note_cap(e, cap);
        e->idle_probed |= 1u << j;
        if (idle) e->idle_mask |= 1u << j;
    }
    return (e->idle_mask >> j) & 1u;
}

void emit_nodes_node_edits(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt) {
    const KAst *ast = e->ast;
    if (n->is_draft) {
        size_t start = emit_shared_first_off(e, n), end = emit_shared_last_end(e, n);
        if (start < a) start = a;
        if (end >= b) end = b - (b > a && ast->source.ptr[b - 1] == '\n');
        if (end > start)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_DROP, .at = start, .skip = end - start });
        return;
    }
    size_t entry = *cnt;
    if (!emit_decls_decl_edits(e, n, a, b, ed, cnt)) return;


    if (n->kind == K_AST_FUNCTION) {
        size_t before = *cnt;
        for (unsigned j = 0; j < N_ANALYZERS; j++) {
            if (emit_nodes_analyzer_is_idle(e, n, j)) {

                if (EMIT_CHECK_IDLE) {
                    Edit probe[MAX_EDITS];
                    size_t pc = 0;
                    emit_nodes_run_analyzer(j, e, n, a, b, probe, &pc);
                    if (pc != 0) emit_shared_refuse(e, n->first, "an analyzer judged idle made edits (CGEN_CHECK_IDLE)");
                }
                continue;
            }
            emit_nodes_run_analyzer(j, e, n, a, b, ed, cnt);
        }
        emit_shared_sort_edits(ed, before, *cnt);
    }

    if (n->kind == K_AST_VARIABLE) {
        size_t before = *cnt;
        emit_arrays_edits_array(e, n, a, b, ed, cnt);
        emit_routine_edits_routine(e, n, a, b, ed, cnt);
        emit_shared_sort_edits(ed, before, *cnt);
    }

    if (n->kind != K_AST_MODULE && n->kind != K_AST_IMPORT) emit_uses_edits_uses(e, n, a, b, ed, cnt);

    if (n->kind == K_AST_FUNCTION) {
        size_t before = *cnt;
        emit_elses_edits_else_tail(e, n, a, b, ed, cnt);
        emit_shared_sort_edits(ed, before, *cnt);
    }

    if (n->kind == K_AST_TYPE && !emit_shared_is_extent(ast, n)) {
        emit_arrays_edits_struct_arrays(e, n, a, b, ed, cnt);
        emit_shared_sort_edits(ed, entry, *cnt);
    }

    if (n->kind == K_AST_OPAQUE && !e->opt.c23 && emit_shared_text_is(emit_shared_tok(ast, n->first), "static_assert")) {
        size_t at = emit_shared_tok_off(ast, n->first);
        if (at >= a && at < b)
            emit_shared_push_edit(e, ed, cnt, (Edit){ .kind = EDIT_ASSERT, .at = at, .skip = emit_shared_tok(ast, n->first).len, .name_tok = 0, .is_type = false });
    }
}
