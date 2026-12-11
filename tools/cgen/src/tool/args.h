#ifndef CGEN_ARGS_H
#define CGEN_ARGS_H
/* The predicates of the command line that need nothing of the tool: match_option.c and roots.c are
   compiled alone by their unit tests, so their prototypes live here and not in tool.h. */
#include <stdbool.h>
bool cgen_match_long_option(const char *arg, const char *name, bool *has_value, const char **value);
bool cgen_source_under_root(const char *source, const char *root);
bool cgen_source_in_multiple_roots(const char *source, const char *const *roots, int root_count);
#endif
