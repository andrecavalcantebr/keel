/*
   FILE: lexer_types.h
   DESC: The lexer's types (lexer-design §1, §3, §7)
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
/* engine/lexer/lexer_types.h — the lexer's types (lexer-design §1, §3, §7). The functions are
 * the keel modules lexer, lexer.peek, lexer.scan, token and group_depth; lexer.h is the facade.
 * engine/: no I/O, no allocation. */
#ifndef CGEN_ENGINE_LEXER_TYPES_H
#define CGEN_ENGINE_LEXER_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include "keel/keel_slice_char.type.h"
#include "keel/keel_slice.type.h"   /* the cursor: it belongs to the module, not to an instance (backend §5.11) */
#include "engine/diag.h"

/* a token is only a view of the source (lexer-design §1) */
typedef keel_slice_char KToken;

typedef enum {
    TK_PP_OTHER,
    TK_PP_IF,     /* #if, #ifdef, #ifndef */
    TK_PP_ELSE,   /* #elif, #elifdef, #elifndef, #else */
    TK_PP_ENDIF   /* #endif */
} TKPpKind;

/* `directive` tells the caller that the last token returned was a whole
 * directive line, so `TK_PP_OTHER` can be told apart from an ordinary token.
 * `leading` counts the first ordinary tokens, up to 2: a source that begins
 * with `module keel` is the base's, which may #define the KEEL_ names it
 * owns (backend §4.2, §5.17). */
typedef struct {
    keel_slice_char source;
    keel_slice_cursor cursor;
    bool line_clean;
    bool directive;
    KDiagnosticSink *diagnostics;   /* may be NULL */
    int leading;
    bool keel_module;
} KLexer;

/* The depth of a delimiter kind as a scanner counts it, with the conditional
 * groups of keel-spec §2.4: an alternative is counted from the depth the group
 * began at, and the group leaves the depth its first alternative left (all of
 * them agree, which parser_delimiters_check has already told). A scanner that adds
 * up the tokens of every alternative reads `#if X { #else { #endif` as two
 * openings. `kind` selects which delimiter the depth answers for — the other
 * two kinds are tracked too (every `open`/`close` pair nests correctly inside
 * any kind, lexer-design §7), but don't move this one's depth. Groups nested
 * past K_GROUP_DEPTH_MAX are not tracked. */
#define K_GROUP_DEPTH_MAX 64
typedef enum { K_GROUP_KIND_ANY, K_GROUP_KIND_BRACE, K_GROUP_KIND_PAREN, K_GROUP_KIND_BRACKET } KGroupKind;
typedef struct {
    int depth;
    KGroupKind kind;
    size_t groups;                                  /* conditional groups open now */
    struct { int entry, result; bool has_result, has_else; } g[K_GROUP_DEPTH_MAX];
    size_t over;
} KGroupDepth;

#endif /* CGEN_ENGINE_LEXER_TYPES_H */
