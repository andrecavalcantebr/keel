/*
   FILE: scan.k
   DESC: Parser: token cursor and scanning helpers
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module parser.scan;
import_c "engine/parser/parser_types.h";
import lexer;
import token;
import group_depth;

/* ---- opaque_until ---- */

/* A reusable utility, not tied to one grammar production: skips tokens,
 * counting `'(' '[' '{'` as +1 and `')' ']' '}'` as -1 against a single
 * shared depth (keel-spec's own delimiters, §2.1 — C guarantees they
 * nest consistently regardless of which kind opened, so one counter is
 * enough), until it reads a token that both (a) one of `terminators`
 * matches (compared with token_is_punct) and (b) depth is 0 at that
 * point. `first` is already read, and may itself already be a match
 * (an empty region). Sets `*terminator_index_out` to which entry of
 * `terminators` matched, and `*next_out` to that terminator token itself
 * — like every other recognizer, the terminator has already been read
 * from `lexer`, so the caller uses it instead of reading it again.
 *
 * EOF safety (.claude/skills/haiku-task: oracles must survive a hang): if
 * `first`, or any token read afterward, is empty
 * (`.len == 0`, meaning end of file), stop immediately as if it matched
 * `terminators[0]` — well-formed input never actually reaches this, but
 * looping on EOF forever is exactly the kind of hang a wrong recognizer
 * has produced before. */
pub void opaque_until(KLexer *lx, KToken first, const char *const *terminators,
                          size_t terminator_count, size_t *terminator_index_out,
                          KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken tok = first;
    KGroupDepth gd;
    group_depth.init(&gd, K_GROUP_KIND_ANY);
    TKPpKind pp = TK_PP_OTHER;      /* of `tok`: `first` is a token already read */
    (void)pp;

    for (;;) {
        if (gd.depth == 0) {
            for (size_t i = 0; i < terminator_count; ++i) {
                if (token.is_punct(tok, terminators[i])) {
                    *terminator_index_out = i;
                    *next_out = tok;
                    return;
                }
            }
        }

        if (tok.len == 0) {
            *terminator_index_out = 0;
            *next_out = tok;
            return;
        }

        group_depth.feed(&gd, tok, pp);
        tok = lexer.next(lx, next_pp_kind_out);
        pp = *next_pp_kind_out;
    }
}

/* ---- braced_opaque ---- */

/* Scans a balanced '{' ... '}' region — the shape behind extern-c's body
 * (below), and later a modifier's body (§4.3), a struct's body, and any
 * block. `open` is the already-consumed '{' token. Only '{' and '}' tokens
 * are counted: C guarantees any '(' ')' '[' ']' inside are themselves
 * balanced regardless, and the lexer already keeps string/char literals,
 * comments and directives from producing spurious brace tokens. Depth
 * starts at 1 for `open`; the function stops the instant it reads the '}'
 * that brings depth back to 0 — that closing '}' is consumed but is NOT
 * part of the returned slice. The slice runs from the first byte of the
 * body's first token to the last byte of its last token: trivia BETWEEN
 * tokens is inside it, trivia against the braces is not. `{ bool a; }`
 * returns `bool a;`, twelve bytes, not the fourteen between the braces.
 * (Until 2026-09-27 this comment claimed the opposite — "trivia
 * included, not stripped" — and a task oracle written from the comment
 * instead of from the behaviour blocked m2-parser-extent-decl for all
 * five attempts.) An empty body
 * (`{}`) returns `{ .ptr = open.ptr + open.len, .len = 0 }` — lexer-design
 * §7: "região vazia guarda seu ponteiro de fronteira." Hands back the
 * token right after the closing '}' via next_out/next_pp_kind_out, same
 * convention as every other recognizer in this file. */
pub keel_slice_char braced_opaque(KLexer *lx, KToken open,
                                      KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken first;
    KToken last;
    bool seen_content = false;
    KGroupDepth gd;
    group_depth.init(&gd, K_GROUP_KIND_BRACE);
    gd.depth = 1;

    while (true) {
        TKPpKind pp;
        KToken tok = lexer.next(lx, &pp);
        *next_pp_kind_out = pp;
        if (tok.len == 0) { *next_out = tok; break; }       /* end of file: the delimiter pass has told */
        group_depth.feed(&gd, tok, pp);
        /* the body ends at the `}` that leaves no depth and no group open */
        if (token.is_punct(tok, "}") && gd.depth == 0 && gd.groups == 0) {
            *next_out = lexer.next(lx, next_pp_kind_out);
            break;
        }
        if (!seen_content) {
            first = tok;
            seen_content = true;
        }
        last = tok;
    }

    if (!seen_content) {
        return (keel_slice_char){ .ptr = open.ptr + open.len, .len = 0 };
    }

    return (keel_slice_char){ .ptr = first.ptr, .len = (size_t)((last.ptr + last.len) - first.ptr) };
}

/* ---- qualified_name ---- */

/* Scans a qualified-name (keel-spec §2.2: `qualified-name ::= IDENT { '.'
 * IDENT }`), the production shared by `module-name`, the module path of
 * `import`, and every dotted type or verb reference. `first` must already be
 * an IDENT token. Returns the slice from `first`'s first byte to the last
 * IDENT's last byte (trivia in between is part of the slice, not stripped).
 * Consumes exactly one token past the name and hands it back through
 * next_out/next_pp_kind_out — already read from `lexer`, so the caller uses
 * it instead of calling lexer_next again for it. Assumes well-formed
 * input: a `.` here is always followed by another IDENT. */
pub keel_slice_char qualified_name(KLexer *lx, KToken first,
                                       KToken *next_out, TKPpKind *next_pp_kind_out) {
    KToken last = first;
    KToken tok;

    while (true) {
        tok = lexer.next(lx, next_pp_kind_out);
        if (!token.is_punct(tok, ".")) {
            *next_out = tok;
            break;
        }
        last = lexer.next(lx, next_pp_kind_out);
    }

    return (keel_slice_char){ .ptr = first.ptr, .len = (last.ptr + last.len) - first.ptr };
}

/* ---- ident_list ---- */

/* Scans `IDENT { ',' IDENT }` — the shape of keel-spec §2.2's dim-binder,
 * tags-binder and type-binder, after their own keyword ('dim'/'tags'/
 * 'type') has already been consumed. `first` is already the first IDENT.
 * Stores each IDENT token into out[0..*count_out), up to cap entries.
 * Returns false, without writing past out[cap-1], if the list has more
 * than cap entries (never happens in well-formed keel source, but must not
 * corrupt memory if it somehow did). Consumes one token past the list and
 * hands it back via next_out/next_pp_kind_out, same convention as every
 * other recognizer in this file. */
pub bool ident_list(KLexer *lx, KToken first, KToken *out, size_t cap,
                        size_t *count_out, KToken *next_out, TKPpKind *next_pp_kind_out) {
    size_t count = 0;
    out[count++] = first;

    while (true) {
        KToken tok = lexer.next(lx, next_pp_kind_out);
        if (!token.is_punct(tok, ",")) {
            *next_out = tok;
            break;
        }

        KToken ident = lexer.next(lx, next_pp_kind_out);
        if (count == cap) {
            *count_out = count;
            return false;
        }
        out[count++] = ident;
    }

    *count_out = count;
    return true;
}
