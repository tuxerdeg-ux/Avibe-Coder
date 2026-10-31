#!/usr/bin/env python3
"""Zweiter Umbau-Durchgang: Beschriftungen der Form 'Wort:', die der erste Filter
ausgelassen hat. Haengt Texte an catalogs/avibe.cd / deutsch.ct an und ersetzt die Stellen."""
import re, sys, glob
sys.path.insert(0, 'tools')
from cstrings import literals
from i18n import slug, esc_cd
import umlaut

EXTRA = [
    ('Bereich:', 'Scope:'), ('Ordner:', 'Folder:'), ('Dateimuster:', 'File pattern:'),
    ('Tabbreite:', 'Tab width:'), ('Schriftart:', 'Font:'), ('Schriftgroesse:', 'Font size:'),
    ('Textfarbe:', 'Text color:'), ('Hintergrund:', 'Background:'), ('Auswahl:', 'Selection:'),
    ('Cursorbreite:', 'Cursor width:'), ('Projektordner:', 'Project folder:'),
    ('Projektname:', 'Project name:'), ('Make-Befehl:', 'Make command:'),
    ('Compiler:', 'Compiler:'), ('Standardoptionen:', 'Default options:'),
    ('Include-Ordner:', 'Include folders:'), ('Bibliotheksordner:', 'Library folders:'),
    ('Vorlage:', 'Template:'),
]

cd = open('catalogs/avibe.cd', encoding='utf-8').read()
used = set(re.findall(r'^(MSG_\w+) \(', cd, re.M))
num = max(int(n) for n in re.findall(r'\((\d+)//\)', cd))
ids = {}
with open('catalogs/avibe.cd', 'a', encoding='utf-8') as f, open('catalogs/deutsch.ct', 'a', encoding='utf-8') as g:
    for de, en in EXTRA:
        num += 1
        name = slug(en, used)
        ids[de] = name
        f.write(f'{name} ({num}//)\n{esc_cd(en)}\n;\n')
        g.write(f'{name}\n{esc_cd(umlaut.restore(de))}\n; {esc_cd(en)}\n;\n')

for path in sorted(glob.glob('src/*.c')):
    if path.endswith(('avibe_msg.c', 'avibe_locale.c')):
        continue
    src = open(path, encoding='latin-1').read()
    n = 0
    for s, e, t in sorted(literals(src), key=lambda x: -x[0]):
        if t in ids:
            src = src[:s] + f'MSG({ids[t]})' + src[e:]
            n += 1
    if n:
        if 'avibe_locale.h' not in src:
            incs = list(re.finditer(r'^#include .*$', src, re.M))
            at = incs[-1].end()
            src = src[:at] + '\n#include "avibe_locale.h"\n#include "avibe_msg.h"' + src[at:]
        open(path, 'w', encoding='latin-1', newline='').write(src)
        print(path, n)
