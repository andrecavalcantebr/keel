/*
   FILE: instances.k
   DESC: Instances of the keel modifiers: names and mangling
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module instances;
import_c "engine/ast_types.h";
import_c "engine/parser/parser.h";
import diag;
import lexer;
import token;
import names;
import parser.scan;
import parser.declarator;
/* engine/instances.k — the generic instances a module uses directly (`outcome i32`), and the C
 * symbol of a concrete type as written (spec_symbol). Level 1: the C bodies are the same, the names
 * are the module's. */


typedef struct {char *ptr;size_t len,cap;bool ok;} Name;
priv void append(Name *n,keel_slice_char s) {
    if(s.len>n->cap-n->len){n->ok=false;return;}
    memcpy(n->ptr+n->len,s.ptr,s.len);n->len+=s.len;
}
priv void text(Name *n,const char *s){append(n,diag.text(s));}
priv int qualifier(KToken t) {
    if(token.spelled(t,"const"))return 1;
    if(token.spelled(t,"volatile"))return 2;
    if(token.spelled(t,"_Atomic"))return 4;
    return 0;
}
priv bool dimension(keel_slice_char s,const KSymbolTable *symbols,Name *name) {
    const KSymbol *sym=names.resolve(symbols,s);
    if(sym&&sym->kind==K_SYM_CONSTANT)s=sym->value;
    while(s.len&&s.ptr[0]==' '){s.ptr++;s.len--;}
    while(s.len&&s.ptr[s.len-1]==' ')s.len--;
    if(!s.len)return false;
    for(size_t i=0;i<s.len;i++)if(s.ptr[i]<'0'||s.ptr[i]>'9')return false;
    while(s.len>1&&s.ptr[0]=='0'){s.ptr++;s.len--;}
    append(name,s);return name->ok;
}
priv bool type_name(keel_slice_char source,const KSymbolTable *symbols,Name *name,int depth,int quals) {
    if(depth>K_SPEC_MAX_DEPTH)return false;
    KLexer lx;lexer.init(&lx,source,NULL);TKPpKind pp;
    KToken first=lexer.next(&lx,&pp);
    while(qualifier(first)){quals|=qualifier(first);first=lexer.next(&lx,&pp);}
    bool tag=token.spelled(first,"struct")||token.spelled(first,"union")||token.spelled(first,"enum");
    if(tag)first=lexer.next(&lx,&pp);
    KLexer look=lx;KToken next;
    keel_slice_char qualified={0};
    const KSymbol *sym=NULL;
    const char *primitive=NULL;
    KSpecifier spec={0};
    if(!tag&&(names.c_arith_word(first)||token.spelled(first,"char"))) {
        /* the C words of one arithmetic type name the keel type (spec §4.2, rule 3) */
        KToken run[8];size_t n=0;
        while(n<8&&(names.c_arith_word(first)||token.spelled(first,"char"))){run[n++]=first;first=lexer.next(&look,&pp);}
        primitive=names.c_words_primitive(run,n);
        if(!primitive)return false;
        next=first;lx=look;
    } else {
    qualified=parser.scan.qualified_name(&look,first,&next,&pp);
    sym=names.resolve(symbols,qualified);
    primitive=names.primitive(qualified);
    if(sym&&sym->kind==K_SYM_MODIFIER) {
        if(!parser.declarator.known_type(&lx,first,symbols,&spec,&next,&pp))return false;
    } else lx=look;
    }
    while(qualifier(next)){quals|=qualifier(next);next=lexer.next(&lx,&pp);}
    if(next.len)return false;
    /* The alias and its underlying instance name the same type. */
    if (!tag && sym && sym->kind == K_SYM_TYPE && sym->alias.len) {
        const KSymbolTable *home = sym->origin && sym->origin->ast ? sym->origin->ast->symbols : symbols;
        return type_name(sym->alias, home, name, depth + 1, quals);
    }
    if(quals&1)text(name,"const_");
    if(quals&2)text(name,"volatile_");
    if(quals&4)text(name,"atomic_");
    if(primitive)text(name,primitive);
    else {
        /* A generic binder has no origin yet: it is not a concrete use. */
        if(!sym||!sym->origin)return false;
        size_t need=names.mangle(sym,(keel_slice_char){name->cap-name->len,name->ptr+name->len});
        if(need>name->cap-name->len){name->ok=false;return false;}
        name->len+=need;
        if(sym->kind==K_SYM_MODIFIER) {
            if(spec.dim_count!=(size_t)sym->dim_arity)return false;
            for(size_t i=0;i<spec.dim_count;i++){
                text(name,"_");if(!dimension(spec.dims[i],symbols,name))return false;
            }
            for(size_t i=0;i<spec.arg_count;i++){
                text(name,"_");if(!type_name(spec.args[i],symbols,name,depth+1,0))return false;
            }
        }
    }
    return name->ok;
}
pub size_t spec_symbol(keel_slice_char src,const KSymbolTable *symbols,char *out,size_t cap) {
    Name name={out,0,cap,true};
    return type_name(src,symbols,&name,0,0)?name.len:SIZE_MAX;
}
pub bool collect(KAst *a,KDiagnosticSink *sink) {
    a->instances.len=0;
    if(!a->symbols)return true;
    const KAstNode *mod=keel_buffer_KAstNode_ptr(&a->nodes, a->module);
    /* Generic definitions are templates; their concrete closure is not the
       direct-use pass, and cannot be named before substitution. */
    if(mod->dim_first!=mod->dim_end||mod->tags_first!=mod->tags_end||mod->type_first!=mod->type_end)return true;
    for(size_t i=0;i<a->tokens.len;i++) {
        if(keel_buffer_KLexeme_ptr(&a->tokens, i)->directive||!token.is_ident(keel_buffer_KLexeme_ptr(&a->tokens, i)->token))continue;
        bool opaque=false;
        for(size_t j=0;j<a->nodes.len;j++){
            KAstNode *n=keel_buffer_KAstNode_ptr(&a->nodes, j);
            if((n->kind==K_AST_EXTERN_C||n->kind==K_AST_IMPORT||n->kind==K_AST_MODULE)&&i>=n->first&&i<n->end){opaque=true;break;}
        }
        if(opaque)continue;
        if(i&&token.is_punct(keel_buffer_KLexeme_ptr(&a->tokens, i-1)->token,"."))continue;
        KToken first=keel_buffer_KLexeme_ptr(&a->tokens, i)->token;
        keel_slice_char rest={(size_t)(a->source.ptr+a->source.len-first.ptr),first.ptr};
        KLexer lx;lexer.init(&lx,rest,NULL);TKPpKind pp;first=lexer.next(&lx,&pp);
        KSpecifier spec;KToken next={0};bool too_deep=false;
        if(!parser.declarator.known_type_checked(&lx,first,a->symbols,&spec,&too_deep,&next,&pp)||spec.kind!=K_SPEC_MODIFIER) {
            if(too_deep){diag.emit(sink,K_DIAG_INSTANCE_DEPTH,first,(KDiagArgs){{first}});return false;}
            continue;
        }
        KInstanceUse use={.first=i};
        Name name={use.symbol,0,K_GENERATED_NAME_MAX,true};
        if(!type_name(spec.text,a->symbols,&name,0,0)) {
            if(!name.ok){diag.emit(sink,K_DIAG_NAME_TOO_LONG,first,(KDiagArgs){{first}});return false;}
            continue;
        }
        use.symbol_len=name.len;
        use.end=i+1;
        while(use.end<a->tokens.len&&keel_buffer_KLexeme_ptr(&a->tokens, use.end)->token.ptr<spec.text.ptr+spec.text.len)use.end++;
        bool exists=false;
        for(size_t j=0;j<a->instances.len;j++)
            if(keel_buffer_KInstanceUse_ptr(&a->instances, j)->symbol_len==use.symbol_len&&!memcmp(keel_buffer_KInstanceUse_ptr(&a->instances, j)->symbol,use.symbol,use.symbol_len)){exists=true;break;}
        if(exists)continue;
        if(a->instances.len==a->instances.cap){diag.emit(sink,K_DIAG_CAPACITY,first,(KDiagArgs){{diag.text("this module writes more distinct instances than its instance table holds (one entry per token): split the module")}});return false;}
        (*keel_buffer_KInstanceUse_ptr(&a->instances, a->instances.len++))=use;
    }
    return true;
}
