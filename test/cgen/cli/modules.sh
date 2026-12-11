#!/bin/sh
# FILE: modules.sh
# DESC: File-level checks of keel-spec 4.1 that need files on disk
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
# File-level checks of keel-spec 4.1 that need files on disk.
set -eu
python3 test/cgen/cli/modules.py
