#!/usr/bin/env python3
"""Listet C-Zeichenketten einer Quelldatei (zusammengefasste Nachbarn,
ohne Kommentare) mit Zeilennummer und der umgebenden Zeile."""
import re, sys

def literals(src):
    """liefert (start, end, text_roh) fuer jede Folge benachbarter Literale"""
    i, n, out = 0, len(src), []
    while i < n:
        c = src[i]
        if src.startswith('/*', i):
            j = src.find('*/', i + 2); i = n if j < 0 else j + 2; continue
        if src.startswith('//', i):
            j = src.find('\n', i); i = n if j < 0 else j; continue
        if c == "'":
            j = i + 1
            while j < n and src[j] != "'":
                j += 2 if src[j] == '\\' else 1
            i = j + 1; continue
        if src.startswith('#include', i):
            j = src.find('\n', i); i = n if j < 0 else j; continue
        if c == '"':
            start = i; parts = []
            while True:
                j = i + 1
                while j < n and src[j] != '"':
                    j += 2 if src[j] == '\\' else 1
                parts.append(src[i + 1:j])
                k = j + 1
                while k < n and src[k] in ' \t\r\n':
                    k += 1
                if k < n and src[k] == '"':
                    i = k
                else:
                    i = j + 1
                    break
            out.append((start, i, ''.join(parts)))
            continue
        i += 1
    return out

if __name__ == '__main__':
    path = sys.argv[1]
    src = open(path, encoding='latin-1').read()
    for s, e, t in literals(src):
        line = src.count('\n', 0, s) + 1
        ctx = src[src.rfind('\n', 0, s) + 1:src.find('\n', s)].strip()
        print(f'{line}: {t!r}   <<{ctx[:70]}>>')
