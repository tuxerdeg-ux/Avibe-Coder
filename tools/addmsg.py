#!/usr/bin/env python3
"""Haengt neue Texte an catalogs/avibe.cd und catalogs/deutsch.ct an.
Aufruf: python3 tools/addmsg.py NAME "Englisch" "Deutsch" [NAME ...]
Die Nummer ist die naechste freie hinter der groessten vorhandenen."""
import re, sys
cd = open('catalogs/avibe.cd', encoding='utf-8').read()
ct = open('catalogs/deutsch.ct', encoding='utf-8').read()
nr = max(int(m) for m in re.findall(r'^MSG_\w+ \((\d+)//\)', cd, re.M))
a = sys.argv[1:]
for i in range(0, len(a), 3):
    name, en, de = a[i:i+3]
    if re.search(r'^%s \(' % name, cd, re.M):
        sys.exit('vorhanden: ' + name)
    nr += 1
    cd += f'{name} ({nr}//)\n{en}\n;\n'
    ct += f';\n{name}\n{de}\n; {en}\n'
open('catalogs/avibe.cd', 'w', encoding='utf-8').write(cd)
open('catalogs/deutsch.ct', 'w', encoding='utf-8').write(ct)
