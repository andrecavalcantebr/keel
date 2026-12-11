#!/usr/bin/env sh
# FILE: docs.sh
# DESC: Marked code blocks of the documents are literal excerpts of golden/ files
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Oct, 2026
# LICENSE: GPL v3
# Marked code blocks of the documents are literal excerpts of golden/ files
# (see test/docs.py), and the version in keel-manual.md is compared with the cgen. Runs from any directory.
cd "$(dirname "$0")/.." || exit 2
exec python3 -I test/docs.py README.md keel-llm-context.md
