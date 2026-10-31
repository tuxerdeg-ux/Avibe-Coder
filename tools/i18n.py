#!/usr/bin/env python3
"""Einmaliges Umbau-Werkzeug: ersetzt UI-Zeichenketten in src/*.c durch MSG(MSG_...),
schreibt catalogs/avibe.cd und catalogs/deutsch.ct.
  python3 tools/i18n.py list    - eindeutige deutsche Texte (ohne Verweigerte) ausgeben
  python3 tools/i18n.py apply   - Umbau ausfuehren (braucht tools/en.py)
"""
import re, sys, glob, json, os
sys.path.insert(0, 'tools')
from cstrings import literals

NONUI_FILES = {'src/avibe_buildparse.c', 'src/avibe_runner.c', 'src/avibe_regex.c_NONE'}
# ganze Zeilen (Datei, Zeile), die nur Entwicklerlog sind oder nicht uebersetzt werden
DENY_LINES = {
    ('src/main.c', 139), ('src/main.c', 153), ('src/main.c', 173), ('src/main.c', 178),
    ('src/main.c', 179), ('src/main.c', 910),
}
DENY_RE = [
    r'^%?s?[a-z_]+=%', r'^[a-z_]+=%', r'^\\n[a-z]+=$', r'^[a-z]+=$',
    r'^%s\.(bak|info|font)$', r'^\.(bak|info|font|library)$',
    r'^-W', r'^src/%s', r'^inc/%s', r'^T:', r'^PIPE:', r'^Path$', r'^Execute ',
    r'^ ADD QUIET', r'^Avibe (%s|Build)', r'^%s/doc', r'^Makefile\.old',
    r'^ -', r'^# ', r'^all', r'^CC :=', r'^RM', r'^TARGET :=', r'^CFLAGS', r'^LDFLAGS',
    r'^SRC', r'^OBJ', r'^-include', r'^\.PHONY', r'^\$\(', r'^%%', r'^clean:',
    r'^/\*', r'^#ifndef', r'^@NAME@', r'^%s clean$', r'^\\\\33P', r'^\\33P', r'^#\?',
    r'^make: ', r'^ld returned', r'^fatal error', r'^undefined reference', r'^No such file',
    r'^command not found', r'^Unknown command', r'^ warning:',
]
# nur Vorlagen-Namen aus projectgen, nicht den erzeugten Dateiinhalt
KEEP_ONLY = {'src/avibe_projectgen.c': {12, 13, 14, 15, 16}}


def is_candidate(t, ctx, path, line):
    if (path, line) in DENY_LINES:
        return False
    if path in NONUI_FILES:
        return False
    if path in KEEP_ONLY and line not in KEEP_ONLY[path]:
        return False
    if 'AVIBE_LOG(' in ctx or 'AvibeLogEvent(' in ctx:
        return False
    for rx in DENY_RE:
        if re.search(rx, t):
            return False
    plain = re.sub(r'%[-+ #0-9.l*]*[a-zA-Z]', '', t.replace('\\n', ' '))
    if '|' in t and re.search(r'_[A-Za-z]', t):
        return True  # MUI-Knopfzeile
    if not re.search(r'[A-Za-z]{2}', plain):
        return False
    if re.fullmatch(r'[A-Za-z0-9_./:\-*#?()|]+', t):
        if t[0].islower() or '/' in t or ':' in t or '_' in t:
            return False
        if re.fullmatch(r'[\w-]+\.[A-Za-z0-9]{1,8}', t):
            return False
    return True


def brace_context(src, pos):
    """True, wenn pos innerhalb eines Funktionskoerpers (Code) liegt."""
    stack = []
    i, n = 0, pos
    while i < n:
        c = src[i]
        if src.startswith('/*', i):
            j = src.find('*/', i + 2); i = n if j < 0 else j + 2; continue
        if src.startswith('//', i):
            j = src.find('\n', i); i = n if j < 0 else j; continue
        if c == '"':
            j = i + 1
            while j < len(src) and src[j] != '"':
                j += 2 if src[j] == '\\' else 1
            i = j + 1; continue
        if c == "'":
            j = i + 1
            while j < len(src) and src[j] != "'":
                j += 2 if src[j] == '\\' else 1
            i = j + 1; continue
        if c == '{':
            k = i - 1
            while k >= 0 and src[k] in ' \t\r\n':
                k -= 1
            prev = src[k] if k >= 0 else ''
            if stack and stack[-1] == 'init':
                kind = 'init'
            elif prev in '=,{':
                kind = 'init'
            elif prev == ')' or (prev.isalpha() and src[max(0, k - 3):k + 1] in ('else', 'e do')) or src[max(0, k - 1):k + 1] == 'do':
                kind = 'code' if (not stack or stack[-1] == 'code') else stack[-1]
            else:
                kind = 'struct' if not stack else stack[-1]
            stack.append(kind)
        elif c == '}':
            if stack:
                stack.pop()
        i += 1
    return bool(stack) and stack[-1] == 'code' and 'init' not in stack


def collect():
    rows = []
    for path in sorted(glob.glob('src/*.c')):
        src = open(path, encoding='latin-1').read()
        for s, e, t in literals(src):
            line = src.count('\n', 0, s) + 1
            ctx = src[src.rfind('\n', 0, s) + 1:src.find('\n', s)].strip()
            if is_candidate(t, ctx, path, line):
                rows.append({'file': path, 'line': line, 'start': s, 'end': e, 'de': t,
                             'static': not brace_context(src, s)})
    return rows


if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else 'list'
    rows = collect()
    if mode == 'list':
        seen = {}
        for r in rows:
            seen.setdefault(r['de'], []).append(f"{os.path.basename(r['file'])}:{r['line']}" + ('*' if r['static'] else ''))
        for de, where in seen.items():
            print(json.dumps(de, ensure_ascii=False), where[0], '+%d' % (len(where) - 1) if len(where) > 1 else '')
        print(len(rows), 'Stellen,', len(seen), 'Texte', file=sys.stderr)


# ---------------------------------------------------------------------------
SKIP_TEXTS = {'.old'}   # Dateiendung, keine Oberflaechentexte


def slug(en, used):
    words = re.findall(r'[A-Za-z0-9]+', en)
    base = '_'.join(w.upper() for w in words[:5])[:34].strip('_') or 'TEXT'
    name = 'MSG_' + base
    n = 2
    while name in used:
        name = f'MSG_{base}_{n}'
        n += 1
    used.add(name)
    return name


def esc_cd(s):
    return (s.replace('\\', '\\\\').replace('\n', '\\n').replace('\t', '\\t')
             .replace('\r', '\\r').replace('\x1b', '\\e'))


def do_apply():
    from catalog import unescape
    from en import EN
    import umlaut
    rows = collect()
    texts = []
    for r in rows:
        r['text'] = unescape(r['de'])
        if r['text'] not in texts:
            texts.append(r['text'])
    assert len(texts) == len(EN), (len(texts), len(EN))
    used, ids = set(), {}
    for i, de in enumerate(texts):
        if de in SKIP_TEXTS:
            continue
        ids[de] = (slug(EN[i], used), i + 1, EN[i])
    # Kataloge
    os.makedirs('catalogs', exist_ok=True)
    with open('catalogs/avibe.cd', 'w', encoding='utf-8') as cd, \
         open('catalogs/deutsch.ct', 'w', encoding='utf-8') as ct:
        cd.write('; Avibe Coder - Katalogbeschreibung (Englisch ist eingebaut)\n'
                 '; Erzeugt/geprueft mit tools/catalog.py oder FlexCat.\n'
                 '## version $VER: avibe.catalog 1.0 (31.10.2026)\n## codeset 0\n## language english\n;\n')
        ct.write('## version $VER: avibe.catalog 1.0 (31.10.2026)\n## codeset 0\n## language deutsch\n;\n')
        for de, (name, num, en) in ids.items():
            cd.write(f'{name} ({num}//)\n{esc_cd(en)}\n;\n')
            ct.write(f'{name}\n{esc_cd(umlaut.restore(de))}\n; {esc_cd(en)}\n;\n')
    # Quelltexte
    byfile = {}
    for r in rows:
        if r['text'] in SKIP_TEXTS:
            continue
        byfile.setdefault(r['file'], []).append(r)
    statics = []
    for path, rs in byfile.items():
        src = open(path, encoding='latin-1').read()
        n = 0
        for r in sorted(rs, key=lambda r: -r['start']):
            if r['static']:
                statics.append((path, r['line'], r['text']))
                continue
            src = src[:r['start']] + f"MSG({ids[r['text']][0]})" + src[r['end']:]
            n += 1
        if n:
            incs = list(re.finditer(r'^#include .*$', src, re.M))
            at = incs[-1].end() if incs else 0
            add = '\n#include "avibe_locale.h"\n#include "avibe_msg.h"'
            if 'avibe_locale.h' not in src:
                src = src[:at] + add + src[at:]
            open(path, 'w', encoding='latin-1', newline='').write(src)
        print(path, n)
    print('\nSTATISCH (von Hand):')
    for p, l, t in sorted(statics):
        print(f'  {p}:{l}  {t[:60]!r}  {ids[t][0]}')


if __name__ == '__main__' and sys.argv[1:] == ['apply']:
    do_apply()
