#ifndef CGEN_ARGS_H
#define CGEN_ARGS_H
/* The predicates of the command line that need nothing of the tool: match_option.k and roots.k are
   compiled alone by their unit tests, so their prototypes live here and not in tool.h. */
#include <stdbool.h>
bool match_option_named(const char *arg, const char *name, bool *has_value, const char **value);
bool roots_source_under_root(const char *source, const char *root);
bool roots_source_in_several(const char *source, const char *const *roots, int root_count);
#endif
