/* parser/parser_dump.c — generated from parser/dump.k by cgen, C11 profile. */
#include "parser/parser_dump.h"
#include "instances.h"
#include "token.h"
#line 1 "parser/dump.k"
















static void parser_dump_put_c(parser_dump_KOut *o, char c) {
    if (o->n < o->out.len) o->out.ptr[o->n] = c;
    o->n++;
}
static void parser_dump_put_s(parser_dump_KOut *o, const char *s) { while (*s) parser_dump_put_c(o, *s++); }
static void parser_dump_put_token(parser_dump_KOut *o, KToken t) {
    for (size_t i = 0; i < t.len; i++) parser_dump_put_c(o, t.ptr[i]);
}
static void parser_dump_put_uint(parser_dump_KOut *o, size_t n) {
    char digits[24]; size_t len = 0;
    do { digits[len++] = (char)('0' + n % 10); n /= 10; } while (n);
    while (len) parser_dump_put_c(o, digits[--len]);
}
static void parser_dump_put_name(parser_dump_KOut *o, const KAst *a, size_t first, size_t end) {
    for (size_t i = first; i < end; i++) parser_dump_put_token(o, keel_buffer_KLexeme_ptr(&a->tokens, i)->token);
}


static void parser_dump_put_spelled(parser_dump_KOut *o, const KAst *a, size_t first, size_t end) {
    for (size_t j = first; j < end; j++) {
        KToken tk = keel_buffer_KLexeme_ptr(&a->tokens, j)->token;
        if (j > first) {
            KToken previous = keel_buffer_KLexeme_ptr(&a->tokens, j - 1)->token;
            bool dot = token_is_punct(tk, ".") || token_is_punct(previous, ".");
            bool bracket = token_is_punct(tk, "(") || token_is_punct(tk, ")") ||
                           token_is_punct(tk, ",") || token_is_punct(previous, "(");
            if (!dot && !bracket) parser_dump_put_c(o, ' ');
        }
        parser_dump_put_token(o, tk);
    }
}
static void parser_dump_put_symbol(parser_dump_KOut *o, const KAst *a, const KAstNode *node) {
    const KAstNode *owner = keel_buffer_KAstNode_ptr(&a->nodes, a->module);

    if (owner->name_end == owner->name_first + 1 &&
        token_is_ident_named(keel_buffer_KLexeme_ptr(&a->tokens, owner->name_first)->token, "keel")) {
        parser_dump_put_name(o, a, node->name_first, node->name_end);
        return;
    }
    for (size_t i = owner->name_first; i < owner->name_end; i++) {
        KToken t = keel_buffer_KLexeme_ptr(&a->tokens, i)->token;
        if (token_is_punct(t, ".")) parser_dump_put_c(o, '_');
        else parser_dump_put_token(o, t);
    }
    parser_dump_put_c(o, '_');
    parser_dump_put_name(o, a, node->name_first, node->name_end);
}
static void parser_dump_put_pos(parser_dump_KOut *o, const KAst *a, const char *path, size_t at) {
    KToken tk = keel_buffer_KLexeme_ptr(&a->tokens, at)->token;
    size_t off = (size_t)(tk.ptr - a->source.ptr);
    size_t line = 1, col = 1;
    for (size_t i = 0; i < off; i++) {
        char c = a->source.ptr[i];
        if (c == '\n' || (c == '\r' && !(i + 1 < a->source.len && a->source.ptr[i + 1] == '\n'))) {
            line++; col = 1;
        } else if (c != '\r') col++;
    }
    if (path && *path) { parser_dump_put_s(o, path); parser_dump_put_c(o, ':'); }
    parser_dump_put_uint(o, line); parser_dump_put_c(o, ':'); parser_dump_put_uint(o, col); parser_dump_put_c(o, '\n');
}

size_t parser_dump_tree(const KAst *a, const char *path, keel_slice_char output) {
    parser_dump_KOut o = {output, 0};
    for (size_t i = 0; i < a->nodes.len; i++) {
        const KAstNode *n = keel_buffer_KAstNode_ptr(&a->nodes, i);
        switch (n->kind) {
            case K_AST_MODULE:
                parser_dump_put_s(&o, "module\t"); parser_dump_put_name(&o, a, n->name_first, n->name_end);
                break;
            case K_AST_IMPORT:
                parser_dump_put_s(&o, "import\t"); parser_dump_put_name(&o, a, n->name_first, n->name_end);
                if (n->alias != (size_t)-1) {
                    parser_dump_put_s(&o, " as "); parser_dump_put_token(&o, keel_buffer_KLexeme_ptr(&a->tokens, n->alias)->token);
                }
                if (n->has_types) parser_dump_put_s(&o, " types");
                break;
            case K_AST_IMPORT_C:
                parser_dump_put_s(&o, "import_c\t"); parser_dump_put_name(&o, a, n->name_first, n->name_end);
                break;
            case K_AST_INSTANCE: {


                parser_dump_put_s(&o, "decl\tinstance\t"); parser_dump_put_spelled(&o, a, n->name_first, n->name_end);
                parser_dump_put_c(&o, '\t');
                keel_slice_char text = { (size_t)(keel_buffer_KLexeme_ptr(&a->tokens, n->name_end - 1)->token.ptr +
                                                   keel_buffer_KLexeme_ptr(&a->tokens, n->name_end - 1)->token.len -
                                                   keel_buffer_KLexeme_ptr(&a->tokens, n->name_first)->token.ptr),
                                          (char *)keel_buffer_KLexeme_ptr(&a->tokens, n->name_first)->token.ptr };
                char sym[256];
                size_t len = a->symbols ? instances_spec_symbol(text, a->symbols, sym, sizeof sym) : SIZE_MAX;
                if (len == SIZE_MAX) parser_dump_put_c(&o, '-');
                else for (size_t j = 0; j < len; j++) parser_dump_put_c(&o, sym[j]);
                break;
            }
            case K_AST_MODIFIER: case K_AST_TAGS: case K_AST_TYPE:
            case K_AST_CONSTEXPR: case K_AST_FUNCTION: case K_AST_VARIABLE:
            case K_AST_PROTOCOL:
                if (n->name_first == n->name_end) continue;
                parser_dump_put_s(&o, "decl\t"); parser_dump_put_s(&o, n->is_public ? "pub" : "priv");
                if (n->is_inline) parser_dump_put_s(&o, " inline");
                switch (n->kind) {
                    case K_AST_MODIFIER: parser_dump_put_s(&o, " modifier"); break;
                    case K_AST_TAGS: parser_dump_put_s(&o, " tags"); break;
                    case K_AST_TYPE: parser_dump_put_s(&o, " type"); break;
                    case K_AST_CONSTEXPR: parser_dump_put_s(&o, " constexpr"); break;
                    case K_AST_FUNCTION: parser_dump_put_s(&o, " func"); break;
                    case K_AST_PROTOCOL: parser_dump_put_s(&o, " protocol"); break;
                    default: parser_dump_put_s(&o, " var"); break;
                }
                parser_dump_put_c(&o, '\t');
                parser_dump_put_name(&o, a, n->name_first, n->name_end);
                parser_dump_put_c(&o, '\t');
                if (n->kind == K_AST_PROTOCOL) parser_dump_put_c(&o, '-');
                else parser_dump_put_symbol(&o, a, n);
                break;
            default: continue;
        }
        parser_dump_put_c(&o, '\t'); parser_dump_put_pos(&o, a, path, n->anchor);
    }
    for(size_t i=0;i<a->instances.len;i++) {
        const KInstanceUse *use=keel_buffer_KInstanceUse_ptr(&a->instances, i);
        parser_dump_put_s(&o,"inst\t");
        for(size_t j=use->first;j<use->end;j++) {
            KToken tk=keel_buffer_KLexeme_ptr(&a->tokens, j)->token;
            if(j>use->first) {
                KToken previous=keel_buffer_KLexeme_ptr(&a->tokens, j-1)->token;
                bool dot=token_is_punct(tk,".")||token_is_punct(previous,".");
                bool bracket=token_is_punct(tk,"(")||token_is_punct(tk,")")||token_is_punct(tk,",")||token_is_punct(previous,"(");
                if(!dot&&!bracket)parser_dump_put_c(&o,' ');
            }
            parser_dump_put_token(&o,tk);
        }
        parser_dump_put_c(&o,'\t');
        for(size_t j=0;j<use->symbol_len;j++)parser_dump_put_c(&o,use->symbol[j]);
        parser_dump_put_c(&o,'\t');parser_dump_put_pos(&o,a,path,use->first);
    }


    for(size_t i=0;i<a->closure.len;i++) {
        const KClosure *e=keel_buffer_KClosure_ptr(&a->closure,i);
        if(e->origin==K_CLOSURE_WRITTEN)continue;
        parser_dump_put_s(&o,"closure\t");
        for(size_t j=0;j<e->symbol_len;j++)parser_dump_put_c(&o,e->symbol[j]);
        parser_dump_put_c(&o,'\t');
        if(e->origin==K_CLOSURE_CALL)parser_dump_put_s(&o,e->kind==K_CLOSURE_PROTOCOL_FUNCTION?"call function":"call");
        else {
            const KClosure *f=keel_buffer_KClosure_ptr(&a->closure,(size_t)e->from);
            for(size_t j=0;j<f->symbol_len;j++)parser_dump_put_c(&o,f->symbol[j]);
            parser_dump_put_c(&o,'.');
            if(e->arity==SIZE_MAX)parser_dump_put_s(&o,"fields");
            else { parser_dump_put_token(&o,e->verb);parser_dump_put_c(&o,'/');parser_dump_put_uint(&o,e->arity); }
        }
        parser_dump_put_c(&o,'\n');
    }
    for(size_t i=0;i<a->closure.len;i++) {
        const KClosure *e=keel_buffer_KClosure_ptr(&a->closure,i);
        for(size_t u=0;u<e->unavailable_count;u++) {
            const KUnavailable *v=keel_buffer_KUnavailable_ptr(&a->unavailable,e->unavailable_first+u);
            parser_dump_put_s(&o,"unavailable\t");
            for(size_t j=0;j<e->symbol_len;j++)parser_dump_put_c(&o,e->symbol[j]);
            parser_dump_put_c(&o,'\t');parser_dump_put_token(&o,v->verb);parser_dump_put_c(&o,'/');parser_dump_put_uint(&o,v->arity);parser_dump_put_c(&o,'\t');
            for(size_t j=0;j<v->cause_len;j++)parser_dump_put_c(&o,a->closure_text.ptr[v->cause_text+j]);
            parser_dump_put_c(&o,'\n');
        }
    }
    static const char *const island_names[]={"type","name","call","ref","defer",
        "implicit-init","foreach","match","index","range-index","array","array-index","walk",
        "parallel","worker-exit","else","extent","column"};
    for(size_t i=0;i<a->islands.len;i++) {
        const KIsland *island=keel_buffer_KIsland_ptr(&a->islands, i);
        parser_dump_put_s(&o,"ilha\t");parser_dump_put_s(&o,island_names[island->kind]);parser_dump_put_c(&o,'\t');
        for(size_t j=0;j<island->text_len;j++)parser_dump_put_c(&o,a->island_text.ptr[island->text+j]);
        parser_dump_put_c(&o,'\t');parser_dump_put_pos(&o,a,path,island->anchor);
    }
    return o.n;
}
