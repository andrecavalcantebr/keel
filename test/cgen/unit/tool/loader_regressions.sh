#!/bin/sh
# FILE: loader_regressions.sh
# DESC: Runs loader_regressions.py
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
set -eu
python3 test/cgen/unit/tool/loader_regressions.py
