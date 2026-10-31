#!/usr/bin/env python3
"""Prueft catalogs/avibe.cd gegen alle catalogs/*.ct:
 - jeder Text hat eine Uebersetzung, keine unbekannten Namen
 - die printf-Platzhalter (%s, %lu, ...) stimmen in Anzahl und Reihenfolge ueberein
 - das erzeugte avibe.catalog ist ein gueltiges IFF (FORM CTLG) mit allen Texten
   python3 tests/catalog_check.py"""
import glob, re, struct, sys
sys.path.insert(0, 'tools')
import catalog

bad = 0
def fail(msg):
    global bad
    bad += 1
    print('FEHLER:', msg)

msgs = catalog.read_cd(catalog.CD)
names = {m[0] for m in msgs}
PH = re.compile(r'%(?:%|[-+#0-9.*]*l?[a-zA-Z])')
def placeholders(t):
    return [p for p in PH.findall(catalog.unescape(t)) if p != '%%']

for ct in sorted(glob.glob('catalogs/*.ct')):
    lang, version, tr, alias = catalog.read_ct(ct)
    for name, num, en in msgs:
        if name not in tr:
            fail(f'{ct}: {name} fehlt'); continue
        if placeholders(en) != placeholders(tr[name]):
            fail(f'{ct}: {name}: Platzhalter {placeholders(en)} != {placeholders(tr[name])}')
        if catalog.unescape(en).count('\n') != catalog.unescape(tr[name]).count('\n') and False:
            pass
    for k in tr:
        if k not in names:
            fail(f'{ct}: unbekannter Name {k}')
    data = open(f'dist/Catalogs/{(alias or [lang])[0]}/avibe.catalog', 'rb').read()
    if data[:4] != b'FORM' or data[8:12] != b'CTLG' or struct.unpack('>I', data[4:8])[0] != len(data) - 8:
        fail(f'{lang}: kein gueltiges FORM CTLG')
    if data.count(b'STRS') < 1:
        fail(f'{lang}: STRS fehlt')
    # STRS auslesen
    i = data.index(b'STRS'); size = struct.unpack('>I', data[i + 4:i + 8])[0]
    p, end, count = i + 8, i + 8 + size, 0
    while p < end:
        num, ln = struct.unpack('>II', data[p:p + 8]); p += 8 + ((ln + 3) & ~3); count += 1
    if count != len(msgs):
        fail(f'{lang}: {count} statt {len(msgs)} Eintraege')
    # IFF-Aufbau: Chunks mit gerader Auffuellung, Reihenfolge FVER LANG CSET STRS
    q, tags = 12, []
    while q < len(data):
        tag = data[q:q + 4]; n = struct.unpack('>I', data[q + 4:q + 8])[0]
        tags.append(tag); q += 8 + ((n + 1) & ~1)
    if tags != [b'FVER', b'LANG', b'CSET', b'STRS'] or q != len(data):
        fail(f'{lang}: IFF-Aufbau falsch {tags} Ende {q}/{len(data)}')
    print(f'{ct}: {len(msgs)} Texte geprueft')
print('Alle Pruefungen bestanden.' if not bad else f'{bad} Fehler')
sys.exit(1 if bad else 0)
