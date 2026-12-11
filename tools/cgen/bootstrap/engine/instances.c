/* instances.c — generated from instances.k by cgen, C11 profile. */
#include "instances.h"
#include "diag.h"
#include "lexer.h"
#include "names.h"
#include "parser/parser_declarator.h"
#include "parser/parser_scan.h"
#include "token.h"
#line 1 "instances.k"






















static void instances_append(instances_Name *n,keel_slice_char s) {
    if(s.len>n->cap-n->len){n->ok=false;return;}
    memcpy(n->ptr+n->len,s.ptr,s.len);n->len+=s.len;
}
static void instances_text(instances_Name *n,const char *s){instances_append(n,diag_text(s));}
static int instances_qualifier(KToken t) {
    if(token_spelled(t,"const"))return 1;
    if(token_spelled(t,"volatile"))return 2;
    if(token_spelled(t,"_Atomic"))return 4;
    return 0;
}
static bool instances_dimension(keel_slice_char s,const KSymbolTable *symbols,instances_Name *name) {
    const KSymbol *sym=names_resolve(symbols,s);
    if(sym&&sym->kind==K_SYM_CONSTANT)s=sym->value;
    while(s.len&&s.ptr[0]==' '){s.ptr++;s.len--;}
    while(s.len&&s.ptr[s.len-1]==' ')s.len--;
    if(!s.len)return false;
    for(size_t i=0;i<s.len;i++)if(s.ptr[i]<'0'||s.ptr[i]>'9')return false;
    while(s.len>1&&s.ptr[0]=='0'){s.ptr++;s.len--;}
    instances_append(name,s);return name->ok;
}
static bool instances_type_name(keel_slice_char source,const KSymbolTable *symbols,instances_Name *name,int depth,int quals) {
    if(depth>K_SPEC_MAX_DEPTH)return false;
    KLexer lx;lexer_init(&lx,source,NULL);TKPpKind pp;
    KToken first=lexer_next(&lx,&pp);
    while(instances_qualifier(first)){quals|=instances_qualifier(first);first=lexer_next(&lx,&pp);}
    bool tag=token_spelled(first,"struct")||token_spelled(first,"union")||token_spelled(first,"enum");
    if(tag)first=lexer_next(&lx,&pp);
    KLexer look=lx;KToken next;
    keel_slice_char qualified={0};
    const KSymbol *sym=NULL;
    const char *primitive=NULL;
    KSpecifier spec={0};
    if(!tag&&(names_c_arith_word(first)||token_spelled(first,"char"))) {

        KToken run[8];size_t n=0;
        while(n<8&&(names_c_arith_word(first)||token_spelled(first,"char"))){run[n++]=first;first=lexer_next(&look,&pp);}
        primitive=names_c_words_primitive(run,n);
        if(!primitive)return false;
        next=first;lx=look;
    } else {
    qualified=parser_scan_qualified_name(&look,first,&next,&pp);
    sym=names_resolve(symbols,qualified);
    primitive=names_primitive(qualified);
    if(sym&&sym->kind==K_SYM_MODIFIER) {
        if(!parser_declarator_known_type(&lx,first,symbols,&spec,&next,&pp))return false;
    } else lx=look;
    }
    while(instances_qualifier(next)){quals|=instances_qualifier(next);next=lexer_next(&lx,&pp);}
    if(next.len)return false;

    if (!tag && sym && sym->kind == K_SYM_TYPE && sym->alias.len) {
        const KSymbolTable *home = sym->origin && sym->origin->ast ? sym->origin->ast->symbols : symbols;
        return instances_type_name(sym->alias, home, name, depth + 1, quals);
    }
    if(quals&1)instances_text(name,"const_");
    if(quals&2)instances_text(name,"volatile_");
    if(quals&4)instances_text(name,"atomic_");
    if(primitive)instances_text(name,primitive);
    else {

        if(!sym||!sym->origin)return false;
        size_t need=names_mangle(sym,(keel_slice_char){name->cap-name->len,name->ptr+name->len});
        if(need>name->cap-name->len){name->ok=false;return false;}
        name->len+=need;
        if(sym->kind==K_SYM_MODIFIER) {
            if(spec.dim_count!=(size_t)sym->dim_arity)return false;
            for(size_t i=0;i<spec.dim_count;i++){
                instances_text(name,"_");if(!instances_dimension(spec.dims[i],symbols,name))return false;
            }
            for(size_t i=0;i<spec.arg_count;i++){
                instances_text(name,"_");if(!instances_type_name(spec.args[i],symbols,name,depth+1,0))return false;
            }
        }
    }
    return name->ok;
}
size_t instances_spec_symbol(keel_slice_char src,const KSymbolTable *symbols,char *out,size_t cap) {
    instances_Name name={out,0,cap,true};
    return instances_type_name(src,symbols,&name,0,0)?name.len:SIZE_MAX;
}
bool instances_collect(KAst *a,KDiagnosticSink *sink) {
    a->instances.len=0;
    if(!a->symbols)return true;
    const KAstNode *mod=keel_buffer_KAstNode_ptr(&a->nodes, a->module);


    if(mod->dim_first!=mod->dim_end||mod->tags_first!=mod->tags_end||mod->type_first!=mod->type_end)return true;
    for(size_t i=0;i<a->tokens.len;i++) {
        if(keel_buffer_KLexeme_ptr(&a->tokens, i)->directive||!token_is_ident(keel_buffer_KLexeme_ptr(&a->tokens, i)->token))continue;
        bool opaque=false;
        for(size_t j=0;j<a->nodes.len;j++){
            KAstNode *n=keel_buffer_KAstNode_ptr(&a->nodes, j);
            if((n->kind==K_AST_EXTERN_C||n->kind==K_AST_IMPORT||n->kind==K_AST_MODULE)&&i>=n->first&&i<n->end){opaque=true;break;}
        }
        if(opaque)continue;
        if(i&&token_is_punct(keel_buffer_KLexeme_ptr(&a->tokens, i-1)->token,"."))continue;
        KToken first=keel_buffer_KLexeme_ptr(&a->tokens, i)->token;
        keel_slice_char rest={(size_t)(a->source.ptr+a->source.len-first.ptr),first.ptr};
        KLexer lx;lexer_init(&lx,rest,NULL);TKPpKind pp;first=lexer_next(&lx,&pp);
        KSpecifier spec;KToken next={0};bool too_deep=false;
        if(!parser_declarator_known_type_checked(&lx,first,a->symbols,&spec,&too_deep,&next,&pp)||spec.kind!=K_SPEC_MODIFIER) {
            if(too_deep){diag_emit(sink,K_DIAG_INSTANCE_DEPTH,first,(KDiagArgs){{first}});return false;}
            continue;
        }
        KInstanceUse use={.first=i};
        instances_Name name={use.symbol,0,K_GENERATED_NAME_MAX,true};
        if(!instances_type_name(spec.text,a->symbols,&name,0,0)) {
            if(!name.ok){diag_emit(sink,K_DIAG_NAME_TOO_LONG,first,(KDiagArgs){{first}});return false;}
            continue;
        }
        use.symbol_len=name.len;
        use.end=i+1;
        while(use.end<a->tokens.len&&keel_buffer_KLexeme_ptr(&a->tokens, use.end)->token.ptr<spec.text.ptr+spec.text.len)use.end++;
        bool exists=false;
        for(size_t j=0;j<a->instances.len;j++)
            if(keel_buffer_KInstanceUse_ptr(&a->instances, j)->symbol_len==use.symbol_len&&!memcmp(keel_buffer_KInstanceUse_ptr(&a->instances, j)->symbol,use.symbol,use.symbol_len)){exists=true;break;}
        if(exists)continue;
        if(a->instances.len==a->instances.cap){diag_emit(sink,K_DIAG_CAPACITY,first,(KDiagArgs){{diag_text("this module writes more distinct instances than its instance table holds (one entry per token): split the module")}});return false;}
        (*keel_buffer_KInstanceUse_ptr(&a->instances, a->instances.len++))=use;
    }
    return true;
}
