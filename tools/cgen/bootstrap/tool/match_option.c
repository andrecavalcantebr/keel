/* match_option.c — generated from match_option.k by cgen, C11 profile. */
#include "match_option.h"
#line 1 "match_option.k"












bool match_option_named(const char *arg, const char *name, bool *has_value, const char **value) {

    if (strncmp(arg, "--", 2) != 0) {
        return false;
    }



    size_t name_len = strlen(name);
    if (strncmp(arg + 2, name, name_len) != 0) {
        return false;
    }


    if (arg[2 + name_len] == '\0') {
        *has_value = false;
        *value = NULL;
        return true;
    }


    if (arg[2 + name_len] == '=') {
        *has_value = true;
        *value = arg + 2 + name_len + 1;
        return true;
    }
    

    return false;
}
