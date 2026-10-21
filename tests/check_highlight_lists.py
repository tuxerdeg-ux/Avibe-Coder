#!/usr/bin/env python3
"""Prueft, dass alle Schluesselwortlisten im Tokenizer aufsteigend sortiert sind
(der Tokenizer sucht binaer: eine falsch einsortierte Zeile wird nie gefunden).

    python3 tests/check_highlight_lists.py
"""
import re
import sys

path = "library/src/avibe_highlight.c"
text = open(path, encoding="latin-1").read()
bad = 0
for m in re.finditer(r'static const char \*const (\w+)\[\] =\n\{\n(.*?)\n\};', text, re.S):
    items = re.findall(r'"([^"]*)"', m.group(2))
    if items != sorted(items):
        print("NICHT SORTIERT:", m.group(1))
        bad += 1
    elif len(items) != len(set(items)):
        print("DOPPELTE EINTRAEGE:", m.group(1))
        bad += 1
    else:
        print("ok", m.group(1), len(items))
sys.exit(1 if bad else 0)
