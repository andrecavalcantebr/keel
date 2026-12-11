#ifndef CGEN_TOOL_H
#define CGEN_TOOL_H
#include "engine/ast.h"
#include "tool/memory.h"
#include "args.h"
void cgen_loader_init(void *, keel_arena *, const char *const *, int, KDiagnosticSink *, KLoader *);
void cgen_loader_for_generation(void *);
size_t cgen_loader_size(void);
void cgen_loader_destroy(void *);
KLoadResult cgen_load(void *, keel_slice_char, KModule **);
KLoadResult cgen_load_path(void *, const char *, const char *, KModule **);
/* a module whose source is `text` (the --instance invocation, cgen design §2.8);
   `label` names it in diagnostics */
KLoadResult cgen_load_text(void *, const char *label, const char *name, keel_slice_char text, KModule **);
void cgen_loader_report(void *, const KDiagnosticSink *);
bool cgen_path_normalize(const char *, char *, size_t);
bool cgen_module_name_of(const char *, const char *, char *, size_t);
bool cgen_module_path(const char *, size_t, const char *, char *, size_t);
/* the translation units a phase hands to the C compiler (cgen-tool-spec §4.3, §4.7) */
#define CGEN_SOURCES_CAP 1024
typedef struct {
    char unit[8192], entry[8192];
    const char *sources[CGEN_SOURCES_CAP];   /* every .k the module reaches by import, the base's too (§4.5) */
    size_t source_count;
} CgenUnits;
size_t cgen_loader_sources(void *, const char **, size_t cap);   /* the count, which may exceed cap */
int cgen_record_sources(void *tool, CgenUnits *units);          /* 0, or 2 after reporting implementation-limit */

/* `--instance`: the use on the command line, as the source of the synthetic module that places it
   (instance_use.c; the loader is the caller's to destroy) */
#define CGEN_USE_CAP 4096
typedef struct {
    char text[3 * CGEN_USE_CAP];
    size_t len;
    KModule *family;           /* a generic without a modifier, named whole (backend §5.2), else NULL */
    keel_slice_char proto_fn;  /* a function over a protocol (backend §5.19), else empty */
} CgenInstanceUse;
int cgen_instance_use_parse(void *tool, KDiagnosticSink *sink, const char *use, CgenInstanceUse *out);

/* the pieces of the tool (one .c each), declared once here: a `static`-less function with no
   prototype in scope is how a signature drifts between its definition and its callers */
bool cgen_read_source(keel_arena *, const char *, keel_buffer_char *);
void cgen_report(const char *path, keel_slice_char source, const KDiagnosticSink *sink);
int cgen_write_output(const char *path, const char *data, size_t n);
void cgen_output_force(bool on);
char *cgen_resolve_base_dir(keel_arena *, const char *explicit_base_dir);
int cgen_stop_after_lex(keel_arena *, const char *path, const char *out);
int cgen_stop_after_parse(keel_arena *, const char *path,const char *const *roots,int n,const char *base,const char *out);
int cgen_stop_after_instance(keel_arena *, const char *use, const char *const *roots, int n, const char *base, const char *dest_dir, const char *profile, const char *const *pass, int pass_n, bool line_on, const char *lowering, CgenUnits *units);
int cgen_gen_depfile(const char *const *pass, int pass_n, const CgenUnits *units);
int cgen_run_cc(const char *cc, const char *const *pass, int pass_n, const char *dest, bool checks_off, const CgenUnits *units);
int cgen_stop_after_gen(keel_arena *, const char *path, const char *const *roots, int n, const char *base, const char *dest_dir, const char *profile, const char *const *pass, int pass_n, bool line_on, const char *main_module, const char *lowering, CgenUnits *units);
#endif
