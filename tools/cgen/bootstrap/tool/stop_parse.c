/* stop_parse.c — generated from stop_parse.k by cgen, C11 profile. */
#include "stop_parse.h"
#include "loading.h"
#include "output.h"
#include "paths.h"
#line 1 "stop_parse.k"


















static bool stop_parse_absolute(const char *path,char *out,size_t cap) {
    if(path[0]=='/')return paths_normalize(path,out,cap);
    char cwd[4096],joined[8192];
    if(!getcwd(cwd,sizeof cwd))return false;
    int n=snprintf(joined,sizeof joined,"%s/%s",cwd,path);
    return n>=0&&(size_t)n<sizeof joined&&paths_normalize(joined,out,cap);
}


int stop_parse_run(keel_arena *arena,const char *path,const char *const *roots,int n,const char *base,const char *out) {
    if (n < 0 || n > CGEN_CLI_ROOTS_CAP) {
        fprintf(stderr,"cgen: error: search roots exceed configured limit %d; adjust CGEN_CLI_ROOTS_CAP [implementation-limit]\n", CGEN_CLI_ROOTS_CAP);
        return 2;
    }
    char source[8192],normalized[8192],name[8192];
    if(!stop_parse_absolute(path,source,sizeof source))return 2;
    bool found=false;
    for(int i=0;i<n;i++)
        if(stop_parse_absolute(roots[i],normalized,sizeof normalized)&&
           paths_module_name_of(source,normalized,name,sizeof name)){found=true;break;}

    if(!found)name[0]='\0';
    const char *search[CGEN_SEARCH_ROOTS_CAP];
    for(int i=0;i<n;i++)search[i]=roots[i];
    search[n++]=base;
    KDiagnostic items[4096];KDiagnosticSink sink;diag_init(&sink,items,4096);
    void *tool=cgen_alloc(arena,1,loading_size(),_Alignof(max_align_t),true,"loader");if(!tool)return 2;
    KLoader loader;loading_init(tool,arena,search,n,&sink,&loader);
    KModule *mod=NULL;
    KLoadResult result=loading_load_path(tool,path,name,&mod);
    loading_diagnostics(tool,&sink);
    int rc=1;
    if(result==K_LOAD_NOT_FOUND){fprintf(stderr,"cgen: error: cannot read source '%s' [source-not-found]\n",path);rc=2;}
    if(result==K_LOAD_ERROR&&diag_count(&sink,K_ERROR)==0)rc=2;
    if(result==K_LOAD_OK&&mod&&diag_count(&sink,K_ERROR)==0) {
        size_t need=parser_dump_tree(mod->ast,path,(keel_slice_char){0});
        char *dump=cgen_alloc(arena,need?need:1,1,1,false,"AST dump");
        if(dump){parser_dump_tree(mod->ast,path,(keel_slice_char){need,dump});
            rc=output_write(out,dump,need);}
        else rc=2;
    }
    loading_destroy(tool);return rc;
}
