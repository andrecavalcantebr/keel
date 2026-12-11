/*
   FILE: stop_parse.k
   DESC: --stop-after=parse: prints the parse dump
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module stop_parse;
import loading;
import output;
import paths;
import_c <stdio.h>;
import_c <stdlib.h>;
import_c <string.h>;
import_c <unistd.h>;
import_c "tool/tool_types.h";
import_c "tool/cli_limits.h";

priv bool absolute(const char *path,char *out,size_t cap) {
    if(path[0]=='/')return paths.normalize(path,out,cap);
    char cwd[4096],joined[8192];
    if(!getcwd(cwd,sizeof cwd))return false;
    int n=snprintf(joined,sizeof joined,"%s/%s",cwd,path);
    return n>=0&&(size_t)n<sizeof joined&&paths.normalize(joined,out,cap);
}

/* `out` is the file of `-o`, or NULL for stdout (cgen-tool-spec §4.2) */
pub int run(keel_arena *arena,const char *path,const char *const *roots,int n,const char *base,const char *out) {
    if (n < 0 || n > CGEN_CLI_ROOTS_CAP) {
        fprintf(stderr,"cgen: error: search roots exceed configured limit %d; adjust CGEN_CLI_ROOTS_CAP [implementation-limit]\n", CGEN_CLI_ROOTS_CAP);
        return 2;
    }
    char source[8192],normalized[8192],name[8192];
    if(!absolute(path,source,sizeof source))return 2;
    bool found=false;
    for(int i=0;i<n;i++)
        if(absolute(roots[i],normalized,sizeof normalized)&&
           paths.module_name_of(source,normalized,name,sizeof name)){found=true;break;}
    /* Still lex the input first, so a lexical error keeps its diagnostic. */
    if(!found)name[0]='\0';
    const char *search[CGEN_SEARCH_ROOTS_CAP];
    for(int i=0;i<n;i++)search[i]=roots[i];
    search[n++]=base;
    KDiagnostic items[4096];KDiagnosticSink sink;diag_init(&sink,items,4096);
    void *tool=cgen_alloc(arena,1,loading.size(),_Alignof(max_align_t),true,"loader");if(!tool)return 2;
    KLoader loader;loading.init(tool,arena,search,n,&sink,&loader);
    KModule *mod=NULL;
    KLoadResult result=loading.load_path(tool,path,name,&mod);
    loading.diagnostics(tool,&sink);
    int rc=1;
    if(result==K_LOAD_NOT_FOUND){fprintf(stderr,"cgen: error: cannot read source '%s' [source-not-found]\n",path);rc=2;}
    if(result==K_LOAD_ERROR&&diag_count(&sink,K_ERROR)==0)rc=2;   /* the read said why (loading.k, Q3) */
    if(result==K_LOAD_OK&&mod&&diag_count(&sink,K_ERROR)==0) {
        size_t need=parser_dump_tree(mod->ast,path,(keel_slice_char){0});
        char *dump=cgen_alloc(arena,need?need:1,1,1,false,"AST dump");
        if(dump){parser_dump_tree(mod->ast,path,(keel_slice_char){need,dump});
            rc=output.write(out,dump,need);}
        else rc=2;
    }
    loading.destroy(tool);return rc;
}
