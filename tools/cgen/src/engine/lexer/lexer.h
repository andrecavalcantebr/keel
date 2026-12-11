#ifndef CGEN_ENGINE_LEXER_H
#define CGEN_ENGINE_LEXER_H
#include "engine/lexer/lexer_types.h"
#include "engine/lexer.h"              /* generated: module lexer */
#include "engine/lexer/lexer_peek.h"   /* generated: module lexer.peek */
#include "engine/lexer/lexer_scan.h"   /* generated: module lexer.scan */
#include "engine/token.h"              /* generated: module token */
#include "engine/group_depth.h"        /* generated: module group_depth */

/* The engine's entry point. For now it runs up to `--stop-after=lex`: it
 * writes every token of `input` to `output`, one per line, as
 * "<line>:<col>: <class> \"<spelling>\"\n" and a last "<line>:<col>: eof\n"
 * (cgen design §5.1, without the file name, which is the tool's). It writes
 * at most output.len bytes and returns how many the whole dump needs — call
 * it with an empty output to size the buffer. Lexical diagnostics go to
 * `diagnostics`, which may be NULL. */
size_t k_parser_keel(keel_slice_char input, keel_slice_char output,
                     KDiagnosticSink *diagnostics);

#endif /* CGEN_ENGINE_LEXER_H */
