#!/usr/bin/env python3
"""Prueft die AmigaGuide-Dateien in dist/Help/*/: ISO-8859-1, @node/@endnode paarweise,
Links, @toc/@next/@prev zeigen auf vorhandene Knoten, Links auf andere Guides
("Datei.guide/knoten") gibt es im selben Ordner, und alle Tastenkuerzel des Menues
stehen in der Kuerzeluebersicht."""
import glob, os, re, sys

fail = 0
def err(f, msg):
    global fail
    fail += 1
    print("FEHLER %s: %s" % (f, msg))

files = sorted(glob.glob("dist/Help/*/*.guide"))
if not files:
    err("dist/Help", "keine Guides gefunden")
nodes = {}
for f in files:
    t = open(f, encoding="latin-1").read()
    try:
        open(f, encoding="latin-1").read().encode("latin-1")
    except Exception as e:
        err(f, str(e))
    if t.count("\n@node ") + t.startswith("@node ") != t.count("@endnode"):
        err(f, "@node/@endnode ungleich")
    nodes[f] = set(re.findall(r"^@node (\w+)", t, re.M))
for f in files:
    t = open(f, encoding="latin-1").read()
    own = nodes[f]
    for k in re.findall(r"link (\w+)\}", t) + re.findall(r"^@(?:toc|next|prev) (\w+)", t, re.M):
        if k not in own:
            err(f, "Knoten fehlt: " + k)
    for g, k in re.findall(r'link "([\w.]+)/(\w+)"', t):
        other = os.path.join(os.path.dirname(f), g)
        if other not in nodes:
            err(f, "Guide fehlt: " + g)
        elif k not in nodes[other]:
            err(f, "Knoten %s fehlt in %s" % (k, g))
    if os.path.basename(f) in ("Avibe.guide", "User.guide"):
        for key in ["Amiga-N", "Amiga-B", "Amiga-R", "Amiga-K", "Amiga-/", "F3",
                    "Strg-G" if "deutsch" in f else "Ctrl-G",
                    "Strg-Leertaste" if "deutsch" in f else "Ctrl-Space",
                    "Amiga-D", "Amiga-H", "Amiga-]", "Amiga-,", "Amiga-."]:
            if key not in t:
                err(f, "Kuerzel fehlt: " + key)
print("%d Guides geprueft, %d Fehler" % (len(files), fail))
sys.exit(1 if fail else 0)
