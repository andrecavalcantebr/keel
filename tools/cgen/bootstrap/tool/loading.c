/* loading.c — generated from loading.k by cgen, C11 profile. */
#include "loading.h"
#include "paths.h"
#include "read_source.h"
#include "report.h"
#line 1 "loading.k"

















































static loading_CgenModuleEntry *loading_find(loading_CgenTool *t, keel_slice_char name) {
    for (loading_CgenModuleEntry *e = t->mods; e; e = e->next)
        if (k_symtab_same_name(e->module.name, name)) return e;
    return NULL;
}
static keel_slice_char loading_span(const KAst *a, size_t first, size_t end) {
    if (first >= end) return (keel_slice_char){0};
    KToken x = keel_buffer_KLexeme_ptr(&a->tokens, first)->token, y = keel_buffer_KLexeme_ptr(&a->tokens, end-1)->token;
    return (keel_slice_char){(size_t)(y.ptr+y.len-x.ptr), x.ptr};
}
static int loading_identifiers(const KAst *a, size_t first, size_t end) {
    int n = 0;
    for (size_t i=first; i<end; i++) if (token_is_ident(keel_buffer_KLexeme_ptr(&a->tokens, i)->token)) n++;
    return n;
}

static KLoadResult loading_limit(loading_CgenTool *t, loading_CgenModuleEntry *e, size_t before, const char *what);
static KLoadResult loading_failure(loading_CgenTool *t, loading_CgenModuleEntry *e, KDiagId id,
                           size_t before) {
    e->state = CGEN_FAILED;
    if (diag_count(t->diag, K_ERROR) == before) {
        keel_slice_char at = e->ast.source.ptr ? e->ast.source : e->module.name;
        if (e->ast.error_token < e->ast.tokens.len)
            at = keel_buffer_KLexeme_ptr(&e->ast.tokens, e->ast.error_token)->token;
        diag_emit(t->diag,id,at,(KDiagArgs){{e->module.name}});
    }
    return K_LOAD_ERROR;
}
static KLoadResult loading_limit(loading_CgenTool *t, loading_CgenModuleEntry *e, size_t before, const char *what) {
    e->state = CGEN_FAILED;
    if (diag_count(t->diag, K_ERROR) == before) {
        keel_slice_char at = e->ast.source.ptr ? e->ast.source : e->module.name;
        if (e->ast.error_token < e->ast.tokens.len)
            at = keel_buffer_KLexeme_ptr(&e->ast.tokens, e->ast.error_token)->token;
        diag_emit(t->diag, K_DIAG_CAPACITY, at, (KDiagArgs){{ diag_text(what) }});
    }
    return K_LOAD_ERROR;
}
static bool loading_exports(loading_CgenTool *t, loading_CgenModuleEntry *e) {
    KAst *a=&e->ast;
    KAstNode *mod=keel_buffer_KAstNode_ptr(&a->nodes, a->module);
    int dims=loading_identifiers(a,mod->dim_first,mod->dim_end);
    int arity=dims+loading_identifiers(a,mod->tags_first,mod->tags_end)+loading_identifiers(a,mod->type_first,mod->type_end);
    e->exports=CGEN_NEW(t->arena,KSymbol,a->nodes.len+1);
    if (!e->exports) return false;
    for (size_t i=0;i<a->nodes.len;i++) {
        KAstNode *n=keel_buffer_KAstNode_ptr(&a->nodes, i);
        if (n->name_first==n->name_end) continue;
        KSymKind kind;
        switch(n->kind) {
        case K_AST_TYPE: kind=K_SYM_TYPE; break;
        case K_AST_MODIFIER: kind=K_SYM_MODIFIER; break;
        case K_AST_TAGS: kind=K_SYM_TAGS; break;
        case K_AST_FUNCTION: kind=K_SYM_FUNCTION; break;
        case K_AST_VARIABLE: kind=K_SYM_VARIABLE; break;
        case K_AST_CONSTEXPR: kind=K_SYM_CONSTANT; break;
        case K_AST_PROTOCOL: kind=K_SYM_PROTOCOL; break;
        default: continue;
        }
        KSymbol sym={.name=loading_span(a,n->name_first,n->name_end),.kind=kind,
                     .arity=kind==K_SYM_MODIFIER?arity:0,.origin=&e->module,
                     .dim_arity=kind==K_SYM_MODIFIER?dims:0};
        if (kind==K_SYM_CONSTANT) {
            for(size_t j=n->name_end;j+1<n->end;j++)
                if(token_is_punct(keel_buffer_KLexeme_ptr(&a->tokens, j)->token,"=")) {
                    sym.value=loading_span(a,j+1,n->end-1); break;
                }
        }








        bool found=false;
        for(size_t j=0;j<e->symbols.len;j++) {
            KSymbol *s=keel_buffer_KSymbol_ptr(&e->symbols, j);
            if(!s->origin && s->kind==sym.kind && k_symtab_same_name(s->name,sym.name)) {sym.alias=s->alias;*s=sym;found=true;break;}
        }
        if(!found) {
            if(e->symbols.len==e->symbols.cap)return false;
            (*keel_buffer_KSymbol_ptr(&e->symbols, e->symbols.len++))=sym;
        }
        if(n->is_public)e->exports[e->module.symbol_count++]=sym;
    }
    e->module.symbols=e->exports;
    return true;
}




static bool loading_check_stem(loading_CgenTool *t, const char *path, keel_slice_char at) {
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    size_t len = strlen(base);
    if (len < 3 || strcmp(base + len - 2, ".k") != 0) return true;
    keel_slice_char stem = { len - 2, (char *)base };
    if (!token_is_ident(stem)) {
        diag_emit(t->diag, K_DIAG_INVALID_STEM, at, (KDiagArgs){{ stem }});
        return false;
    }
    char dir[4096];
    size_t dlen = (size_t)(base - path);
    if (dlen >= sizeof dir) return true;
    memcpy(dir, path, dlen);
    dir[dlen] = 0;
    DIR *d = opendir(dlen ? dir : ".");
    if (!d) return true;
    bool ok = true;
    for (struct dirent *x; ok && (x = readdir(d)) != NULL; ) {
        if (strcmp(x->d_name, base) != 0 && strcasecmp(x->d_name, base) == 0) {
            string other = cgen_string_dup(t->arena, x->d_name, strlen(x->d_name));
            if (other.ptr)
                diag_emit(t->diag, K_DIAG_CASE_AMBIGUOUS_STEM, at,
                            (KDiagArgs){{ (keel_slice_char){ len, (char *)base }, (keel_slice_char){ other.len, other.ptr } }});
            ok = false;
        }
    }
    closedir(d);
    return ok;
}




size_t loading_sources(void *v, const char **out, size_t cap) {
    loading_CgenTool *t = v;
    size_t n = 0;
    for (loading_CgenModuleEntry *e = t->mods; e; e = e->next)
        if (e->path.ptr && e->state == CGEN_DONE) { if (n < cap) out[n] = str_cstr(e->path); n++; }
    return n;
}

static KLoadResult loading_load_file(loading_CgenTool *t, keel_slice_char name, const char *path,
                             long long mtime, KModule **out, const keel_slice_char *given) {
    size_t before=diag_count(t->diag,K_ERROR);
    loading_CgenModuleEntry *e=CGEN_NEW(t->arena,loading_CgenModuleEntry,1);
    if(!e) {
        diag_emit(t->diag,K_DIAG_CAPACITY,diag_text("module entry"),(KDiagArgs){{diag_text("the arena has no room for another module: import fewer modules, or raise CGEN_ARENA_CAPACITY and rebuild the cgen")}});
        return K_LOAD_ERROR;
    }
    e->path=cgen_string_dup(t->arena,path,strlen(path));
    string saved=cgen_string_dup(t->arena,name.ptr,name.len);
    e->module.name=(keel_slice_char){saved.len,saved.ptr};
    e->state=CGEN_PENDING;e->next=t->mods;t->mods=e;
    if(!saved.ptr||!e->path.ptr)return loading_limit(t,e,before,"the arena has no room for this module's name and path: import fewer modules, or raise CGEN_ARENA_CAPACITY and rebuild the cgen");
    keel_buffer_char source;
    if(given)source=(keel_buffer_char){.ptr=given->ptr,.len=given->len,.cap=given->len};
    else if(!read_source_read(t->arena,path,&source)){



        e->state=CGEN_FAILED;return K_LOAD_ERROR;
    }
    e->ast.source=(keel_slice_char){source.len,source.ptr};
    size_t count=k_lexemes(e->ast.source,NULL,0,NULL);
    if(count>SIZE_MAX/sizeof(KLexeme)-1 || count>SIZE_MAX/sizeof(KAstNode)-1)
        return loading_limit(t,e,before,"the file has more tokens than the cgen can index: split the module");
    e->ast.tokens=keel_buffer_KLexeme_from(CGEN_NEW(t->arena,KLexeme,count+1),count+1);
    e->ast.nodes=keel_buffer_KAstNode_from(CGEN_NEW(t->arena,KAstNode,count+1),count+1);
    if(!e->ast.tokens.ptr||!e->ast.nodes.ptr)return loading_limit(t,e,before,"the arena has no room for this module's token and node tables: import fewer modules, or raise CGEN_ARENA_CAPACITY and rebuild the cgen");
    e->ast.tokens.len=count;
    k_lexemes(e->ast.source,e->ast.tokens.ptr,count,t->diag);
    if(diag_count(t->diag,K_ERROR)>before)return loading_failure(t,e,K_DIAG_LOAD_FAILED,before);
    if(!parser_delimiters_check(&e->ast,t->diag))return loading_failure(t,e,K_DIAG_LOAD_FAILED,before);
    {
        keel_slice_char at=e->ast.source.len?(keel_slice_char){1,e->ast.source.ptr}:e->module.name;
        if(!given&&!loading_check_stem(t,str_cstr(e->path),at))return loading_failure(t,e,K_DIAG_LOAD_FAILED,before);

        if(!count||keel_buffer_KLexeme_ptr(&e->ast.tokens,0)->directive||
           !token_spelled(keel_buffer_KLexeme_ptr(&e->ast.tokens,0)->token,"module")) {
            if(count)at=keel_buffer_KLexeme_ptr(&e->ast.tokens,0)->token;
            diag_emit(t->diag,K_DIAG_MISSING_MODULE,at,(KDiagArgs){{at}});
            return loading_failure(t,e,K_DIAG_LOAD_FAILED,before);
        }
    }
    if(!ast_parse_headers(&e->ast)) {


        if(e->ast.error_is_capacity)return loading_limit(t,e,before,"more than 8 binders in one `dim`, `tags` or `type` list of the `module` line: the cgen holds 8 per list; split the module");


        const KLexeme *last=count?keel_buffer_KLexeme_ptr(&e->ast.tokens,count-1):NULL;
        if(last&&!last->directive&&!token_is_punct(last->token,";")&&!token_is_punct(last->token,"}"))
            diag_emit(t->diag,K_DIAG_UNEXPECTED_EOF,last->token,(KDiagArgs){{last->token}});
        return loading_failure(t,e,K_DIAG_PARSE_FAILED,before);
    }
    KAstNode *mod=keel_buffer_KAstNode_ptr(&e->ast.nodes, e->ast.module);
    keel_slice_char declared=loading_span(&e->ast,mod->name_first,mod->name_end);




    if(name.len==0) {
        diag_emit(t->diag,K_DIAG_SOURCE_OUTSIDE_ROOTS,declared,(KDiagArgs){{diag_text(path)}});
        return loading_failure(t,e,K_DIAG_LOAD_FAILED,before);
    }
    char declared_name[4096];
    size_t declared_size=names_normalize(declared,(keel_slice_char){sizeof declared_name,declared_name});
    if(declared_size==SIZE_MAX||!k_symtab_same_name(name,(keel_slice_char){declared_size,declared_name})) {
        diag_emit(t->diag,K_DIAG_MODULE_PATH_MISMATCH,declared,(KDiagArgs){{e->module.name,declared}});
        return loading_failure(t,e,K_DIAG_LOAD_FAILED,before);
    }



    size_t capacity=count+1;
    loading_CgenModuleEntry *parent=t->active;
    t->active=e;e->module.closure_mtime=mtime;



    for(size_t i=0;i<e->ast.nodes.len;i++) {
        KAstNode *n=keel_buffer_KAstNode_ptr(&e->ast.nodes, i);
        if(n->kind!=K_AST_IMPORT)continue;
        KModule *m=NULL;
        KLoadResult x=loading_load(t,loading_span(&e->ast,n->name_first,n->name_end),&m);
        if(x==K_LOAD_OK||x==K_LOAD_ALREADY)capacity+=m->symbol_count+2;
    }
    if(!k_symtab_same_name(name,diag_text("keel"))) {
        KModule *m=NULL;KLoadResult x=loading_load(t,diag_text("keel"),&m);
        if(x==K_LOAD_OK||x==K_LOAD_ALREADY)capacity+=m->symbol_count+1;
    }



    size_t own=diag_count(t->diag,K_ERROR);
    if(capacity>SIZE_MAX/sizeof(KSymbol)) {t->active=parent;return loading_limit(t,e,before,"the symbol table of this module and its imports is too large to allocate: import fewer modules");}
    KSymbol *storage=CGEN_NEW(t->arena,KSymbol,capacity);
    if(!storage) {t->active=parent;return loading_limit(t,e,own,"the arena has no room for the symbol table of this module and its imports: import fewer modules, or raise CGEN_ARENA_CAPACITY and rebuild the cgen");}
    k_symtab_init(&e->symbols,storage,capacity);
    KLoader loader={loading_load,t};
    bool ok=storage && parser_header_resolve_imports(&e->ast,&loader,&e->symbols,t->diag);
    t->active=parent;
    if(!ok||diag_count(t->diag,K_ERROR)>own)return loading_failure(t,e,K_DIAG_LOAD_FAILED,before);

    for(size_t i=mod->type_first;i<mod->type_end;i++)
        if(token_is_ident(keel_buffer_KLexeme_ptr(&e->ast.tokens, i)->token))
            if(!k_symtab_insert(&e->symbols,keel_buffer_KLexeme_ptr(&e->ast.tokens, i)->token,K_SYM_TYPE,0))return loading_limit(t,e,own,"the symbol table of this module is full: split the module");
    (void)parser_decls_limit_hit();
    if(!ast_collect(&e->ast,&e->symbols)) {
        if(e->ast.error_is_tags_limit) {
            keel_slice_char at=keel_buffer_KLexeme_ptr(&e->ast.tokens,e->ast.error_token)->token;
            diag_emit(t->diag,K_DIAG_TAGS_LIMIT_EXCEEDED,at,(KDiagArgs){{at,diag_text(K_TAGS_MAX_ITEMS_TEXT)}});
            return loading_failure(t,e,K_DIAG_LOAD_FAILED,own);
        }
        if(e->ast.error_is_extent_limit) {
            keel_slice_char at=keel_buffer_KLexeme_ptr(&e->ast.tokens,e->ast.error_token)->token;
            diag_emit(t->diag,K_DIAG_EXTENT_LIMIT_EXCEEDED,at,(KDiagArgs){{at,diag_text(K_EXTENT_MAX_DIMS_TEXT)}});
            return loading_failure(t,e,K_DIAG_LOAD_FAILED,own);
        }
        {   const char *what=parser_decls_limit_hit();
            if(what)return loading_limit(t,e,own,what);   }
        return loading_failure(t,e,K_DIAG_PARSE_FAILED,own);
    }
    if(!loading_exports(t,e))return loading_limit(t,e,own,"the arena has no room for this module's exported symbols: import fewer modules, or raise CGEN_ARENA_CAPACITY and rebuild the cgen");
    {   size_t n=ast_decl_slots(&e->ast);
        size_t *slots=CGEN_NEW(t->arena,size_t,n);
        if(!slots)return loading_limit(t,e,own,"the arena has no room for this module's declaration index: import fewer modules, or raise CGEN_ARENA_CAPACITY and rebuild the cgen");
        ast_index_decls(&e->ast,slots,n);   }


    size_t instances_cap;
    KInstanceUse *instances=cgen_tail_reserve(t->arena,sizeof(KInstanceUse),_Alignof(KInstanceUse),count+1,&instances_cap);
    e->ast.instances=keel_buffer_KInstanceUse_from(instances,instances_cap);
    bool collected=instances&&instances_collect(&e->ast,t->diag);
    if(collected){
        cgen_tail_commit(t->arena,instances,sizeof(KInstanceUse),e->ast.instances.len,"KInstanceUse");
        e->ast.instances.cap=e->ast.instances.len;
    }
    if(!collected)
        return loading_limit(t,e,own,"the arena has no room for this module's instance table: import fewer modules, or raise CGEN_ARENA_CAPACITY and rebuild the cgen");


    size_t text=count*CGEN_ISLAND_TEXT_PER_TOKEN+CGEN_ISLAND_TEXT_BASE;
    e->ast.islands=keel_buffer_KIsland_from(CGEN_NEW(t->arena,KIsland,count+1),count+1);
    e->ast.island_text=(keel_buffer_char){.ptr=CGEN_NEW(t->arena,char,text),.len=0,.cap=text};

    e->ast.traversals=keel_buffer_KTraversal_from(CGEN_NEW(t->arena,KTraversal,count/6+1),count/6+1);
    e->ast.closure_text=(keel_buffer_char){.ptr=CGEN_NEW(t->arena,char,CGEN_CLOSURE_TEXT),.len=0,.cap=CGEN_CLOSURE_TEXT};
    e->ast.closure=keel_buffer_KClosure_from(CGEN_NEW(t->arena,KClosure,CGEN_CLOSURE_MAX),CGEN_CLOSURE_MAX);
    e->ast.unavailable=keel_buffer_KUnavailable_from(CGEN_NEW(t->arena,KUnavailable,CGEN_UNAVAILABLE_MAX),CGEN_UNAVAILABLE_MAX);
    if(!e->ast.islands.ptr||!e->ast.island_text.ptr||!e->ast.traversals.ptr||!e->ast.closure_text.ptr||!e->ast.closure.ptr||!e->ast.unavailable.ptr||!parser_islands_collect(&e->ast,t->diag,t->for_generation))
        return loading_limit(t,e,own,"the arena has no room for this module's island and closure tables: import fewer modules, or raise CGEN_ARENA_CAPACITY and rebuild the cgen");
    e->module.ast=&e->ast;e->state=CGEN_DONE;*out=&e->module;
    return K_LOAD_OK;
}
KLoadResult loading_load(void *v, keel_slice_char name, KModule **out) {
    loading_CgenTool *t=v;*out=NULL;
    char canonical[4096];
    size_t length=names_normalize(name,(keel_slice_char){sizeof canonical,canonical});
    if(length==SIZE_MAX){diag_emit(t->diag,K_DIAG_LOAD_FAILED,name,(KDiagArgs){{name}});return K_LOAD_ERROR;}
    name=(keel_slice_char){length,canonical};
    loading_CgenModuleEntry *e=loading_find(t,name);
    KLoadResult result;
    if(e) {
        if(e->state==CGEN_PENDING)return K_LOAD_CYCLE;
        if(e->state==CGEN_FAILED)return K_LOAD_ERROR;
        *out=&e->module;result=K_LOAD_ALREADY;
    } else {
        char path[4096];struct stat st;bool found=false;
        for(int i=0;i<t->root_count;i++)
            if(paths_module_path(name.ptr,name.len,t->roots[i],path,sizeof path)&&
               stat(path,&st)==0&&S_ISREG(st.st_mode)){found=true;break;}
        if(!found)return K_LOAD_NOT_FOUND;
        result=loading_load_file(t,name,path,(long long)st.st_mtime,out,NULL);
    }
    if(*out&&t->active&&(*out)->closure_mtime>t->active->module.closure_mtime)
        t->active->module.closure_mtime=(*out)->closure_mtime;
    return result;
}
KLoadResult loading_load_path(void *v,const char *path,const char *name,KModule **out) {
    struct stat st;*out=NULL;
    ((loading_CgenTool *)v)->entry=path;
    if(stat(path,&st)!=0) return K_LOAD_NOT_FOUND;
    return loading_load_file(v,diag_text(name),path,(long long)st.st_mtime,out,NULL);
}
KLoadResult loading_load_text(void *v,const char *label,const char *name,keel_slice_char text,KModule **out) {
    *out=NULL;
    ((loading_CgenTool *)v)->entry=label;
    return loading_load_file(v,diag_text(name),label,0,out,&text);
}
void loading_init(void *v,keel_arena *arena,const char *const *roots,int n,KDiagnosticSink *diag,KLoader *out) {
    loading_CgenTool *t=v;memset(t,0,sizeof *t);t->arena=arena;t->root_count=0;
    t->diag=diag;*out=(KLoader){loading_load,t};
    if(n<0 || n>CGEN_SEARCH_ROOTS_CAP) {
        fprintf(stderr,"cgen: error: search roots exceed configured limit %d; adjust CGEN_CLI_ROOTS_CAP [implementation-limit]\n",CGEN_SEARCH_ROOTS_CAP);
        diag_emit(diag,K_DIAG_CAPACITY,diag_text(""),(KDiagArgs){{diag_text("more than 128 search roots (`-I` and the current directory): the cgen holds 128; adjust CGEN_CLI_ROOTS_CAP and rebuild the cgen")}});
        return;
    }
    t->root_count=n;
    for(int i=0;i<t->root_count;i++)t->roots[i]=roots[i];
}
void loading_for_generation(void *v) { ((loading_CgenTool *)v)->for_generation = true; }
size_t loading_size(void){return sizeof(loading_CgenTool);}
void loading_destroy(void *v) {
    loading_CgenTool *t=v;

    t->mods=NULL;
}
void loading_diagnostics(void *v,const KDiagnosticSink *sink) {
    loading_CgenTool *t=v;
    for(size_t i=0;i<sink->len;i++) {
        KDiagnostic item=sink->items[i];loading_CgenModuleEntry *owner=NULL;
        for(loading_CgenModuleEntry *e=t->mods;e;e=e->next) {
            uintptr_t p=(uintptr_t)item.at.ptr,b=(uintptr_t)e->ast.source.ptr;
            if(b&&p>=b&&p<=b+e->ast.source.len){owner=e;break;}
        }

        if(item.severity==K_INFO&&owner&&t->entry&&strcmp(str_cstr(owner->path),t->entry)!=0)continue;
        KDiagnosticSink one={.items=&item,.len=1};
        if(owner)report_show(str_cstr(owner->path),owner->ast.source,&one);
        else {item.at=diag_text("");report_show("cgen",item.at,&one);}
    }
}
