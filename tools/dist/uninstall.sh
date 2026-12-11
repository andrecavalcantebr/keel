#!/bin/sh
# FILE: uninstall.sh
# DESC: Removes the symlink that install.sh created
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Nov, 2026
# LICENSE: GPL v3
# Removes the symlink that install.sh created, and only that: if $bin/cgen does not point
# to this tree, it is not touched.
#
#   ./uninstall.sh [directory]    (default: ~/.local/bin)
set -eu
here=$(cd "$(dirname "$0")" && pwd)
bin=${1:-$HOME/.local/bin}
if [ -L "$bin/cgen" ] && [ "$(readlink "$bin/cgen")" = "$here/bin/cgen" ]; then
    rm "$bin/cgen"
    echo "removido: $bin/cgen"
else
    echo "uninstall.sh: $bin/cgen não é um link para $here/bin/cgen; nada a fazer" >&2
fi
