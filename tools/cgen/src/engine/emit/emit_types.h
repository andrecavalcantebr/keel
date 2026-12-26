/*
   FILE: emit_types.h
   DESC: Internal to engine/emit/: the state of one
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/emit/emit_types.h — internal to engine/emit/: the state of one
 * emit_files_file call, the edits of a line, the helpers that emit/core.k and the
 * construction files (arrays.k, traversals.k, constexpr_block.k, indexing.k) share.
 * Nothing outside engine/emit/ includes it (emit.h is the API). */
#ifndef CGEN_ENGINE_EMIT_EMIT_TYPES_H
#define CGEN_ENGINE_EMIT_EMIT_TYPES_H
#include <stdbool.h>
#include <stddef.h>
#include "engine/emit/emit_api_types.h"
#include "engine/emit/mangle.h"
#include "engine/emit/writer.h"

#define NAME_CAP 1024           /* a generated file name or path, guard or symbol: the name itself stops at 215 (K_GENERATED_NAME_MAX), the rest is the directory */
#define LINE_CAP 1024           /* one changed source line, or one prototype */
#define MAX_EDITS (LINE_CAP / 2)   /* the edits of one line: an edit takes at least 2 bytes of the source or puts 2 in the line (a TAG, a rename), so a line that fits LINE_CAP never has more */
#define SCRATCH_CAP 2048        /* the text that the edits of a line point to */
#define PAR_HEADER_CAP 1000
/* the idle probe of nodes.k (achados 2026-11-25, A4b) is on in a build with -DCGEN_CHECK_IDLE */
#ifdef CGEN_CHECK_IDLE
#define EMIT_CHECK_IDLE 1
#else
#define EMIT_CHECK_IDLE 0
#endif     /* the header of a one-line or multi-line parallel block (parallels.k) */

typedef enum {
    EDIT_DROP, EDIT_RENAME, EDIT_ASSERT, EDIT_STATIC, EDIT_TAG,
    EDIT_TEXT, EDIT_ENUMERATOR, EDIT_ENUM_CLOSE, EDIT_TOKS, EDIT_LINES
} EditKind;

/* source bytes [at, at + skip) are replaced: DROP by nothing, RENAME by the
 * mangled name of the declaration whose name is token `name_tok`, ASSERT by
 * _Static_assert, STATIC by `static`; TAG inserts " <mangled name>" (skip is 0);
 * TEXT by `text`; ENUMERATOR (a tag of a `tags`) by <mangled set>_<the tag>,
 * and ENUM_CLOSE by "} <mangled set>", both naming the set by `name_tok`;
 * TOKS by the source text of tokens [tok_a, tok_b) with every name renamed as
 * in the generated C (emit_shared_put_range), for a copy of source text that a
 * construction moves or repeats (the dimension in `keel_index(i, N)`);
 * LINES splits the output line at `at` around lines of their own, each with the
 * .k line it maps to (backend §5.5, rule 4: the cleanup of a `defer`). `text` is
 * the payload, one record per line of it:
 *     H|<text>         appended to the first half (e.g. "{"); optional, first
 *     L<n>|<text>      an output line of its own, mapped to .k line <n>
 *     T|<text>         starts the second half (its indentation); last
 * The first half is written as its own line unless it is only blanks; the
 * second half continues with the source after the edit and is written by the
 * caller as the line itself. The payload lives in emit_shared_scratch. */
typedef struct {
    EditKind kind;
    size_t at, skip;
    size_t name_tok;
    bool is_type;
    const char *text;           /* TEXT: a string literal */
    size_t text_len;
    size_t tok_a, tok_b;        /* TOKS */
    bool flow_exit;             /* lowered C goto supplied by a construction */
    size_t flow_target;         /* source block exited by that jump */
} Edit;

typedef struct {
    const KAst *ast;
    keel_slice_char module;     /* the declared name, dotted */
    keel_slice_char src_path;   /* the .k path, with extension */
    KEmitOptions opt;
    const KEmitInstance *inst;  /* the instance being written (emit/instances.k), else NULL */
    KWriter w;
    size_t done;               /* source offset: the lines before it are written */
    size_t cache_off, cache_line;   /* line_at's last answer */
    const KAstNode *idle_fn;        /* analyzer_is_idle (emit/core.k): the function the masks below are for */
    unsigned idle_probed, idle_mask;
    size_t nodes_floor, floor_a;    /* emit_line: the nodes before nodes_floor end at or before floor_a */
    int nodes_sorted;               /* 0 unknown, 1 the nodes start in source order, 2 they do not */
    size_t cmt_gap, cmt_resume;     /* emit_lines_comment_edits: in the gap starting at cmt_gap, the scan state at cmt_resume equals the scan from the start (SIZE_MAX: none) */
    bool ok;                   /* false: the call is refused (UNSUPPORTED, or the limit in `limit`) */
    size_t limit;              /* 0, or the K_EMIT_LIMIT_* code of the first capacity that ran out */
    size_t at_line;            /* the .k line the emitter is writing (0: none yet); where a limit is reported */
    size_t limit_line;         /* at_line when `limit` was set */
    size_t refuse_tok;         /* SIZE_MAX, or the first token of the first construction refused (emit_shared_refuse) */
    const char *refuse_what;   /* what is not covered there, or NULL for "this construction" */
    char buf[LINE_CAP];        /* the line being built */
    size_t n;                  /* bytes in buf */
    size_t block_ordinal;      /* unused: the ordinal is computed from the tokens (constexpr_block.k) */
    char scratch[SCRATCH_CAP]; /* text that edits point to; reset when the edits are copied (a one-line parallel
                                * block takes a header of up to 1000 bytes, and its body and `}` after it) */
    size_t scratch_n;
    size_t spanned_end;        /* the source offset up to which the last emit_lines_copy_edited consumed the text: past its line end when an edit spans the line break (the header of a `parallel` over two lines); the writers leave the lines it covers out */
    const char *pending_cap;   /* an analyzer of defer or parallel refused on a capacity: the text (begins with `!`, a whole message) is taken by the refusal that follows */
} Emit;

/* ---- helpers of emit.shared (shared.k), kept here for the C files of engine/emit/ ---- */

/* `pub` or `priv`, the only visibility words a declaration starts with (spec §4.1) */

/* A generic module (`module coll type T;`) keeps in its own headers what names no
 * binder and no modifier; the rest belongs to the instances (backend §4.4.1). */
/* whether `n` is a function with a parameter typed by a protocol (backend §5.19) */

/* emit/instances.k, for the instance mode of emit/core.k (e->inst set): the argument a
 * binder token stands for; the rank suffix `_<N>` of a vector accessor */
bool emit_instances_binder_arg(const Emit *e, KToken t, keel_slice_char *arg);
/* a type as C writes it, without its top-level `const`/`volatile` */
keel_slice_char emit_instances_unqualified(keel_slice_char s);
bool emit_instances_rank_suffix(const Emit *e, const KAstNode *fn, keel_slice_char *value);
/* how the modifier's fields hold type binder k: 0 not, 1 by pointer only, 2 by value */
int emit_instances_binder_use(const Emit *e, size_t k);
/* The symbol of the module instance when it is a unit of its own (KEmitInstance.unit_buf):
 * written into buf, 0 when the instance is the modifier's alone. verb_on_modifier: whether
 * the function takes the modifier itself as a parameter's type (`const slot *s`), and so
 * carries the modifier's symbol; any other verb of such an instance carries the unit's. */
size_t emit_instances_unit_symbol(const KAst *user, const KClosure *c, char *buf, size_t cap);
/* The file identity of a closure instance, including a unit of its own. */
keel_slice_char emit_instances_closure_file_symbol(const KAst *user, const KClosure *c, char *buf, size_t cap);
/* whether `d` is the typedef that names the instance's unit (backend §5.10, rule 1) */
bool emit_instances_is_unit_typedef(const Emit *e, const KAstNode *d);
bool emit_instances_verb_on_modifier(const Emit *e, const KAstNode *fn);
/* emit/core.k: the .h of the instance e->inst, written by the module emitter over the
 * generic's tree and the instance's islands (parser_islands_collect_instance) */
void emit_files_instance_h(Emit *e);
/* whether the file being written leaves the declaration `n` out (emit/core.k) */
/* whether `n` belongs to another modifier of the generic than the instance's: a
 * modifier of another name, or a function whose signature names one (the instance
 * of that modifier writes it). False for a module without modifiers, or a protocol instance. */
void emit_files_instance_c(Emit *e);
void emit_files_say_refusal(Emit *e, KEmitRefusal *r);   /* the site of the refusal, for the message */

/* the start of the line holding `off`, and just past the newline ending it */
/* the .k line of `off`; the scan starts from the last answer */

/* A capacity of the emitter ran out: the call is refused, and `code` (a K_EMIT_LIMIT_*)
 * names the limit. The first one recorded is kept: a site that fails later, by
 * consequence, must not replace it. */
void emit_shared_note_cap(Emit *e, const char *text);   /* e may be NULL: no refusal follows */

/* the line builder: bytes and mangled names are written at the end of buf */
/* `n` bytes of scratch for an edit's text (valid until the edits are copied);
 * NULL and e->ok = false when the line needs more than the scratch holds */
/* The source text of tokens [tok_a, tok_b), with the gaps between them, and
 * every name renamed as in the generated C: a block constexpr by its macro
 * name (emit_shared_constblock_rename), a module declaration by its mangled name.
 * The comments of the gaps are left out (emit_shared_put_source). */
/* the source bytes [a, b) with their comments left out (backend §6, rule 3) */
/* the text written since n0 made the body of a `#define`: ` \` before each line break */
/* whether the node's token span intersects the source bytes [a, b) */

/* a kind that declares a module-level value: function, variable, constexpr */
/* The module-level declaration that token `i` names, or NULL. */
/* whether an island says token `i` is a name of the module (not a local) */

/* The <N> of `keel__c<N>` (backend §2.3, rule 2: a counter per function) at
 * token tok: the `defer [now ...]` captures and the `foreach` over a container
 * (its pointer and length, §5.7) of the body before it. */

/* Sorts ed[from..cnt) into the prefix ed[0..from), which must already be sorted
 * by `at` (insertion sort: few edits per line). */

/* emit/core.k: the edits of every node that overlaps a line (the dispatcher of the constructions) */
void emit_nodes_node_edits(Emit *e, const KAstNode *n, size_t a, size_t b, Edit *ed, size_t *cnt);
/* the analyzers of a function body, in the order nodes.k calls them (its table fn_analyzers):
 * declared here, as the modules of the table are not imported by nodes.k (a table of C names) */
void emit_roles_edits_roles(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_roles_edits_range_check(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_arrays_edits_array(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_traversals_edits_foreach(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_constexpr_block_edits_constblock(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_indexing_edits_index(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_elses_edits_else(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_matches_edits_match(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_parallels_edits_parallel(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_parallels_edits_worker_exit(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_subscript_edits_subscript(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_rangelit_edits_rangelit(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_routine_edits_routine(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_extents_edits_column(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_core_edits_core(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);
void emit_defers_edits_defer(Emit *e, const KAstNode *fn, size_t a, size_t b, Edit *ed, size_t *cnt);

/* emit.lines (lines.k): a source line with its edits (emit_lines_copy_edited), written with its .k number
 * (emit_lines_emit_line); a one-line parallel block in two parts (emit_lines_emit_split); the lines
 * [a, b) (emit_lines_emit_range); the comments left out (emit_lines_comment_edits); the edits a rewrite
 * swallowed (emit_lines_drop_nested). emit_lines_spanned_end is the offset the last emit_lines_copy_edited
 * consumed up to, past a line break an edit spans. emit_lines_emit_opaque_range is [a, b) with no
 * edits at all, comments included (extern_c content, keel-spec §2.1: "passes through intact"). */

/* emit.decls (decls.k): the module-level declarations, each as its file form (emit_decls_emit_import,
 * emit_decls_emit_proto, emit_decls_emit_extern, emit_decls_emit_constexpr_c11), a `pub inline` function
 * (emit_decls_is_pub_inline), the edits of a declaration (emit_decls_decl_edits), and the three
 * forms of extern_c with their text (k_em_extern_c_*) */
/* The first declarator after a named aggregate definition, or SIZE_MAX. */

/* generic.k: whether an instance's .h includes the module's .type.h (backend §4.4.1, rule 4) */

/* supported.k: whether the slice of emit.h covers every node of the module */
/* The shared shape check for a declaration in the module or an instance. */
/* Refuse the call at token `tok`, saying what is not covered (`what` may be NULL). The first refusal
 * stays: it is the one the message names. */

/* emit.decls (decls.k): whether emit_supported_supported's own switch, one function per K_AST_* kind,
 * named like the handles_* of an island (below) */

/* use_paths.k: the header a symbol another module owns lives in (backend §4.3.2,
 * rules 2, 3 and 4), and the small library around it; shared with uses.k */
#define MAX_INCLUDES 32
typedef struct { char path[MAX_INCLUDES][NAME_CAP]; size_t len[MAX_INCLUDES]; size_t n; } Includes;

/* defer_scope.k: the scope and jump target of a token inside a function's
 * body (backend §5.5, §4.6 rule 9); shared with defers.k */
const KAstNode *emit_defer_scope_fn_of(const KAst *ast, size_t tok);
/* A source jump's owner. BLOCK names the opening brace of the exited scope;
 * MATCH names the match opening brace; WORKER names the parallel worker's
 * opening brace and carries its ordinal; LOCAL is an unbraced construct inside
 * a match (it leaves no brace scope). Invalid jumps have target SIZE_MAX. */
typedef enum { K_EM_JUMP_INVALID, K_EM_JUMP_BLOCK, K_EM_JUMP_MATCH, K_EM_JUMP_WORKER, K_EM_JUMP_LOCAL } KEmJumpKind;
typedef struct {
    KEmJumpKind kind;
    size_t target, ordinal;       /* opening brace and label ordinal for WORKER */
    size_t worker_name, worker_threshold;  /* parallel's control token and win target */
} KEmJump;
typedef enum { K_EM_EXIT_NONE, K_EM_EXIT_RETURN, K_EM_EXIT_BREAK,
               K_EM_EXIT_CONTINUE, K_EM_EXIT_GOTO } KEmExitKind;
typedef struct { KEmExitKind kind; KEmJump jump; } KEmExit;
/* The C exit after other constructions have added their lowering edits. */
/* ---- the construction files: one file each (codegen design E5) ----
 * edits_X: the edits this construction makes inside the function `fn`, in the
 * source [a, b), appended to `ed` (cnt counts them).
 * handles_X: whether this construction lowers this island (its kind AND its
 * detail: a `foreach` over a container is not the one over `a..b`), so that
 * islands_supported() accepts it. */

/* the `array` fields of a struct type n (no island): lowered like a declaration, and whether
 * every one is a form the file lowers (supported() refuses the module when one is not) */


/* traversals.k (L8): what the `foreach` or `walk` island `is` goes over, as pass 3 resolved it.
 * shared.k calls it by this C name and does not import traversals (that would close a cycle). */
const KTraversal *emit_traversals_traversal(const KAst *ast, const KIsland *is);
/* the `array` declaration a plain name refers to in function fn (its own, a parameter's,
 * or the module's), for the verbs of the core: the token spans of its dimensions. */
#define K_ARRAY_RANK 8
typedef struct {
    size_t arr;                                         /* the word `array` */
    size_t lbr, rbr;                                    /* the brackets of its own declarator */
    size_t type_b;                                      /* the element type is [arr + 1, type_b): the first name */
    size_t dim_first[K_ARRAY_RANK], dim_end[K_ARRAY_RANK];
    size_t ndims;
    bool binder;                                        /* dimension 0 is `T n` of a parameter (§5.18) */
} KArrayRef;
/* dimension k of the array, as a decimal (a literal, or a constexpr of one): *v is set */
/* the name at token t as a constexpr of a decimal literal, seen from token `at` (indexing.k): *v is set */

/* roles.k: the roles, the erased `type T`, the arity suffix of a function's signature.
 * emit_roles_arity_suffix writes the digits (or nothing) into out[8] and returns their count. */
/* whether the tree declares the function `name` in more than one arity (backend §2.1.1, rule 1) */
/* the parameters written in keel: `type T` is one (backend §2.1.1, rule 5) */

/* elses.k: the `else` of a result (spec §4.10, backend §5.12) */
/* the W(&x, of a default whose value is on a later line: after uses.k, see elses.k */

/* subscript.k: `x[i]` and `x[a..b]` over a modifier instance (backend §5.3) */


/* core.k: the verbs of the core, which are not calls to a module
 * (`keel.length` over an `array`, backend §5.3 rule 7). */

/* extents.k: `extent` (backend §5.15). The declaration's edits; whether a node is
 * one; and the column accessors, written into the .h (pub) or the .c (priv):
 * the prototypes in declaration order, the bodies in the section of the
 * `pub inline` ones. */
/* the use point: `P.col[…]` -> `*f(&P, …)`, `P->col[…]` -> `*f(P, …)` (rule 5) */

/* routine.k: the explicit zero of a modifier's field in a brace initializer
 * (backend §5.10, rule 2). It adds text to a line and refuses nothing, so there
 * is no handles_X: the island it reads is a type island, already accepted. */

/* constexpr_block.k: a block-scope constexpr. Its edits, and the whole lines
 * written before / after the source line `ln` (bytes [a, b)). */
/* The name a use of a block constexpr takes in C11 (`keel__N_0`), written to
 * out[0..cap) with its length in *len; false when token `tok` is not a use of
 * a block constexpr (or the profile is C23, which takes it verbatim). */
/* false when `fn` has a block constexpr this profile cannot emit yet */

/* emit/instances.k: a module that places instances with `instance` (keel-spec §4.9).
 * places_instances: it has an `instance`; supported_placement: it has nothing
 * else, and each instance it places is one emit/instances.k writes; placement_c:
 * the rest of its .c, after the own include. */
bool emit_instances_places_instances(const KAst *ast);
bool emit_instances_only_places(const KAst *ast);          /* nothing but module, import and instance */
bool emit_instances_placed_supported(const KAst *ast);     /* each placed instance is one emit/instances.k writes */
bool emit_instances_supported_placement(const KAst *ast);  /* a module that only places, all of it supported */
size_t emit_instances_placed_header(const KAst *ast, size_t closure_index, char *path, size_t cap);
void emit_instances_placement_c(Emit *e);                  /* the whole .c of a module that only places */
void emit_instances_placed_includes(Emit *e, Includes *s); /* the .h of what the placed bodies call */
void emit_instances_placement_bodies(Emit *e);             /* the bodies placed, after the module's own code */

/* the parts of a foreign use, `<written> -> <symbol> [marks]` (uses.k and common.k, L8) */
typedef struct {
    const char *left; size_t left_len;      /* the written name: "stack i32", "coll.EMPTY", "length" */
    const char *sym; size_t sym_len;        /* the symbol */
    const char *marks; size_t marks_len;    /* after the symbol: " &1", or empty */
} Detail;

/* uses.k (L8): the range of a use, read by shared.k, which calls range_use by this C name
 * and does not import uses (that would close the cycle shared -> uses -> shared). */
typedef struct {
    const char *sym; size_t sym_len;   /* NULL: the tokens stay (an own call) */
    size_t end;                        /* the token after the written name */
    size_t amp[16]; size_t namp;       /* the arguments' first tokens that take `&` */
    size_t star[16]; size_t nstar;     /* the arguments' first tokens that take `*` (spec §4.4, rule 5) */
} KRangeUse;
int emit_uses_range_use(const KAst *ast, size_t i, KRangeUse *r);


/* engine/emit/extents.k (L6): the limits and the shape of an extent declaration, read by shared (is_extent) and extents */
#define MAX_GROUPS 4
#define MAX_COLUMNS 8
/* one extent declaration, read from the tokens of its node */
typedef struct {
    size_t kw;                      /* the word `extent` */
    size_t name;                    /* the tag's name */
    size_t open, close;             /* the body's `{` and `}` */
    size_t groups;
    size_t count[MAX_GROUPS], cap[MAX_GROUPS];     /* the group's count and capacity names */
    size_t lbr[MAX_GROUPS], rbr[MAX_GROUPS];       /* its brackets */
    size_t columns;
    size_t arr[MAX_COLUMNS];        /* the column's `array` */
    size_t col[MAX_COLUMNS];        /* its name */
    size_t type_a[MAX_COLUMNS], type_b[MAX_COLUMNS];   /* the element type's tokens */
    size_t dlbr[MAX_COLUMNS], drbr[MAX_COLUMNS];       /* an embedded column's dimensions */
    bool embedded[MAX_COLUMNS];
    size_t fields;
    size_t field[32];               /* every field's name, for a capacity held in one */
} Extent;
/* the tokens of `constexpr T N = INIT;` (token indices) */
typedef struct { size_t name, eq, semi; } CbParts;
#endif /* CGEN_ENGINE_EMIT_EMIT_TYPES_H */
