# Avibe Coder

**Deutsch** | [English](README.en.md)

Entwicklungsumgebung für **AmigaOS 4.1**: Editor, Projektverwaltung, Bauen,
Debuggen und Nachschlagen in einem MUI-Fenster. Geschrieben in C für den Amiga,
mit deutscher und englischer Oberfläche.

## Was Avibe Coder kann

**Editor**
- Mehrere Dokumente in Reitern, offene Dateien werden beim Beenden gemerkt
- Syntaxfärbung, Zeilennummern, sichtbare Leerzeichen und Tabs
- Code-Faltung per Klick am Rand, „Alles einklappen/ausklappen“
- Automatisches Einrücken (auch nach `{`, mit Rückrücken bei `}`), Ein- und
  Ausrücken ganzer Zeilen mit Tab und Umschalt-Tab
- Auskommentieren und Einkommentieren (Amiga-/), mit einem einzigen Rückgängig-Schritt
- Klammerpaare werden eingerahmt, Sprung zur passenden Klammer
- Drei Lesezeichen, Gehe zu Zeile, mehrstufiges Rückgängig und Wiederholen
- Verlauf der Sprungstellen: Amiga-U zurück, Amiga-I vorwärts (nach Nachschlagen, Gehe zu Zeile, Fundstellen, Fehlermeldungen)
- Automatisches Sichern mit Wiederherstellung nach einem Absturz, `.bak`-Kopien

**Suchen**
- Suchen und Ersetzen im Dokument, in allen offenen Dokumenten und in Dateien
  auf der Platte; Modi Normal, Regulärer Ausdruck und DOS-Muster
- Weitersuchen mit F3 und Umschalt-F3, Wort unter dem Cursor suchen
- Fundstellen per Doppelklick anspringen
- Listen **Fkt**, **Str** und **Sym** zeigen Funktionen, Zeichenketten und
  Symbole der aktuellen Datei

**Projekte**
- Projektbaum mit Kontextmenü (neue Datei, neuer Ordner, Umbenennen, Löschen)
- Assistent für neue Projekte (auch für eine AmigaOS-Bibliothek), Import
  vorhandener Ordner
- Projekteinstellungen: Name, Ziel, Make-Befehl, Compiler und Optionen
- Zuletzt geöffnete Dateien und Projekte, Drag & Drop aus der Workbench

**Bauen und Debuggen**
- Bauen mit `make`, Ausgabe live im Reiter Build; Fehler und Warnungen sind
  farbig und per Doppelklick anspringbar
- Programm starten, Lauf abbrechen, Aufräumen
- Debuggen mit gdb: Rückverfolgung und Register eines Absturzes
- Absturz- und Enforcer-Logs laden: Zeilen mit `datei.c:zeile` sind anklickbar
- Eingebaute Shell im Reiter „Terminal“ mit Befehlsverlauf

**Entwickeln unter AmigaOS**
- **Definition nachschlagen** (Amiga-D) im Projekt und in den SDK-Headern
- **AutoDoc anzeigen** (Amiga-H) zum Namen unter dem Cursor
- **Wort vervollständigen** (Strg-Leertaste) aus offenen Dokumenten, Projekt
  und SDK-Headern

**Oberfläche**
- Werkzeugleiste mit Tooltips, Symbole ohne Wirkung sind ausgegraut
- Deutsch und Englisch, die Sprache folgt den Locale-Einstellungen
- Einstellungen für Editor, Syntaxfarben, Shell und Entwicklung
- Eingebaute Hilfe (AmigaGuide) und vollständiges Benutzerhandbuch auf Deutsch
  und Englisch; Übersicht aller Tastenkürzel im Menü Hilfe

## Syntaxfärbung

| Sprache | Dateien |
|---|---|
| C / C++ | `.c` `.h` `.cc` `.cpp` `.cxx` `.hh` `.hpp` `.inl` … |
| AmigaShell | `.script`, `Startup-Sequence`, `User-Startup` |
| ARexx | `.rexx` `.rx` |
| Makefile | `Makefile`, `.mk` `.make` |
| Assembler (68k und PowerPC) | `.s` `.asm` `.i` |
| Lua | `.lua` |
| Python 2.5 | `.py` `.pyw` |
| AmigaGuide | `.guide` `.amigaguide` |
| HTML / XML | `.html` `.htm` `.xhtml` `.xml` |
| Hollywood | `.hws` |

Die Sprache wird nach der Dateiendung gewählt und lässt sich im Menü
Ansicht > Syntax-Sprache von Hand ändern. In C/C++ sind zusätzlich AmigaOS-Typen
(`Node`, `Window`, `…IFace`), Tag-Namen wie `MUIA_Window_Title` oder `WA_Title`
und die MUI-Baumakros (`VGroup`, `Child`, `End` …) eigens gefärbt. Die Farben
sind nur eine Anzeige, gespeichert wird reiner Text.

## Voraussetzungen

- AmigaOS 4.1 mit MUI 5
- MUI-Klassen NList, NListview, NListtree, TheBar und TheBarVirt
  (OS4Depot: MCC_NList, MCC_NListtree, MCC_TheBar)
- `AvibeEditor.mcc` und `avibe.library` (liegen dem Archiv bei)
- Multiview für die Hilfe
- Zum Bauen und Debuggen eigener Programme: AmigaOS-4-SDK mit `make` und `gcc`,
  optional `gdb`

## Installation

1. `AvibeEditor.mcc` nach `MUI:Libs/MUI/` kopieren
2. `avibe.library` nach `LIBS:` kopieren, danach in der Shell `Avail FLUSH`
3. Den Ordner mit `Avibe_Coder`, `Catalogs` und `Help` an einen beliebigen Ort
   legen und das Programm starten

Fehlt eine MUI-Klasse, nennt Avibe Coder beim Start, was nachzuinstallieren ist.
Weitere Hinweise stehen in `LIESMICH.txt` im Archiv.

## Hilfe

Im Programm: Menü **Hilfe** > „Hilfe (AmigaGuide)…“ (Kurzhilfe, mit Link zum
Benutzerhandbuch) und „Tastenkürzel…“. Die Guides liegen in
[`dist/Help/deutsch`](dist/Help/deutsch) und [`dist/Help/english`](dist/Help/english).

## Für Entwickler

Aufbau, Technik und Entwicklungsverlauf stehen in
[`ENTWICKLUNG.md`](ENTWICKLUNG.md) und im [`Tagebuch.md`](Tagebuch.md). Der Editor
ist eine geänderte Kopie von TextEditor.mcc, siehe
[`editor_mcc/README.md`](editor_mcc/README.md).

## Lizenz und Kontakt

Avibe Coder © 2026 Christian Foltin. Alle Rechte vorbehalten.

Die Editorklasse `AvibeEditor.mcc` ist eine abgeleitete Fassung von TextEditor.mcc
(© 1997–2000 Allan Odgaard, © 2005–2021 TextEditor.mcc Open Source Team) und steht
unter der GNU Lesser General Public License 2.1 oder später (siehe
[`editor_mcc/COPYING`](editor_mcc/COPYING)).

Kontakt: cfoltin@t-online.de
