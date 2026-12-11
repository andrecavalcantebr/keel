/* emit/emit_instances.h — generated from emit/instances.k by cgen, C11 profile. */
#ifndef EMIT_EMIT_INSTANCES_H
#define EMIT_EMIT_INSTANCES_H

#include "emit/emit_instances.type.h"

#line 70 "emit/instances.k"
keel_slice_char emit_instances_unqualified(keel_slice_char s);
#line 77 "emit/instances.k"
bool emit_instances_binder_arg(const Emit *e, KToken t, keel_slice_char *arg);
#line 120 "emit/instances.k"
bool emit_instances_rank_suffix(const Emit *e, const KAstNode *fn, keel_slice_char *value);
#line 152 "emit/instances.k"
bool emit_instances_verb_on_modifier(const Emit *e, const KAstNode *fn);
#line 189 "emit/instances.k"
bool emit_instances_is_unit_typedef(const Emit *e, const KAstNode *d);
#line 193 "emit/instances.k"
size_t emit_instances_unit_symbol(const KAst *user, const KClosure *c, char *buf, size_t cap);
#line 216 "emit/instances.k"
keel_slice_char emit_instances_closure_file_symbol(const KAst *user, const KClosure *c, char *buf, size_t cap);
#line 525 "emit/instances.k"
int emit_instances_binder_use(const Emit *e, size_t k);
#line 691 "emit/instances.k"
bool emit_instances_instance_of(const KAst *ast, const KClosure *c, KEmitInstance *inst);
#line 735 "emit/instances.k"
bool emit_instances_protocol_instance_of(const KClosure *c, const KModule *concrete_module,
                                 keel_slice_char concrete_symbol, keel_slice_char proto_fn,
                                 keel_slice_char proto_elem, KEmitInstance *out);
#line 763 "emit/instances.k"
bool emit_instances_places_instances(const KAst *ast);
#line 773 "emit/instances.k"
bool emit_instances_only_places(const KAst *ast);
#line 784 "emit/instances.k"
bool emit_instances_placed_supported(const KAst *ast);
#line 796 "emit/instances.k"
bool emit_instances_supported_placement(const KAst *ast);
#line 802 "emit/instances.k"
size_t emit_instances_placed_header(const KAst *ast, size_t i, char *path, size_t cap);
#line 814 "emit/instances.k"
void emit_instances_placement_c(Emit *e);
#line 829 "emit/instances.k"
void emit_instances_placement_bodies(Emit *e);
#line 859 "emit/instances.k"
size_t emit_instances_instance_file(const KAst *generic, const KEmitInstance *inst, keel_slice_char src_path,
                       KEmitFile which, KEmitOptions opt, keel_slice_char out);
#line 893 "emit/instances.k"
bool emit_instances_instance_redundant(const KAst *generic);
#line 901 "emit/instances.k"
bool emit_instances_generic_without_modifier(const KAst *generic, keel_slice_char *verb);
#line 914 "emit/instances.k"
bool emit_instances_module_is_generic(const KAst *ast);
#line 916 "emit/instances.k"
bool emit_instances_protocol_function(const KAst *ast, keel_slice_char name);

#endif /* EMIT_EMIT_INSTANCES_H */
