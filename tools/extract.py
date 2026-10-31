#!/usr/bin/env python3
"""Sammelt moegliche UI-Texte aller src/*.c in tools/worksheet.tsv-Rohform."""
import re, sys, glob, json
sys.path.insert(0, 'tools')
from cstrings import literals

IDENT = re.compile(r'^[A-Za-z0-9_./:\-\\*#?%()|+=,;<>{}\[\]$"\'&@!~^ ]*$')

def is_candidate(t, ctx):
    raw = t
    if 'AVIBE_LOG(' in ctx or 'AvibeLogEvent(' in ctx:
        return False
    if not re.search(r'[A-Za-z]{2}', re.sub(r'%[-+ #0-9.l]*[a-zA-Z]', '', raw.replace('\\n',' '))):
        return False
    if re.fullmatch(r'[A-Za-z0-9_./:\-*#?()|]+', raw):
        if raw[0].islower() or '/' in raw or ':' in raw or '_' in raw:
            return False
        if re.fullmatch(r'[\w-]+\.[A-Za-z0-9]{1,8}', raw):
            return False
    return True

rows = []
for path in sorted(glob.glob('src/*.c')):
    src = open(path, encoding='latin-1').read()
    for s, e, t in literals(src):
        line = src.count('\n', 0, s) + 1
        ctx = src[src.rfind('\n', 0, s) + 1:src.find('\n', s)].strip()
        if is_candidate(t, ctx):
            rows.append({'file': path, 'line': line, 'de': t, 'ctx': ctx[:100]})
json.dump(rows, open('tools/worksheet.json', 'w'), ensure_ascii=False, indent=0)
from collections import Counter
c = Counter(r['file'] for r in rows)
for f, n in sorted(c.items(), key=lambda x: -x[1]): print(n, f)
print(len(rows), 'Kandidaten,', len(set(r['de'] for r in rows)), 'verschieden')
