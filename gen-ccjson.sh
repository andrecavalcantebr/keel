#!/usr/bin/env sh
# FILE: gen-ccjson.sh
# DESC: Emits the compilation databases that clangd (Zed, VSCode, vim) reads to
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Sep, 2026
# LICENSE: GPL v3
# Emits the compilation databases that clangd (Zed, VSCode, vim) reads to
# resolve the `#include`s and, through them, the types.
#
# The repository has SEVERAL header trees with the SAME names and different
# contents — `gen-k/engine/keel/keel_buffer_char.type.h` is not the one in
# `golden/c23/keel/`. A global `-I` would pick one of them for everyone and
# silently give wrong definitions. So each tree has its own database, and
# clangd finds the right one walking up from the open file:
#
#   ./compile_commands.json          tools/cgen/, with what it generates in gen-k/
#   golden/compile_commands.json     the suite, in both profiles
#
# The `-I`s are RELATIVE to each entry's "directory" field, which is the
# repository root. Only that one is absolute; moving the repo means rerunning
# this script.
#
# Headers get entries of their own. Without that, clangd guesses a `.h`'s
# flags from the "most similar" `.c`, and in a project that is nearly all
# headers the guess is wrong.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$root"

STD=c2x
sep=""

entry() {  # $1 = relative file, $2... = flags
  file=$1; shift
  printf '%s  {"directory":"%s","file":"%s","command":"cc -std=%s %s -c %s"}\n' \
         "$sep" "$root" "$file" "$STD" "$*" "$file"
  sep=","
}

{
  printf '[\n'

  # the cgen: its own sources, and what the stage 0 generated in gen-k/ from
  # its modules in keel and from the base. No -maxdepth: the sources live in
  # src/tool/ and src/engine/ (cgen design 3.1, D8), and emit/ is one level
  # further down.
  kgen="-I tools/cgen/src -I tools/cgen/gen-k -I tools/cgen/gen-k/engine -I tools/cgen/gen-k/tool"
  for c in $(find tools/cgen/src tools/cgen/gen-k \( -name '*.c' -o -name '*.h' \) 2>/dev/null | sort); do
    entry "$c" "-D_POSIX_C_SOURCE=200809L $kgen"
  done

  printf ']\n'
} > compile_commands.json

echo "compile_commands.json: $(grep -c '"file"' compile_commands.json) entries"
[ -x golden/gen-ccjson.sh ] && ./golden/gen-ccjson.sh
