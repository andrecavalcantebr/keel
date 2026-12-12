#!/bin/sh
# FILE: install.sh
# DESC: Installs the cgen as a symlink in a directory of the PATH
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Nov, 2026
# LICENSE: GPL v3
# Installs the cgen: a symlink from bin/cgen into a directory of the PATH. Nothing is copied
# nor written outside the prefix; the base is found from the real executable
# (<executable>/../lib/base), so moving this tree breaks nothing.
#
#   ./install.sh                 symlink in ~/.local/bin
#   ./install.sh /usr/local/bin  symlink in the given directory
set -eu
here=$(cd "$(dirname "$0")" && pwd)
bin=${1:-$HOME/.local/bin}
[ -x "$here/bin/cgen" ] || { echo "install.sh: $here/bin/cgen does not exist" >&2; exit 1; }
mkdir -p "$bin"
ln -sf "$here/bin/cgen" "$bin/cgen"
echo "cgen instalado: $bin/cgen -> $here/bin/cgen"
case ":$PATH:" in *":$bin:"*) ;; *) echo "warning: $bin is not in the PATH" ;; esac
