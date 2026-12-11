#!/bin/sh
# FILE: diag.sh
# DESC: Failure cases: sources written to be refused, and the catalog's coverage
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
# Failure cases: sources written to be refused, and the catalog's coverage
# (diag-design §7, [G3]). Run from the repository root.
set -eu
python3 tools/cgen/gen-diags.py --check
python3 test/cgen/diag.py
