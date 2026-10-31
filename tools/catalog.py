#!/usr/bin/env python3
"""Erzeugt aus catalogs/avibe.cd (Englisch, eingebaut) und catalogs/<sprache>.ct
 - inc/avibe_msg.h      (Nachrichten-IDs)
 - src/avibe_msg.c      (eingebaute englische Texte)
 - dist/Catalogs/<sprache>/avibe.catalog   (IFF CTLG fuer locale.library)

Die Formate von .cd/.ct entsprechen denen von FlexCat; statt dieses Werkzeugs
geht auch: FlexCat catalogs/avibe.cd catalogs/deutsch.ct CATALOG <Ziel>.

Aufruf (im Projektordner):  python3 tools/catalog.py
"""
import os, re, struct, sys, glob

HEADER = 'inc/avibe_msg.h'
TABLE = 'src/avibe_msg.c'
CD = 'catalogs/avibe.cd'


def unescape(s):
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == '\\' and i + 1 < len(s):
            n = s[i + 1]
            m = {'n': '\n', 't': '\t', '\\': '\\', '"': '"', 'r': '\r', 'e': '\x1b', 'b': '\b'}
            if n in m:
                out.append(m[n]); i += 2; continue
            if n == '3' and s[i:i + 3] == '\\33':
                out.append('\x1b'); i += 3; continue
            if n == 'x' and re.match(r'[0-9a-fA-F]{2}', s[i + 2:i + 4]):
                out.append(chr(int(s[i + 2:i + 4], 16))); i += 4; continue
        out.append(c); i += 1
    return ''.join(out)


def read_cd(path):
    msgs = []  # (name, id, text roh)
    lines = open(path, encoding='utf-8').read().split('\n')
    i = 0
    while i < len(lines):
        l = lines[i]
        m = re.match(r'^(\w+)\s*\((\d+)//[^)]*\)\s*$', l)
        if m:
            text = lines[i + 1]
            msgs.append((m.group(1), int(m.group(2)), text))
            i += 2
            continue
        i += 1
    return msgs


def read_ct(path):
    lang, version, tr, alias = None, None, {}, []
    lines = open(path, encoding='utf-8').read().split('\n')
    i = 0
    while i < len(lines):
        l = lines[i]
        if l.startswith('## language'):
            lang = l.split(None, 2)[2].strip()
        elif l.startswith('## dir'):
            alias.append(l.split(None, 2)[2].strip())
        elif l.startswith('## version'):
            version = l[len('## version'):].strip()
        elif re.match(r'^\w+$', l) and i + 1 < len(lines) and not l.startswith(';'):
            tr[l] = lines[i + 1]
            i += 1
        i += 1
    return lang, version, tr, alias


def c_quote(s):
    return '"' + (s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n')
                  .replace('\t', '\\t').replace('\r', '\\r').replace('\x1b', '\\033')) + '"'


def write_header(msgs):
    with open(HEADER, 'w', encoding='utf-8') as f:
        f.write('/* AUTOMATISCH ERZEUGT von tools/catalog.py aus catalogs/avibe.cd - nicht von Hand aendern. */\n')
        f.write('#ifndef AVIBE_MSG_H\n#define AVIBE_MSG_H\n\n')
        for name, num, _ in msgs:
            f.write(f'#define {name} {num}\n')
        f.write(f'\n#define AVIBE_MSG_COUNT {len(msgs)}\n\n#endif /* AVIBE_MSG_H */\n')


def write_table(msgs):
    with open(TABLE, 'w', encoding='utf-8') as f:
        f.write('/* AUTOMATISCH ERZEUGT von tools/catalog.py aus catalogs/avibe.cd - nicht von Hand aendern. */\n')
        f.write('#include <exec/types.h>\n#include "avibe_msg.h"\n#include "avibe_locale.h"\n\n')
        f.write('const struct AvibeMsgEntry AvibeMsgTable[AVIBE_MSG_COUNT] =\n{\n')
        for name, num, text in msgs:
            f.write(f'    {{ {name}, {c_quote(unescape(text))} }},\n')
        f.write('};\n')


def pad2(n):
    return (n + 1) & ~1   # IFF-Chunks: auf gerade Laenge


def pad4(n):  # Eintraege innerhalb von STRS
    return (n + 3) & ~3


def write_catalog(msgs, lang, version, tr, path):
    body = b''
    ver = (version or '$VER: avibe.catalog 1.0 (1.1.2026)').encode('latin-1') + b'\0'
    body += b'FVER' + struct.pack('>I', len(ver)) + ver + b'\0' * (pad2(len(ver)) - len(ver))
    lg = lang.encode('latin-1') + b'\0'
    body += b'LANG' + struct.pack('>I', len(lg)) + lg + b'\0' * (pad2(len(lg)) - len(lg))
    cs = struct.pack('>8I', 0, 0, 0, 0, 0, 0, 0, 0)
    body += b'CSET' + struct.pack('>I', len(cs)) + cs
    strs = b''
    missing = []
    for name, num, text in sorted(msgs, key=lambda m: m[1]):
        t = tr.get(name)
        if t is None:
            missing.append(name)
            continue
        data = unescape(t).encode('latin-1') + b'\0'
        strs += struct.pack('>II', num, len(data)) + data + b'\0' * (pad4(len(data)) - len(data))
    body += b'STRS' + struct.pack('>I', len(strs)) + strs
    data = b'CTLG' + body
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'FORM' + struct.pack('>I', len(data)) + data)
    return missing


def main():
    msgs = read_cd(CD)
    names = [m[0] for m in msgs]
    nums = [m[1] for m in msgs]
    if len(set(names)) != len(names) or len(set(nums)) != len(nums):
        sys.exit('Doppelte Namen oder Nummern in ' + CD)
    write_header(msgs)
    write_table(msgs)
    for ct in sorted(glob.glob('catalogs/*.ct')):
        lang, version, tr, alias = read_ct(ct)
        if not lang:
            sys.exit('Keine "## language" in ' + ct)
        # LANG-Chunk = Sprachname in der Datei (z. B. deutsch); Ordner = Systemname
        # der Sprache (z. B. german), mehrere Ordner mit '## dir <name>' moeglich.
        dirs = alias or [lang]
        target = f'dist/Catalogs/{dirs[0]}/avibe.catalog'
        for d in dirs:
            missing = write_catalog(msgs, lang, version, tr, f'dist/Catalogs/{d}/avibe.catalog')
        extra = [k for k in tr if k not in set(names)]
        print(f'{target}: {len(msgs) - len(missing)} von {len(msgs)} Texten'
              + (f', fehlen: {len(missing)}' if missing else '')
              + (f', unbekannt: {extra[:5]}' if extra else ''))
    print(f'{len(msgs)} Nachrichten.')


if __name__ == '__main__':
    main()
