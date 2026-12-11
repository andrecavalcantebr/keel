/* stop_gen.type.h — generated from stop_gen.k by cgen, C11 profile. */
#ifndef STOP_GEN_TYPE_H
#define STOP_GEN_TYPE_H

#include "keel.type.h"

#line 13 "stop_gen.k"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>
#include "tool/tool_types.h"
#include "tool/cli_limits.h"
#include "engine/emit/emit.h"
#include "engine/emit/emit_mangle.h"
#include "engine/islands.h"
#include "engine/names.h"
#line 141 "stop_gen.k"
#define WRITTEN_CAP 1024
typedef struct stop_gen_Written {
    const KModule *seen[WRITTEN_CAP];
    size_t n;
} stop_gen_Written;

#endif /* STOP_GEN_TYPE_H */
