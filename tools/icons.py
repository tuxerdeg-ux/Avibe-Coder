#!/usr/bin/env python3
"""Zeichnet die Toolbar-Symbole (24x24, eigene einfache Formen, kein fremdes Material)
und schreibt src/avibe_toolbar_icons.c (ARGB-Brushes fuer TheBar) sowie
tools/icons_preview.png zur Ansicht.   python3 tools/icons.py"""
from PIL import Image, ImageDraw
import math

S, N = 8, 24           # Ueberabtastung, Symbolgroesse
INK = (45, 52, 64)
PAPER = (250, 250, 250)
BLUE = (52, 120, 200)
LBLUE = (150, 190, 235)
YEL = (240, 190, 70)
DYEL = (200, 140, 30)
GRN = (60, 170, 80)
RED = (210, 60, 55)
GRAY = (130, 138, 150)
BROWN = (150, 100, 55)


def canvas():
    im = Image.new('RGBA', (N * S, N * S), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im)


def P(pts):
    return [(x * S, y * S) for x, y in pts]


def poly(d, pts, fill, line=INK, w=1):
    d.polygon(P(pts), fill=fill + (255,))
    if line:
        d.line(P(pts + [pts[0]]), fill=line + (255,), width=int(w * S), joint='curve')


def line(d, pts, col=INK, w=1.5):
    d.line(P(pts), fill=col + (255,), width=int(w * S), joint='curve')


def ell(d, box, fill=None, outline=INK, w=1.5):
    x0, y0, x1, y1 = [v * S for v in box]
    d.ellipse((x0, y0, x1, y1), fill=(fill + (255,)) if fill else None,
              outline=(outline + (255,)) if outline else None, width=int(w * S))


def page(d, x=5, y=2, w=14, h=19, fold=5):
    poly(d, [(x, y), (x + w - fold, y), (x + w, y + fold), (x + w, y + h), (x, y + h)], PAPER)
    line(d, [(x + w - fold, y), (x + w - fold, y + fold), (x + w, y + fold)], INK, 1)


def i_new(d):
    page(d)
    line(d, [(8, 12), (16, 12)], GRAY, 1)
    line(d, [(8, 15), (16, 15)], GRAY, 1)
    ell(d, (14, 14, 22, 22), GRN, INK, 1)
    line(d, [(18, 15.5), (18, 20.5)], PAPER, 1.6)
    line(d, [(15.5, 18), (20.5, 18)], PAPER, 1.6)


def i_open(d):
    poly(d, [(2, 6), (9, 6), (11, 8), (21, 8), (21, 20), (2, 20)], DYEL)
    poly(d, [(2, 20), (5, 11), (23, 11), (20, 20)], YEL)


def floppy(d, dx=0, dy=0, col=BLUE):
    def q(pts): return [(x + dx, y + dy) for x, y in pts]
    poly(d, q([(3, 3), (18, 3), (21, 6), (21, 21), (3, 21)]), col)
    poly(d, q([(6, 3), (16, 3), (16, 9), (6, 9)]), PAPER, INK, 0.8)
    poly(d, q([(6, 13), (18, 13), (18, 21), (6, 21)]), LBLUE, INK, 0.8)
    line(d, [(13 + dx, 4.5 + dy), (13 + dx, 7.5 + dy)], INK, 1.2)


def i_save(d): floppy(d)


def i_saveall(d):
    floppy(d, -1.5, -1.5, GRAY)
    floppy(d, 1.5, 1.5, BLUE)


def i_undo(d):
    pts = [(12 + 7 * math.cos(math.radians(a)), 13 - 7 * math.sin(math.radians(a))) for a in range(20, 181, 10)]
    line(d, pts, BLUE, 2.4)
    poly(d, [(1.5, 14), (9, 14), (5.2, 19.5)], BLUE, BLUE, 0.1)


def i_redo(d):
    pts = [(12 + 7 * math.cos(math.radians(a)), 13 - 7 * math.sin(math.radians(a))) for a in range(0, 161, 10)]
    line(d, pts, BLUE, 2.4)
    poly(d, [(22.5, 14), (15, 14), (18.8, 19.5)], BLUE, BLUE, 0.1)


def i_cut(d):
    line(d, [(8, 3), (16, 15)], GRAY, 2)
    line(d, [(16, 3), (8, 15)], GRAY, 2)
    ell(d, (4, 15, 10, 21), None, RED, 2)
    ell(d, (14, 15, 20, 21), None, RED, 2)


def i_copy(d):
    page(d, 3, 2, 12, 15, 4)
    page(d, 9, 7, 12, 15, 4)


def i_paste(d):
    poly(d, [(4, 5), (20, 5), (20, 22), (4, 22)], BROWN)
    poly(d, [(8, 2), (16, 2), (16, 7), (8, 7)], GRAY)
    page(d, 8, 9, 11, 13, 4)


def i_find(d):
    ell(d, (3, 3, 15, 15), (220, 235, 250), INK, 1.8)
    line(d, [(13, 13), (21, 21)], BROWN, 3)


def i_findproject(d):
    poly(d, [(2, 12), (7, 12), (8.5, 14), (14, 14), (14, 22), (2, 22)], YEL)
    ell(d, (9, 2, 20, 13), (220, 235, 250), INK, 1.6)
    line(d, [(18.5, 11.5), (22.5, 15.5)], BROWN, 2.6)


def i_build(d):
    line(d, [(6, 21), (15, 10)], BROWN, 3)
    poly(d, [(11, 3), (21, 3), (21, 8), (17, 8), (17, 11), (13, 11), (13, 8), (11, 8)][::1], GRAY)


def i_run(d):
    poly(d, [(6, 3), (21, 12), (6, 21)], GRN)


def i_clean(d):
    line(d, [(17, 3), (11, 12)], BROWN, 2.4)
    poly(d, [(8, 12), (14, 12), (17, 21), (4, 21)], YEL)
    for x in (7, 10, 13):
        line(d, [(x, 15), (x - 0.5, 21)], DYEL, 0.9)


def i_stop(d):
    poly(d, [(5, 5), (19, 5), (19, 19), (5, 19)], RED)


ICONS = [('NEW', i_new), ('OPEN', i_open), ('SAVE', i_save), ('SAVEALL', i_saveall),
         ('UNDO', i_undo), ('REDO', i_redo), ('CUT', i_cut), ('COPY', i_copy),
         ('PASTE', i_paste), ('FIND', i_find), ('FINDPROJECT', i_findproject),
         ('BUILD', i_build), ('RUN', i_run), ('CLEAN', i_clean), ('STOP', i_stop)]


def main():
    imgs = []
    for name, fn in ICONS:
        im, d = canvas()
        fn(d)
        imgs.append(im.resize((N, N), Image.LANCZOS))
    strip = Image.new('RGBA', (N * len(imgs) + 8 * (len(imgs) + 1), N + 16), (205, 205, 205, 255))
    for i, im in enumerate(imgs):
        strip.alpha_composite(im, (8 + i * (N + 8), 8))
    strip.resize((strip.width * 3, strip.height * 3), Image.NEAREST).save('tools/icons_preview.png')
    with open('src/avibe_toolbar_icons.c', 'w') as f:
        f.write('/* AUTOMATISCH ERZEUGT von tools/icons.py - nicht von Hand aendern.\n'
                '   Eigene, einfache Symbole (24x24, ARGB) fuer die Toolbar (TheBar). */\n'
                '#include <exec/types.h>\n#include <mui/TheBar_mcc.h>\n#include "avibe_toolbar_icons.h"\n\n')
        for (name, _), im in zip(ICONS, imgs):
            px = list(im.get_flattened_data()) if hasattr(im, "get_flattened_data") else list(im.getdata())
            f.write(f'static ULONG AvibeIcon_{name}[{N * N}] =\n{{\n')
            for r in range(N):
                row = ', '.join('0x%02X%02X%02X%02X' % (a, rr, g, b) for rr, g, b, a in px[r * N:(r + 1) * N])
                f.write(f'    {row},\n')
            f.write('};\n\n')
        f.write('static struct MUIS_TheBar_Brush AvibeBrushes[AVIBE_ICON_COUNT] =\n{\n')
        for name, _ in ICONS:
            f.write(f'    {{ AvibeIcon_{name}, {N}, {N}, {N}, 0, 0, {N}, {N}, NULL, 0, 0, 0, BRFLG_ARGB, {{ 0, 0, 0, 0 }} }},\n')
        f.write('};\n\nstruct MUIS_TheBar_Brush *AvibeIconBrushes[AVIBE_ICON_COUNT + 1] =\n{\n')
        for i, _ in enumerate(ICONS):
            f.write(f'    &AvibeBrushes[{i}],\n')
        f.write('    NULL\n};\n')
    with open('inc/avibe_toolbar_icons.h', 'w') as f:
        f.write('/* AUTOMATISCH ERZEUGT von tools/icons.py - nicht von Hand aendern. */\n'
                '#ifndef AVIBE_TOOLBAR_ICONS_H\n#define AVIBE_TOOLBAR_ICONS_H\n\n'
                '#include <exec/types.h>\n\nstruct MUIS_TheBar_Brush;\n\n')
        for i, (name, _) in enumerate(ICONS):
            f.write(f'#define AVIBE_ICON_{name} {i}\n')
        f.write(f'#define AVIBE_ICON_COUNT {len(ICONS)}\n\n'
                'extern struct MUIS_TheBar_Brush *AvibeIconBrushes[AVIBE_ICON_COUNT + 1];\n\n#endif\n')


main()
