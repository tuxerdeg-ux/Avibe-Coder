# AvibeEditor.mcc

`AvibeEditor.mcc` ist die Editorklasse von Avibe Coder (MUI Custom Class,
AmigaOS 4.1). Sie ist eine **geänderte Kopie von TextEditor.mcc** 15.56
(<https://github.com/amiga-mui/texteditor>, Stand Commit `ceef9b7`) und steht wie
das Original unter der **GNU Lesser General Public License 2.1 oder später**
(Datei `COPYING` in diesem Ordner).

- Copyright (C) 1997-2000 Allan Odgaard
- Copyright (C) 2005-2021 TextEditor.mcc Open Source Team
- Änderungen Copyright (C) 2026 Christian Foltin

Die Copyright- und Lizenzhinweise des Originals stehen unverändert in den
Quelldateien. `AvibeEditor.mcc` **ersetzt `TextEditor.mcc` nicht**: Klassenname,
Bezeichner und Einstellungen sind getrennt, beide Klassen können gleichzeitig
installiert sein.

Dieses Dokument fasst zusammen, was sich gegenüber TextEditor.mcc geändert hat.
Die ausführliche Liste mit den betroffenen Funktionen und Dateien steht in
[`AVIBE-CHANGES.md`](AVIBE-CHANGES.md), das Konzept der Code-Faltung in
[`FOLDING-KONZEPT.md`](FOLDING-KONZEPT.md).

## Was ist anders als bei TextEditor.mcc

### Umbenennung und Trennung

| | TextEditor.mcc | AvibeEditor.mcc |
|---|---|---|
| Klassenname | `TextEditor.mcc` | `AvibeEditor.mcc` (Version 1.0) |
| Header | `mui/TextEditor_mcc.h` | `mui/AvibeEditor_mcc.h` (einziger öffentlicher Header) |
| Bezeichner | `MUIA_/MUIM_/MUIV_/MUIP_/MUIF_TextEditor_*`, `TextEditor_Dummy` | `…_AvibeEditor_*`, `AvibeEditor_Dummy`; die Werte (Basis `0xad000000`) sind gleich geblieben |
| Einstellungen | Prefs-Klasse `TextEditor.mcp` (`MUICFG_TextEditor_*`) | keine eigene Prefs-Klasse; eigene IDs `MUICFG_AvibeEditor_*`, Standardwerte aus `mcc/avibe_config.h`. Einstellungen von `TextEditor.mcp` wirken nicht auf diese Klasse |
| Einstellungen von der Anwendung | – | Attribut `MUIA_AvibeEditor_Settings` (Tabbreite, Cursor, Schrift, Farben) |
| Clipboard-Server, Speicherpool | Namen des Originals | eigene Namen |

### Neue Funktionen

- **Zeilennummernrand** (`MUIA_AvibeEditor_LineNumbers`, `…_LineNumberDigits`):
  der Rand gehört zum Objekt und wird mit dem Text gezeichnet; die
  Textgeometrie (`TLEFT`/`TWIDTH`) berücksichtigt seine Breite.
- **Sichtbare Leerzeichen und Tabs** (`MUIA_AvibeEditor_ShowWhitespace`).
- **Code-Faltung** (`MUIA_AvibeEditor_Folding`, `MUIM_AvibeEditor_FoldAll`,
  `…_UnfoldAll`): Marker, Klammerblöcke und Einrückung, Klick auf das Symbol im
  Rand, Faltmarke `...` in der Zeile (neue Datei `mcc/Folding.c`).
- **Syntaxfärbung durch die Anwendung** (`MUIA_AvibeEditor_SyntaxHook`,
  `…_SyntaxColors`, `MUIM_AvibeEditor_Colorize`, neue Datei `mcc/Syntax.c`):
  ein Hook zerlegt jede Zeile in gefärbte Bereiche. Es entsteht kein
  Undo-Eintrag, und gespeichert wird reiner Text.
- **Komfortfunktionen** (neue Datei `mcc/Comfort.c`):
  - `MUIA_AvibeEditor_AutoIndent`: Return übernimmt die Einrückung, nach `{` eine
    Stufe mehr, ein einzelnes `}` rückt auf die Höhe der öffnenden Klammer.
  - `MUIM_AvibeEditor_MatchBracket`: sucht die Partnerklammer und rahmt beide ein.
  - `MUIM_AvibeEditor_UndoGroup`: fasst mehrere Undo-Schritte zu einem zusammen
    (Auskommentieren, Ein- und Ausrücken).
  - Tastenwünsche an die Anwendung per `MUIM_Application_ReturnID`
    (`AVIBE_KEYREQ_*`): F3, Umschalt-F3, Strg-G, Tab bei mehrzeiliger Auswahl,
    Umschalt-Tab.
- **Zusätzliche Tasten:** Lesezeichen 1–3 (Rechte Amiga-1..3, mit Umschalt
  setzen), Strg-X löscht eine Zeile.

### Entfernt oder vereinfacht

- Die AROS- und MorphOS-Teile des Builds (`mmakefile.src`), das Testprogramm
  `TextEditor-Test.c` und die erzeugte `Makefile.dep`. Das Makefile baut nur noch
  die Klasse für AmigaOS 4.
- `TextEditor.mcp` (die Einstellungsseite) gehört nicht zu `AvibeEditor.mcc`.
- Die Warnung über eine inkompatible Tastenbelegung (`CONFIG_VERSION`).

### Unverändert aus dem Original

Der Kern stammt weiter aus TextEditor.mcc: Dispatcher, Eingabeverarbeitung,
Cursor und Markierung, Zeilen- und Absatzverwaltung, Undo und Redo, Zwischenablage,
Import und Export, Suchen und Ersetzen, ARexx-Schnittstelle und die
Zeichenausgabe. Änderungen daran sind in `AVIBE-CHANGES.md` aufgeführt.

## Bauen (AmigaOS 4)

```
cd editor_mcc/mcc
make OS=os4            # Release; auf Debian: ppc-amigaos-gcc
make OS=os4 debug      # Debug-Build
make OS=os4 clean      # nach Änderungen an Headern immer vorher aufrufen
```

Ergebnis: `bin_os4/AvibeEditor.mcc`. Nach `MUI:Libs/MUI/` kopieren und mit
`Avail FLUSH` neu laden lassen. Aus dem Hauptordner baut `make libs` die Klasse
und die `avibe.library`.

## Stand

Gebaut und im Programm Avibe Coder 1.0 auf einem Pegasos 2 mit AmigaOS 4.1
getestet. Das Original wird unabhängig davon weiterentwickelt; Änderungen daran
sind hier nicht übernommen.

## Lizenz

GNU Lesser General Public License, Version 2.1 oder später (siehe `COPYING`).
Der Quelltext liegt zusammen mit Avibe Coder unter
<https://github.com/tuxerdeg-ux/Avibe-Coder> im Ordner `editor_mcc/`.
